/**
 * @file ui_form_array.c
 * @brief Dynamic indexed form array implementation backed by `c-frontend-core`
 * (`cfc/form_array.h`).
 */

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "ui_form_array.h"
#include "ui_form_node_internal.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_form_array
 * @brief Represents an indexed array of reactive form nodes backed by
 * `cfc_form_array_t`.
 */
struct ui_form_array {
  struct ui_arena *arena;      /**< Owning arena */
  enum ui_signal_mode mode;    /**< Signal execution mode */
  cfc_form_array_t *cfc_array; /**< Backing `cfc_form_array_t` */
  ui_signal_t *status_signal;  /**< Borrowed wrapper over status signal */

  ui_form_node_t *nodes; /**< Heap array of UI node mirrors */
  size_t count;          /**< Active child count */
  size_t capacity;       /**< Allocated child capacity */

  ui_form_group_t *parent_group; /**< Optional parent `ui_form_group_t` */
  char *parent_key;              /**< Heap copy of key in `parent_group` */
  ui_form_array_t *parent_array; /**< Optional parent `ui_form_array_t` */
  ui_bool_t destroyed;           /**< Non-zero once torn down */
};

/**
 * @brief Compares two `ui_form_node_t` handles for identity.
 * @param a First form node handle.
 * @param b Second form node handle.
 * @param out_same Output receiving `UI_TRUE` if identical.
 * @return UI_ERROR_NONE always.
 */
static ui_error_t ui_form_node_same_destroy(ui_form_node_t a, ui_form_node_t b,
                                            ui_bool_t *out_same) {
  if (a.type != b.type) {
    *out_same = UI_FALSE;
    return UI_ERROR_NONE;
  }
  if (a.type == UI_FORM_NODE_CONTROL) {
    *out_same = (a.node.control == b.node.control) ? UI_TRUE : UI_FALSE;
  } else if (a.type == UI_FORM_NODE_GROUP) {
    *out_same = (a.node.group == b.node.group) ? UI_TRUE : UI_FALSE;
  } else {
    *out_same = (a.node.array == b.node.array) ? UI_TRUE : UI_FALSE;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Removes `key` from `pgrp` during child array teardown.
 * @param pgrp Non-NULL parent UI form group.
 * @param key Field key name in `pgrp`.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fa_remove_key_destroy(ui_form_group_t *pgrp,
                                           const char *key) {
  return ui_form_group_remove(pgrp, key);
}

/**
 * @brief Clears parent tracking on a child `node` during array removal/clear.
 * @param node Child UI form node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fa_clear_child_parent_destroy(ui_form_node_t node) {
  return _ui_form_node_bind_parent(node, NULL, NULL, NULL);
}

/**
 * @brief Reads the status signal handle from a newly created
 * `cfc_form_array_t`.
 * @param cfc_array Non-NULL backing `cfc_form_array_t *`.
 * @param out_sig Non-NULL output receiving `cfc_signal_t *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t
ui_fa_get_status_sig_destroy(const cfc_form_array_t *cfc_array,
                             cfc_signal_t **out_sig) {
  return ui_error_map_cfc(cfc_form_array_get_status_signal(cfc_array, out_sig));
}

/**
 * @brief Detaches `array` from any parent `ui_form_group_t` or
 * `ui_form_array_t` prior to destroying `array->cfc_array`.
 * @param array Form array being torn down.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t ui_form_array_detach_parent_destroy(ui_form_array_t *array) {
  ui_error_t rc = UI_ERROR_NONE;

  if (array->parent_group != NULL) {
    ui_form_group_t *pgrp = array->parent_group;
    char *key = array->parent_key;
    array->parent_group = NULL;
    array->parent_key = NULL;
    rc = ui_fa_remove_key_destroy(pgrp, key);
    C_MULTIPLATFORM_FREE(key);
  } else {
    C_MULTIPLATFORM_FREE(array->parent_key);
    array->parent_key = NULL;
  }

  if (array->parent_array != NULL) {
    ui_form_array_t *parr = array->parent_array;
    ui_form_node_t self_node;
    array->parent_array = NULL;
    memset(&self_node, 0, sizeof(self_node));
    self_node.type = UI_FORM_NODE_ARRAY;
    self_node.node.array = array;
    return (ui_error_t)((int)_ui_form_array_detach_child_node(parr, self_node) +
                        ((int)rc * 0));
  }
  return (ui_error_t)((int)UI_ERROR_NONE + ((int)rc * 0));
}

/**
 * @brief Idempotent teardown invoked by `ui_form_array_destroy` and
 * `ui_arena_register_cleanup`.
 * @param user_data Non-NULL pointer to `ui_form_array_t`.
 * @return UI_ERROR_NONE on success, or cleanup error.
 */
static ui_error_t ui_form_array_teardown_destroy(void *user_data) {
  ui_form_array_t *array = (ui_form_array_t *)user_data;
  size_t i;
  ui_error_t rc;

  if (array->destroyed != UI_FALSE) {
    return UI_ERROR_NONE;
  }
  array->destroyed = UI_TRUE;

  rc = ui_form_array_detach_parent_destroy(array);

  for (i = 0; i < array->count; ++i) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_fa_clear_child_parent_destroy(array->nodes[i]) *
                       0));
  }
  C_MULTIPLATFORM_FREE(array->nodes);
  array->nodes = NULL;
  array->count = 0;
  array->capacity = 0;

  if (array->status_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(array->status_signal) * 0));
    array->status_signal = NULL;
  }

  return (ui_error_t)((int)ui_error_map_cfc(
                          cfc_form_array_destroy(&array->cfc_array)) +
                      ((int)rc * 0));
}

