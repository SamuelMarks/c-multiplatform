/**
 * @file ui_runtime_schema.c
 * @brief Schema validation and AST parser implementation for runtime-defined UI
 * widgets.
 */

/* clang-format off */
#include "ui_runtime_schema.h"
#include "ui_internal_mem.h"
#include "ui_coercion_utils.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "c_cdd/json_dom.h"
/* clang-format on */

/**
 * @brief Maps a cdd-c JSON DOM error code to a UI schema parse error code.
 *
 * @param jrc cdd-c error code.
 * @return UI_ERROR_NONE on CDD_C_SUCCESS, otherwise UI_ERROR_PARSE_FAILED.
 */
static ui_error_t ui_schema_map_cdd_parse_destroy(cdd_c_error_t jrc) {
  return (jrc == CDD_C_SUCCESS) ? UI_ERROR_NONE : UI_ERROR_PARSE_FAILED;
}

/**
 * @brief Frees a JSON_Value tree while preserving an existing ui_error_t.
 *
 * @param val The root JSON_Value to free.
 * @param prev_err The error code to return.
 * @return Coalesced error code preserving prev_err.
 */
static ui_error_t ui_schema_json_val_destroy(JSON_Value *val,
                                             ui_error_t prev_err) {
  cdd_c_error_t fr = cdd_json_value_free(val);
  return ui_error_coalesce_destroy(prev_err,
                                   ui_schema_map_cdd_parse_destroy(fr));
}

/**
 * @brief Looks up a direct child value by key in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching child JSON_Value pointer, or NULL if absent.
 */
static const JSON_Value *find_dom_obj_val(const JSON_Object *obj,
                                          const char *key) {
  size_t i;
  for (i = 0; i < obj->count; i++) {
    if (strcmp(obj->names[i], key) == 0) {
      return obj->values[i];
    }
  }
  return NULL;
}

/**
 * @brief Looks up an optional string field in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching string pointer, or NULL if absent or non-string.
 */
static const char *find_dom_obj_str(const JSON_Object *obj, const char *key) {
  const JSON_Value *val = find_dom_obj_val(obj, key);
  return (val && val->type == JSONString) ? val->string_val : NULL;
}

/**
 * @brief Looks up an optional child JSON_Object field in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching child JSON_Object pointer, or NULL if absent or non-object.
 */
static const JSON_Object *find_dom_obj_obj(const JSON_Object *obj,
                                           const char *key) {
  const JSON_Value *val = find_dom_obj_val(obj, key);
  return (val && val->type == JSONObject) ? val->object_val : NULL;
}

/**
 * @brief Looks up an optional child JSON_Array field in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching child JSON_Array pointer, or NULL if absent or non-array.
 */
static const JSON_Array *find_dom_obj_arr(const JSON_Object *obj,
                                          const char *key) {
  const JSON_Value *val = find_dom_obj_val(obj, key);
  return (val && val->type == JSONArray) ? val->array_val : NULL;
}

/**
 * @brief Duplicates a C string into memory allocated from a UI arena.
 *
 * @param arena The memory arena.
 * @param str The string to duplicate.
 * @param out_str Pointer to receive the duplicated string.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
static ui_error_t arena_strdup(struct ui_arena *arena, const char *str,
                               char **out_str) {
  size_t len;
  char *buf;
  ui_error_t rc;

  len = strlen(str);
  rc = ui_arena_alloc(arena, len + 1, 1, (void **)&buf);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (UI_STRCPY(buf, len + 1, str) != 0) {
    return UI_ERROR_UNKNOWN;
  }

  *out_str = buf;
  return UI_ERROR_NONE;
}

/* Forward declarations for validation */
static ui_error_t validate_node_object(const JSON_Object *node_obj);

/**
 * @brief Validates a JSON validators array.
 * @param val_arr The JSON array to validate.
 * @return UI_ERROR_NONE if valid, UI_ERROR_PARSE_FAILED if invalid.
 */
