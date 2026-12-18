/**
 * @file ui_runtime_schema_validate.c
 * @brief Strict JSON schema validation and JSON DOM lookup helpers for
 * runtime-defined UI manifests and widget subtrees.
 */

/* clang-format off */
#include "ui_runtime_schema_internal.h"
#include <string.h>
/* clang-format on */

ui_error_t ui_schema_map_cdd_parse_destroy(cdd_c_error_t jrc) {
  return (jrc == CDD_C_SUCCESS) ? UI_ERROR_NONE : UI_ERROR_PARSE_FAILED;
}

ui_error_t ui_schema_json_val_destroy(JSON_Value *val, ui_error_t prev_err) {
  cdd_c_error_t fr = cdd_json_value_free(val);
  return ui_error_coalesce_destroy(prev_err,
                                   ui_schema_map_cdd_parse_destroy(fr));
}

const JSON_Value *find_ui_schema_dom_obj_val(const JSON_Object *obj,
                                             const char *key) {
  size_t i;
  for (i = 0; i < obj->count; i++) {
    if (strcmp(obj->names[i], key) == 0) {
      return obj->values[i];
    }
  }
  return NULL;
}

const char *find_ui_schema_dom_obj_str(const JSON_Object *obj,
                                       const char *key) {
  const JSON_Value *val = find_ui_schema_dom_obj_val(obj, key);
  return (val && val->type == JSONString) ? val->string_val : NULL;
}

const JSON_Object *find_ui_schema_dom_obj_obj(const JSON_Object *obj,
                                              const char *key) {
  const JSON_Value *val = find_ui_schema_dom_obj_val(obj, key);
  return (val && val->type == JSONObject) ? val->object_val : NULL;
}

const JSON_Array *find_ui_schema_dom_obj_arr(const JSON_Object *obj,
                                             const char *key) {
  const JSON_Value *val = find_ui_schema_dom_obj_val(obj, key);
  return (val && val->type == JSONArray) ? val->array_val : NULL;
}

/* Forward declaration for recursive node validation */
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

    type_str = find_ui_schema_dom_obj_str(v_obj, "type");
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

    steps_arr = find_ui_schema_dom_obj_arr(evt_def, "steps");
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

      action_str = find_ui_schema_dom_obj_str(st_obj, "action");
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

  type_str = find_ui_schema_dom_obj_str(node_obj, "type");
  if (!type_str || type_str[0] == '\0') {
    return UI_ERROR_PARSE_FAILED; /* type is mandatory and non-empty */
  }

  field_val = find_ui_schema_dom_obj_val(node_obj, "id");
  if (field_val && field_val->type != JSONString) {
    return UI_ERROR_PARSE_FAILED;
  }

  field_val = find_ui_schema_dom_obj_val(node_obj, "props");
  if (field_val && field_val->type != JSONObject) {
    return UI_ERROR_PARSE_FAILED;
  }
  props_obj = field_val ? field_val->object_val : NULL;

  field_val = find_ui_schema_dom_obj_val(node_obj, "bindings");
  if (field_val && field_val->type != JSONObject) {
    return UI_ERROR_PARSE_FAILED;
  }
  bindings_obj = field_val ? field_val->object_val : NULL;

  field_val = find_ui_schema_dom_obj_val(node_obj, "validators");
  if (field_val && field_val->type != JSONArray) {
    return UI_ERROR_PARSE_FAILED;
  }
  val_arr = field_val ? field_val->array_val : NULL;

  field_val = find_ui_schema_dom_obj_val(node_obj, "events");
  if (field_val && field_val->type != JSONObject) {
    return UI_ERROR_PARSE_FAILED;
  }
  events_obj = field_val ? field_val->object_val : NULL;

  field_val = find_ui_schema_dom_obj_val(node_obj, "children");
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

  type_val = find_ui_schema_dom_obj_val(root_obj, "type");
  routes_val = find_ui_schema_dom_obj_val(root_obj, "routes");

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

  field_val = find_ui_schema_dom_obj_val(root_obj, "app_id");
  if (field_val && field_val->type != JSONString) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }

  field_val = find_ui_schema_dom_obj_val(root_obj, "initial_route");
  if (field_val && field_val->type != JSONString) {
    return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
  }

  field_val = find_ui_schema_dom_obj_val(root_obj, "global_state");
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

    path_str = find_ui_schema_dom_obj_str(r_obj, "path");
    if (!path_str) {
      return ui_schema_json_val_destroy(root_val, UI_ERROR_PARSE_FAILED);
    }

    node_root = find_ui_schema_dom_obj_obj(r_obj, "root");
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