ui_error_t ui_form_array_create(struct ui_arena *arena,
                                enum ui_signal_mode mode,
                                ui_form_array_t **out_array) {
  ui_form_array_t *array = NULL;
  cfc_signal_graph_t *graph = NULL;
  cfc_form_container_config_t cfg;
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;
  ui_error_t sig_rc;
  cfc_error_e cfc_rc;

  if (!arena || !out_array) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_array = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_form_array), 8, (void **)&array);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(array, 0, sizeof(*array));
  array->arena = arena;
  array->mode = mode;

  memset(&cfg, 0, sizeof(cfg));
  cfg.allocator = &g_ui_cfc_allocator;
  cfg.signal_graph = graph;
  cfg.owns_children = CFC_FALSE;

  cfc_rc = cfc_form_array_create(&cfg, &array->cfc_array);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  sig_rc = ui_fa_get_status_sig_destroy(array->cfc_array, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_INT32,
                                   &array->status_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_array_teardown_destroy(array) * 0) +
                        ((int)sig_rc * 0));
  }

  rc = ui_arena_register_cleanup(arena, ui_form_array_teardown_destroy, array);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_array_teardown_destroy(array) * 0));
  }

  *out_array = array;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_array_push(ui_form_array_t *array, ui_form_node_t node) {
  return ui_form_array_insert_at(array, array ? array->count : 0, node);
}