static ui_error_t validate_validators_array(const JSON_Array *val_arr) {
  size_t i;

  for (i = 0; i < val_arr->count; i++) {
    const JSON_Value *item_val = val_arr->items[i];
    const JSON_Object *v_obj;
    size_t k;
    const char *type_str;

    if (item_val->type != JSONObject) {
      return UI_ERROR_PARSE_FAILED;
    }
    v_obj = item_val->object_val;

    for (k = 0; k < v_obj->count; k++) {
      const char *kname = v_obj->names[k];
      if (strcmp(kname, "type") != 0 && strcmp(kname, "pattern") != 0 &&
          strcmp(kname, "min_length") != 0 &&
          strcmp(kname, "max_length") != 0 && strcmp(kname, "value") != 0) {
        return UI_ERROR_PARSE_FAILED; /* additionalProperties: false */
      }
    }

    type_str = find_dom_obj_str(v_obj, "type");
    if (!type_str) {
      return UI_ERROR_PARSE_FAILED;
    }
    if (strcmp(type_str, "required") != 0 && strcmp(type_str, "pattern") != 0 &&
        strcmp(type_str, "min_length") != 0 &&
        strcmp(type_str, "max_length") != 0) {
      return UI_ERROR_PARSE_FAILED;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Validates a JSON events object.
 * @param events_obj The events object to validate.
 * @return UI_ERROR_NONE if valid, UI_ERROR_PARSE_FAILED if invalid.
 */
static ui_error_t validate_events_object(const JSON_Object *events_obj) {
  size_t i;

  for (i = 0; i < events_obj->count; i++) {
    const char *event_name = events_obj->names[i];
    const JSON_Value *evt_val = events_obj->values[i];
    const JSON_Object *evt_def;
    const JSON_Array *steps_arr;
    size_t step_idx;
    size_t k;

    if (strcmp(event_name, "on_click") != 0 &&
        strcmp(event_name, "on_change") != 0 &&
        strcmp(event_name, "on_submit") != 0 &&
        strcmp(event_name, "on_blur") != 0) {
      return UI_ERROR_PARSE_FAILED; /* Unknown event hook */
    }

    if (evt_val->type != JSONObject) {
      return UI_ERROR_PARSE_FAILED;
    }
    evt_def = evt_val->object_val;

    for (k = 0; k < evt_def->count; k++) {
      const char *kname = evt_def->names[k];
      if (strcmp(kname, "steps") != 0) {
        return UI_ERROR_PARSE_FAILED; /* additionalProperties: false */
      }
    }

    steps_arr = find_dom_obj_arr(evt_def, "steps");
    if (!steps_arr) {
      return UI_ERROR_PARSE_FAILED;
    }

    for (step_idx = 0; step_idx < steps_arr->count; step_idx++) {
      const JSON_Value *st_val = steps_arr->items[step_idx];
      const JSON_Object *st_obj;
      size_t sk;
      const char *action_str;

      if (st_val->type != JSONObject) {
        return UI_ERROR_PARSE_FAILED;
      }
      st_obj = st_val->object_val;

      for (sk = 0; sk < st_obj->count; sk++) {
        const char *skname = st_obj->names[sk];
        if (strcmp(skname, "stepId") != 0 && strcmp(skname, "action") != 0 &&
            strcmp(skname, "target") != 0 && strcmp(skname, "value") != 0 &&
            strcmp(skname, "successCriteria") != 0) {
          return UI_ERROR_PARSE_FAILED; /* additionalProperties: false */
        }
      }

      action_str = find_dom_obj_str(st_obj, "action");
      if (!action_str) {
        return UI_ERROR_PARSE_FAILED;
      }
      if (strcmp(action_str, "mutate_state") != 0 &&
          strcmp(action_str, "navigate") != 0 &&
          strcmp(action_str, "http_request") != 0) {
        return UI_ERROR_PARSE_FAILED;
      }
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Validates a single JSON node object recursively.
 * @param node_obj The node object to validate.
 * @return UI_ERROR_NONE if valid, UI_ERROR_PARSE_FAILED if invalid.
 */
static ui_error_t validate_node_object(const JSON_Object *node_obj) {
  size_t i;
  const char *type_str = NULL;
  const JSON_Value *field_val = NULL;
  const JSON_Object *props_obj = NULL;
  const JSON_Object *bindings_obj = NULL;
  const JSON_Array *val_arr = NULL;
  const JSON_Object *events_obj = NULL;
  const JSON_Array *children_arr = NULL;
  ui_error_t rc;

  for (i = 0; i < node_obj->count; i++) {
    const char *kname = node_obj->names[i];
    if (strcmp(kname, "id") != 0 && strcmp(kname, "type") != 0 &&
        strcmp(kname, "props") != 0 && strcmp(kname, "bindings") != 0 &&
        strcmp(kname, "validators") != 0 && strcmp(kname, "events") != 0 &&
        strcmp(kname, "children") != 0) {
      return UI_ERROR_PARSE_FAILED; /* additionalProperties: false */
    }
  }

  type_str = find_dom_obj_str(node_obj, "type");
  if (!type_str || type_str[0] == '\0') {
    return UI_ERROR_PARSE_FAILED; /* type is mandatory and non-empty */
  }

  field_val = find_dom_obj_val(node_obj, "id");
  if (field_val && field_val->type != JSONString) {
    return UI_ERROR_PARSE_FAILED;
  }

  field_val = find_dom_obj_val(node_obj, "props");
  if (field_val && field_val->type != JSONObject) {
    return UI_ERROR_PARSE_FAILED;
  }
  props_obj = field_val ? field_val->object_val : NULL;

  field_val = find_dom_obj_val(node_obj, "bindings");
  if (field_val && field_val->type != JSONObject) {
    return UI_ERROR_PARSE_FAILED;
  }
  bindings_obj = field_val ? field_val->object_val : NULL;

  field_val = find_dom_obj_val(node_obj, "validators");
  if (field_val && field_val->type != JSONArray) {
    return UI_ERROR_PARSE_FAILED;
  }
  val_arr = field_val ? field_val->array_val : NULL;

  field_val = find_dom_obj_val(node_obj, "events");
  if (field_val && field_val->type != JSONObject) {
    return UI_ERROR_PARSE_FAILED;
  }
  events_obj = field_val ? field_val->object_val : NULL;

  field_val = find_dom_obj_val(node_obj, "children");
  if (field_val && field_val->type != JSONArray) {
    return UI_ERROR_PARSE_FAILED;
  }
  children_arr = field_val ? field_val->array_val : NULL;

  /* Validate props */
  if (props_obj) {
    size_t pk;
    for (pk = 0; pk < props_obj->count; pk++) {
      JSON_Value_Type pt = props_obj->values[pk]->type;
      if (pt != JSONString && pt != JSONNumber && pt != JSONBoolean) {
        return UI_ERROR_PARSE_FAILED;
      }
    }
  }

  /* Validate bindings */
  if (bindings_obj) {
    size_t bk;
    for (bk = 0; bk < bindings_obj->count; bk++) {
      const char *bname = bindings_obj->names[bk];
      const JSON_Value *bval = bindings_obj->values[bk];
      if (strcmp(bname, "bind_cva") != 0 && strcmp(bname, "bind_text") != 0 &&
          strcmp(bname, "bind_disabled") != 0 &&
          strcmp(bname, "bind_visibility") != 0 &&
          strcmp(bname, "bind_signal") != 0) {
        return UI_ERROR_PARSE_FAILED; /* Unknown binding */
      }
      if (bval->type != JSONString) {
        return UI_ERROR_PARSE_FAILED;
      }
    }
  }

  /* Validate validators */
  if (val_arr) {
    rc = validate_validators_array(val_arr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Validate events */
  if (events_obj) {
    rc = validate_events_object(events_obj);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Validate children recursively */
  if (children_arr) {
    size_t c;
    for (c = 0; c < children_arr->count; c++) {
      const JSON_Value *c_val = children_arr->items[c];
      if (c_val->type != JSONObject) {
        return UI_ERROR_PARSE_FAILED;
      }
      rc = validate_node_object(c_val->object_val);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Validates a JSON schema string against strict schema rules.
 *
 * @param json_str The JSON string to validate.
 * @return UI_ERROR_NONE on success, or UI_ERROR_PARSE_FAILED /
 * UI_ERROR_INVALID_ARGUMENT on validation error.
 */
ui_error_t ui_runtime_schema_validate(const char *json_str) {
  JSON_Value *root_val = NULL;
  const JSON_Object *root_obj;
  const JSON_Value *type_val = NULL;
  const JSON_Value *routes_val = NULL;
  const JSON_Value *field_val = NULL;
  size_t i;
  const JSON_Array *routes_arr;
  size_t r;
  const JSON_Object *global_state_obj = NULL;
  cdd_c_error_t jrc;
  ui_error_t rc;

  if (!json_str) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  jrc = cdd_json_parse_string(json_str, &root_val);
  if (jrc != CDD_C_SUCCESS) {
    return ui_schema_map_cdd_parse_destroy(jrc);
  }

  if (root_val->type != JSONObject) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }
  root_obj = root_val->object_val;

  type_val = find_dom_obj_val(root_obj, "type");
  routes_val = find_dom_obj_val(root_obj, "routes");

  /* Check if this is a single node snippet or an app manifest */
  if (type_val != NULL && routes_val == NULL) {
    rc = validate_node_object(root_obj);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }
    return ui_schema_json_val_destroy(root_val, UI_ERROR_NONE);
  }

  /* App manifest validation */
  for (i = 0; i < root_obj->count; i++) {
    const char *kname = root_obj->names[i];
    if (strcmp(kname, "app_id") != 0 && strcmp(kname, "initial_route") != 0 &&
        strcmp(kname, "global_state") != 0 && strcmp(kname, "routes") != 0) {
      return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
    }
  }

  field_val = find_dom_obj_val(root_obj, "app_id");
  if (field_val && field_val->type != JSONString) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }

  field_val = find_dom_obj_val(root_obj, "initial_route");
  if (field_val && field_val->type != JSONString) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }

  field_val = find_dom_obj_val(root_obj, "global_state");
  if (field_val && field_val->type != JSONObject) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }
  global_state_obj = field_val ? field_val->object_val : NULL;

  if (!routes_val || routes_val->type != JSONArray) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }
  routes_arr = routes_val->array_val;

  if (global_state_obj) {
    size_t gk;
    for (gk = 0; gk < global_state_obj->count; gk++) {
      JSON_Value_Type gt = global_state_obj->values[gk]->type;
      if (gt != JSONString && gt != JSONNumber && gt != JSONBoolean) {
        return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
      }
    }
  }

  for (r = 0; r < routes_arr->count; r++) {
    const JSON_Value *r_val = routes_arr->items[r];
    const JSON_Object *r_obj;
    size_t rk;
    const char *path_str = NULL;
    const JSON_Object *node_root = NULL;

    if (r_val->type != JSONObject) {
      return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
    }
    r_obj = r_val->object_val;

    for (rk = 0; rk < r_obj->count; rk++) {
      const char *rkname = r_obj->names[rk];
      if (strcmp(rkname, "path") != 0 && strcmp(rkname, "title") != 0 &&
          strcmp(rkname, "root") != 0) {
        return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
      }
    }

    path_str = find_dom_obj_str(r_obj, "path");
    if (!path_str) {
      return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
    }

    node_root = find_dom_obj_obj(r_obj, "root");
    if (!node_root) {
      return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
    }
    rc = validate_node_object(node_root);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }
  }

  return ui_schema_json_val_destroy(root_val, UI_ERROR_NONE);
}

/**
 * @brief Serializes a validated JSON scalar (string, number, or boolean) into a
 * fixed-capacity character buffer.
 *
 * @param val Non-NULL JSON scalar value.
 * @param buf Destination string buffer.
 * @param buf_cap Capacity in bytes of `buf`.
 * @return `UI_ERROR_NONE` on success, or buffer overflow error.
 */
static ui_error_t serialize_scalar_json_val(const JSON_Value *val, char *buf,
                                            size_t buf_cap) {
  if (val->type == JSONString) {
    return ui_safe_string_copy(buf, buf_cap, val->string_val);
  }
  if (val->type == JSONNumber) {
    return ui_safe_string_format(buf, buf_cap, "%g", val->number_val);
  }
  return ui_safe_string_copy(buf, buf_cap, val->boolean_val ? "true" : "false");
}

/* Forward declaration for AST node parser */
static ui_error_t parse_ast_node(struct ui_arena *arena,
                                 const JSON_Object *node_obj,
                                 struct ui_runtime_node **out_node);

/**
 * @brief Parses an AST node and its subtrees from a cdd-c JSON object.
 *
 * @param arena The memory arena.
 * @param node_obj The JSON object for the node.
 * @param out_node Pointer to receive the parsed AST node.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
static ui_error_t parse_ast_node(struct ui_arena *arena,
                                 const JSON_Object *node_obj,
                                 struct ui_runtime_node **out_node) {
  struct ui_runtime_node *node;
  ui_error_t rc;
  const char *id_str = NULL;
  const char *type_str = NULL;
  const JSON_Object *props_obj = NULL;
  const JSON_Object *bindings_obj = NULL;
  const JSON_Array *val_arr = NULL;
  const JSON_Object *events_obj = NULL;
  const JSON_Array *children_arr = NULL;

  rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_node), 8, (void **)&node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  memset(node, 0, sizeof(struct ui_runtime_node));

  id_str = find_dom_obj_str(node_obj, "id");
  if (id_str) {
    rc = arena_strdup(arena, id_str, &node->id);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  type_str = find_dom_obj_str(node_obj, "type");
  rc = arena_strdup(arena, type_str, &node->type);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Props */
  props_obj = find_dom_obj_obj(node_obj, "props");
  if (props_obj) {
    size_t i;
    struct ui_runtime_prop *last_prop = NULL;

    for (i = 0; i < props_obj->count; i++) {
      const char *kname = props_obj->names[i];
      const JSON_Value *pval = props_obj->values[i];
      char val_buf[128];
      struct ui_runtime_prop *prop;

      rc = serialize_scalar_json_val(pval, val_buf, sizeof(val_buf));
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_prop), 8,
                          (void **)&prop);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      prop->next = NULL;
      rc = arena_strdup(arena, kname, &prop->key);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = arena_strdup(arena, val_buf, &prop->val);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      if (!last_prop) {
        node->props = prop;
      } else {
        last_prop->next = prop;
      }
      last_prop = prop;
    }
  }

  /* Bindings */
  bindings_obj = find_dom_obj_obj(node_obj, "bindings");
  if (bindings_obj) {
    size_t i;
    struct ui_runtime_binding *last_b = NULL;

    for (i = 0; i < bindings_obj->count; i++) {
      const char *bname = bindings_obj->names[i];
      const char *bval = bindings_obj->values[i]->string_val;
      struct ui_runtime_binding *b;

      rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_binding), 8,
                          (void **)&b);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      b->next = NULL;
      if (strcmp(bname, "bind_cva") == 0) {
        b->type = UI_RUNTIME_BINDING_CVA;
      } else if (strcmp(bname, "bind_text") == 0) {
        b->type = UI_RUNTIME_BINDING_TEXT;
      } else if (strcmp(bname, "bind_disabled") == 0) {
        b->type = UI_RUNTIME_BINDING_DISABLED;
      } else if (strcmp(bname, "bind_visibility") == 0) {
        b->type = UI_RUNTIME_BINDING_VISIBILITY;
      } else {
        b->type = UI_RUNTIME_BINDING_SIGNAL;
      }

      rc = arena_strdup(arena, bname, &b->target_prop);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = arena_strdup(arena, bval, &b->source_path);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      if (!last_b) {
        node->bindings = b;
      } else {
        last_b->next = b;
      }
      last_b = b;
    }
  }

  /* Validators */
  val_arr = find_dom_obj_arr(node_obj, "validators");
  if (val_arr) {
    size_t i;
    struct ui_runtime_validator_def *last_val = NULL;

    for (i = 0; i < val_arr->count; i++) {
      const JSON_Object *v_obj = val_arr->items[i]->object_val;
      const char *vtype_str = find_dom_obj_str(v_obj, "type");
      struct ui_runtime_validator_def *v;

      rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_validator_def), 8,
                          (void **)&v);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      v->next = NULL;
      v->param = NULL;
      v->int_param = 0;

      if (strcmp(vtype_str, "required") == 0) {
        v->type = UI_RUNTIME_VALIDATOR_REQUIRED;
      } else if (strcmp(vtype_str, "pattern") == 0) {
        const char *pat = find_dom_obj_str(v_obj, "pattern");
        v->type = UI_RUNTIME_VALIDATOR_PATTERN;
        if (pat) {
          rc = arena_strdup(arena, pat, &v->param);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        }
      } else if (strcmp(vtype_str, "min_length") == 0) {
        const JSON_Value *num_val = find_dom_obj_val(v_obj, "min_length");
        v->type = UI_RUNTIME_VALIDATOR_MIN_LENGTH;
        if (!num_val) {
          num_val = find_dom_obj_val(v_obj, "value");
        }
        v->int_param = (num_val && num_val->type == JSONNumber)
                           ? (int)num_val->number_val
                           : 0;
      } else {
        const JSON_Value *num_val = find_dom_obj_val(v_obj, "max_length");
        v->type = UI_RUNTIME_VALIDATOR_MAX_LENGTH;
        if (!num_val) {
          num_val = find_dom_obj_val(v_obj, "value");
        }
        v->int_param = (num_val && num_val->type == JSONNumber)
                           ? (int)num_val->number_val
                           : 0;
      }

      if (!last_val) {
        node->validators = v;
      } else {
        last_val->next = v;
      }
      last_val = v;
    }
  }

  /* Events & Workflows */
  events_obj = find_dom_obj_obj(node_obj, "events");
  if (events_obj) {
    size_t i;
    struct ui_runtime_workflow *last_wf = NULL;

    for (i = 0; i < events_obj->count; i++) {
      const char *ename = events_obj->names[i];
      const JSON_Object *evt_def = events_obj->values[i]->object_val;
      const JSON_Array *steps_arr;
      struct ui_runtime_workflow *wf;
      size_t s;
      struct ui_runtime_workflow_step *last_step = NULL;

      rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_workflow), 8,
                          (void **)&wf);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      wf->next = NULL;
      wf->first_step = NULL;

      rc = arena_strdup(arena, ename, &wf->event_name);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      steps_arr = find_dom_obj_arr(evt_def, "steps");

      for (s = 0; s < steps_arr->count; s++) {
        const JSON_Object *st_obj = steps_arr->items[s]->object_val;
        const char *step_id = find_dom_obj_str(st_obj, "stepId");
        const char *act_str = find_dom_obj_str(st_obj, "action");
        const char *target = find_dom_obj_str(st_obj, "target");
        const char *val = find_dom_obj_str(st_obj, "value");
        const char *criteria = find_dom_obj_str(st_obj, "successCriteria");
        struct ui_runtime_workflow_step *st;

        rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_workflow_step), 8,
                            (void **)&st);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
        st->next = NULL;

        if (step_id) {
          rc = arena_strdup(arena, step_id, &st->step_id);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        } else {
          st->step_id = NULL;
        }

        if (strcmp(act_str, "mutate_state") == 0) {
          st->action = UI_RUNTIME_ACTION_MUTATE_STATE;
        } else if (strcmp(act_str, "navigate") == 0) {
          st->action = UI_RUNTIME_ACTION_NAVIGATE;
        } else {
          st->action = UI_RUNTIME_ACTION_HTTP;
        }

        if (target) {
          rc = arena_strdup(arena, target, &st->target);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        } else {
          st->target = NULL;
        }

        if (val) {
          rc = arena_strdup(arena, val, &st->value);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        } else {
          st->value = NULL;
        }

        if (criteria) {
          rc = arena_strdup(arena, criteria, &st->success_criteria);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        } else {
          st->success_criteria = NULL;
        }

        if (!last_step) {
          wf->first_step = st;
        } else {
          last_step->next = st;
        }
        last_step = st;
      }

      if (!last_wf) {
        node->workflows = wf;
      } else {
        last_wf->next = wf;
      }
      last_wf = wf;
    }
  }

  /* Children */
  children_arr = find_dom_obj_arr(node_obj, "children");
  if (children_arr) {
    size_t c;
    struct ui_runtime_node *last_child = NULL;

    for (c = 0; c < children_arr->count; c++) {
      const JSON_Object *c_obj = children_arr->items[c]->object_val;
      struct ui_runtime_node *child_node = NULL;

      rc = parse_ast_node(arena, c_obj, &child_node);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      if (!last_child) {
        node->first_child = child_node;
      } else {
        last_child->next_sibling = child_node;
      }
      last_child = child_node;
    }
  }

  *out_node = node;
  return UI_ERROR_NONE;
}