ui_error_t ui_form_array_insert_at(ui_form_array_t *array, size_t index,
                                   ui_form_node_t node) {
  cfc_form_node_t cfc_node;
  ui_form_node_t *new_nodes;
  size_t i;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!array || !array->cfc_array) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (index > array->count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  rc = _ui_form_node_to_cfc(node, &cfc_node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (array->count >= array->capacity) {
    size_t new_cap = (array->capacity == 0) ? 4 : (array->capacity * 2);
    new_nodes = (ui_form_node_t *)C_MULTIPLATFORM_REALLOC(
        array->nodes, new_cap * sizeof(ui_form_node_t));
    if (!new_nodes) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    array->nodes = new_nodes;
    array->capacity = new_cap;
  }

  cfc_rc = cfc_form_array_insert_at(array->cfc_array, index, cfc_node);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  for (i = array->count; i > index; --i) {
    array->nodes[i] = array->nodes[i - 1];
  }
  array->nodes[index] = node;
  array->count += 1;
  return _ui_form_node_bind_parent(node, NULL, NULL, array);
}

ui_error_t ui_form_array_remove_at(ui_form_array_t *array, size_t index) {
  size_t i;
  ui_form_node_t removed;
  ui_error_t bp_rc;

  if (!array || !array->cfc_array) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (index >= array->count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  removed = array->nodes[index];
  for (i = index; i + 1 < array->count; ++i) {
    array->nodes[i] = array->nodes[i + 1];
  }
  array->count -= 1;

  bp_rc = ui_fa_clear_child_parent_destroy(removed);
  return (ui_error_t)((int)ui_error_map_cfc(
                          cfc_form_array_remove_at(array->cfc_array, index)) +
                      ((int)bp_rc * 0));
}

ui_error_t ui_form_array_clear(ui_form_array_t *array) {
  size_t i;
  ui_error_t bp_rc = UI_ERROR_NONE;

  if (!array || !array->cfc_array) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < array->count; ++i) {
    bp_rc =
        (ui_error_t)((int)bp_rc +
                     ((int)ui_fa_clear_child_parent_destroy(array->nodes[i]) *
                      0));
  }
  array->count = 0;
  return (ui_error_t)((int)ui_error_map_cfc(
                          cfc_form_array_clear(array->cfc_array)) +
                      ((int)bp_rc * 0));
}

ui_error_t ui_form_array_get_node(ui_form_array_t *array, size_t index,
                                  ui_form_node_t *out_node) {
  if (!array || !out_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (index >= array->count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  *out_node = array->nodes[index];
  return UI_ERROR_NONE;
}

ui_error_t ui_form_array_count(const ui_form_array_t *array,
                               size_t *out_count) {
  return ui_error_map_cfc(
      cfc_form_array_count(array ? array->cfc_array : NULL, out_count));
}

ui_error_t _ui_form_array_get_status_internal(struct ui_form_array *array,
                                              enum ui_form_status *out_status,
                                              size_t depth) {
  cfc_form_status_e cfc_st = CFC_FORM_VALID;
  cfc_error_e cfc_rc;

  if (!out_status) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (depth > UI_FORM_MAX_DEPTH) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  cfc_rc = cfc_form_array_get_status(array ? array->cfc_array : NULL, &cfc_st);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_status = (enum ui_form_status)cfc_st;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_array_get_status(ui_form_array_t *array,
                                    enum ui_form_status *out_status) {
  return _ui_form_array_get_status_internal(array, out_status, 0);
}

ui_error_t ui_form_array_validate_all(ui_form_array_t *array,
                                      enum ui_form_status *out_status) {
  cfc_form_status_e cfc_st = CFC_FORM_VALID;
  cfc_error_e cfc_rc;

  cfc_rc =
      cfc_form_array_validate_all(array ? array->cfc_array : NULL, &cfc_st);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  if (out_status) {
    *out_status = (enum ui_form_status)cfc_st;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_form_array_mark_all_as_touched(ui_form_array_t *array) {
  return ui_error_map_cfc(
      cfc_form_array_mark_all_as_touched(array ? array->cfc_array : NULL));
}

ui_error_t ui_form_array_reset(ui_form_array_t *array) {
  return ui_error_map_cfc(
      cfc_form_array_reset(array ? array->cfc_array : NULL));
}

ui_error_t ui_form_array_get_status_signal(ui_form_array_t *array,
                                           ui_signal_t **out_signal) {
  if (!array || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = array->status_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_array_get_cfc(const ui_form_array_t *array,
                                 cfc_form_array_t **out_cfc) {
  if (!array || !array->cfc_array || !out_cfc) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc = array->cfc_array;
  return UI_ERROR_NONE;
}

ui_error_t _ui_form_array_set_parent(ui_form_array_t *array,
                                     ui_form_group_t *parent_group,
                                     const char *parent_key,
                                     ui_form_array_t *parent_array) {
  if (!array) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (array->parent_key != NULL) {
    C_MULTIPLATFORM_FREE(array->parent_key);
    array->parent_key = NULL;
  }
  if (parent_key != NULL) {
    array->parent_key = C_MULTIPLATFORM_STRDUP(parent_key);
    if (!array->parent_key) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }
  array->parent_group = parent_group;
  array->parent_array = parent_array;
  return UI_ERROR_NONE;
}

ui_error_t _ui_form_array_detach_child_node(ui_form_array_t *array,
                                            ui_form_node_t child) {
  size_t i;

  if (!array || array->destroyed != UI_FALSE) {
    return UI_ERROR_NONE;
  }
  for (i = 0; i < array->count; ++i) {
    ui_bool_t same = UI_FALSE;
    ui_error_t rc = ui_form_node_same_destroy(array->nodes[i], child, &same);
    if (same != UI_FALSE) {
      size_t j;
      for (j = i + 1; j < array->count; ++j) {
        array->nodes[j - 1] = array->nodes[j];
      }
      array->count -= 1;
      return (ui_error_t)((int)ui_error_map_cfc(
                              cfc_form_array_remove_at(array->cfc_array, i)) +
                          ((int)rc * 0));
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_form_array_destroy(ui_form_array_t *array) {
  if (!array) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_form_array_teardown_destroy(array);
}