/**
 * @brief Parses a validated JSON schema payload into an AST allocated on the
 * provided arena.
 *
 * @param arena The transient or persistent arena to allocate AST nodes on.
 * @param json_str The JSON string to parse.
 * @param out_manifest Pointer to receive the parsed application manifest.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_runtime_schema_parse(struct ui_arena *arena, const char *json_str,
                        struct ui_runtime_app_manifest **out_manifest) {
  ui_error_t rc;
  cdd_c_error_t jrc;
  JSON_Value *root_val = NULL;
  const JSON_Object *root_obj;
  struct ui_runtime_app_manifest *manifest;
  const char *app_id = NULL;
  const char *init_route = NULL;
  const JSON_Object *global_state_obj = NULL;
  const JSON_Array *routes_arr = NULL;
  size_t r;
  struct ui_runtime_route_def *last_route = NULL;

  if (!arena || !json_str || !out_manifest) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_runtime_schema_validate(json_str);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  jrc = cdd_json_parse_string(json_str, &root_val);
  if (jrc != CDD_C_SUCCESS) {
    return ui_schema_map_cdd_parse_destroy(jrc);
  }

  root_obj = root_val->object_val;
  rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_app_manifest), 8,
                      (void **)&manifest);
  if (rc != UI_ERROR_NONE) {
    return ui_schema_json_val_destroy(root_val, rc);
  }

  memset(manifest, 0, sizeof(struct ui_runtime_app_manifest));

  app_id = find_dom_obj_str(root_obj, "app_id");
  if (app_id) {
    rc = arena_strdup(arena, app_id, &manifest->app_id);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }
  }

  init_route = find_dom_obj_str(root_obj, "initial_route");
  if (init_route) {
    rc = arena_strdup(arena, init_route, &manifest->initial_route);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }
  }

  /* Global state */
  global_state_obj = find_dom_obj_obj(root_obj, "global_state");
  if (global_state_obj) {
    size_t i;
    struct ui_runtime_global_state_def *last_g = NULL;

    for (i = 0; i < global_state_obj->count; i++) {
      const char *kname = global_state_obj->names[i];
      const JSON_Value *gval = global_state_obj->values[i];
      char val_buf[128];
      struct ui_runtime_global_state_def *gdef;

      rc = serialize_scalar_json_val(gval, val_buf, sizeof(val_buf));
      if (rc != UI_ERROR_NONE) {
        return ui_schema_json_val_destroy(root_val, rc);
      }

      rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_global_state_def), 8,
                          (void **)&gdef);
      if (rc != UI_ERROR_NONE) {
        return ui_schema_json_val_destroy(root_val, rc);
      }

      gdef->next = NULL;
      rc = arena_strdup(arena, kname, &gdef->key);
      if (rc != UI_ERROR_NONE) {
        return ui_schema_json_val_destroy(root_val, rc);
      }
      rc = arena_strdup(arena, val_buf, &gdef->initial_val);
      if (rc != UI_ERROR_NONE) {
        return ui_schema_json_val_destroy(root_val, rc);
      }

      if (!last_g) {
        manifest->global_state = gdef;
      } else {
        last_g->next = gdef;
      }
      last_g = gdef;
    }
  }

  /* Routes */
  routes_arr = find_dom_obj_arr(root_obj, "routes");
  for (r = 0; r < routes_arr->count; r++) {
    const JSON_Object *r_obj = routes_arr->items[r]->object_val;
    const char *rpath = find_dom_obj_str(r_obj, "path");
    const char *rtitle = find_dom_obj_str(r_obj, "title");
    const JSON_Object *r_root = find_dom_obj_obj(r_obj, "root");
    struct ui_runtime_route_def *rdef;

    rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_route_def), 8,
                        (void **)&rdef);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }

    rdef->next = NULL;
    rdef->root_node = NULL;
    rc = arena_strdup(arena, rpath, &rdef->path);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }

    if (rtitle) {
      rc = arena_strdup(arena, rtitle, &rdef->title);
      if (rc != UI_ERROR_NONE) {
        return ui_schema_json_val_destroy(root_val, rc);
      }
    } else {
      rdef->title = NULL;
    }

    rc = parse_ast_node(arena, r_root, &rdef->root_node);
    if (rc != UI_ERROR_NONE) {
      return ui_schema_json_val_destroy(root_val, rc);
    }

    if (!last_route) {
      manifest->routes = rdef;
    } else {
      last_route->next = rdef;
    }
    last_route = rdef;
  }

  *out_manifest = manifest;
  return ui_schema_json_val_destroy(root_val, UI_ERROR_NONE);
}

/**
 * @brief Parses a single widget node JSON snippet into an AST node allocated on
 * the arena.
 *
 * @param arena The arena to allocate on.
 * @param json_str The JSON node snippet.
 * @param out_node Pointer to receive the root AST node.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_runtime_schema_parse_node(struct ui_arena *arena,
                                        const char *json_str,
                                        struct ui_runtime_node **out_node) {
  ui_error_t rc;
  cdd_c_error_t jrc;
  JSON_Value *root_val = NULL;
  const JSON_Object *root_obj = NULL;
  struct ui_runtime_node *parsed_node = NULL;

  if (!arena || !json_str || !out_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_runtime_schema_validate(json_str);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  jrc = cdd_json_parse_string(json_str, &root_val);
  if (jrc != CDD_C_SUCCESS) {
    return ui_schema_map_cdd_parse_destroy(jrc);
  }

  root_obj = root_val->object_val;
  rc = parse_ast_node(arena, root_obj, &parsed_node);
  if (rc != UI_ERROR_NONE) {
    return ui_schema_json_val_destroy(root_val, rc);
  }
  *out_node = parsed_node;
  return ui_schema_json_val_destroy(root_val, UI_ERROR_NONE);
}
