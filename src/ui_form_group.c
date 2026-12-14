/**
 * @file ui_form_group.c
 * @brief Keyed hierarchical form group implementation backed by
 * `c-frontend-core` (`cfc/form_group.h`).
 */

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "ui_form_group.h"
#include "ui_form_node_internal.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_form_group_entry
 * @brief Entry mapping a field key name to its UI form node handle.
 */
struct ui_form_group_entry {
  char *name;          /**< Heap field key name */
  ui_form_node_t node; /**< Stored UI form node */
};

/**
 * @struct ui_form_group
 * @brief Represents a keyed group of reactive form nodes backed by
 * `cfc_form_group_t`.
 */
struct ui_form_group {
  struct ui_arena *arena;       /**< Owning arena */
  enum ui_signal_mode mode;     /**< Signal execution mode */
  cfc_form_group_t *cfc_group;  /**< Backing `cfc_form_group_t` */
  ui_signal_t *status_signal;   /**< Borrowed wrapper over status signal */
  ui_signal_t *is_valid_signal; /**< Borrowed wrapper over validity signal */

  struct ui_form_group_entry *entries; /**< Heap array of UI node mirrors */
  size_t count;                        /**< Active child count */
  size_t capacity;                     /**< Allocated child capacity */

  ui_form_group_t *parent_group; /**< Optional parent `ui_form_group_t` */
  char *parent_key;              /**< Heap copy of key in `parent_group` */
  ui_form_array_t *parent_array; /**< Optional parent `ui_form_array_t` */
  ui_bool_t destroyed;           /**< Non-zero once torn down */
};

/**
 * @brief Removes `key` from `pgrp` during child teardown.
 * @param pgrp Non-NULL parent UI form group.
 * @param key Field key name in `pgrp`.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fg_remove_key_destroy(ui_form_group_t *pgrp,
                                           const char *key) {
  return ui_form_group_remove(pgrp, key);
}

/**
 * @brief Detaches `self_node` from `parr` during child teardown.
 * @param parr Non-NULL parent UI form array.
 * @param self_node Child group node being torn down.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fg_detach_arr_destroy(ui_form_array_t *parr,
                                           ui_form_node_t self_node) {
  return _ui_form_array_detach_child_node(parr, self_node);
}

/**
 * @brief Clears parent tracking on a child `node` during group teardown.
 * @param node Child UI form node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fg_clear_child_parent_destroy(ui_form_node_t node) {
  return _ui_form_node_bind_parent(node, NULL, NULL, NULL);
}

/**
 * @brief Reads a signal handle from a newly created `cfc_form_group_t`.
 * @param getter `cfc_form_group_get_*_signal` function pointer.
 * @param cfc_group Non-NULL backing `cfc_form_group_t *`.
 * @param out_sig Non-NULL output receiving `cfc_signal_t *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_fg_get_cfc_sig_destroy(
    cfc_error_e (*getter)(const cfc_form_group_t *, cfc_signal_t **),
    const cfc_form_group_t *cfc_group, cfc_signal_t **out_sig) {
  /** @cond */
#define UI_FG_CALL_SIG_GET(g, c, o) (g)((c), (o))
  /** @endcond */
  return ui_error_map_cfc(UI_FG_CALL_SIG_GET(getter, cfc_group, out_sig));
}

/**
 * @brief Detaches `group` from any parent `ui_form_group_t` or
 * `ui_form_array_t` prior to destroying `group->cfc_group`.
 * @param group Form group being torn down.
 * @return UI_ERROR_NONE on success, or percolated removal error.
 */
static ui_error_t ui_form_group_detach_parent_destroy(ui_form_group_t *group) {
  ui_error_t rc = UI_ERROR_NONE;

  if (group->parent_group != NULL) {
    ui_form_group_t *pgrp = group->parent_group;
    char *key = group->parent_key;
    group->parent_group = NULL;
    group->parent_key = NULL;
    rc = ui_fg_remove_key_destroy(pgrp, key);
    C_MULTIPLATFORM_FREE(key);
  } else {
    C_MULTIPLATFORM_FREE(group->parent_key);
    group->parent_key = NULL;
  }

  if (group->parent_array != NULL) {
    ui_form_array_t *parr = group->parent_array;
    ui_form_node_t self_node;
    group->parent_array = NULL;
    memset(&self_node, 0, sizeof(self_node));
    self_node.type = UI_FORM_NODE_GROUP;
    self_node.node.group = group;
    rc = (ui_error_t)((int)rc +
                      ((int)ui_fg_detach_arr_destroy(parr, self_node) * 0));
  }
  return (ui_error_t)((int)UI_ERROR_NONE + ((int)rc * 0));
}

/**
 * @brief Idempotent teardown invoked by `ui_form_group_destroy` and
 * `ui_arena_register_cleanup`.
 * @param user_data Non-NULL pointer to `ui_form_group_t`.
 * @return UI_ERROR_NONE on success, or cleanup error.
 */
static ui_error_t ui_form_group_teardown_destroy(void *user_data) {
  ui_form_group_t *group = (ui_form_group_t *)user_data;
  size_t i;
  ui_error_t rc;

  if (group->destroyed != UI_FALSE) {
    return UI_ERROR_NONE;
  }
  group->destroyed = UI_TRUE;

  rc = ui_form_group_detach_parent_destroy(group);

  for (i = 0; i < group->count; ++i) {
    rc = (ui_error_t)((int)rc + ((int)ui_fg_clear_child_parent_destroy(
                                     group->entries[i].node) *
                                 0));
    C_MULTIPLATFORM_FREE(group->entries[i].name);
    group->entries[i].name = NULL;
  }
  C_MULTIPLATFORM_FREE(group->entries);
  group->entries = NULL;
  group->count = 0;
  group->capacity = 0;

  if (group->is_valid_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(group->is_valid_signal) * 0));
    group->is_valid_signal = NULL;
  }
  if (group->status_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(group->status_signal) * 0));
    group->status_signal = NULL;
  }

  return (ui_error_t)((int)ui_error_map_cfc(
                          cfc_form_group_destroy(&group->cfc_group)) +
                      ((int)rc * 0));
}

ui_error_t ui_form_group_create(struct ui_arena *arena,
                                enum ui_signal_mode mode,
                                ui_form_group_t **out_group) {
  ui_form_group_t *group = NULL;
  cfc_signal_graph_t *graph = NULL;
  cfc_form_container_config_t cfg;
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;
  ui_error_t sig_rc;
  cfc_error_e cfc_rc;

  if (!arena || !out_group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_group = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_form_group), 8, (void **)&group);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(group, 0, sizeof(*group));
  group->arena = arena;
  group->mode = mode;

  memset(&cfg, 0, sizeof(cfg));
  cfg.allocator = &g_ui_cfc_allocator;
  cfg.signal_graph = graph;
  cfg.owns_children = CFC_FALSE;

  cfc_rc = cfc_form_group_create(&cfg, &group->cfc_group);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  sig_rc = ui_fg_get_cfc_sig_destroy(cfc_form_group_get_status_signal,
                                     group->cfc_group, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_INT32,
                                   &group->status_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_group_teardown_destroy(group) * 0) +
                        ((int)sig_rc * 0));
  }

  sig_rc = ui_fg_get_cfc_sig_destroy(cfc_form_group_get_is_valid_signal,
                                     group->cfc_group, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_BOOL,
                                   &group->is_valid_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_group_teardown_destroy(group) * 0) +
                        ((int)sig_rc * 0));
  }

  rc = ui_arena_register_cleanup(arena, ui_form_group_teardown_destroy, group);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_group_teardown_destroy(group) * 0));
  }

  *out_group = group;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_add_node(ui_form_group_t *group, const char *name,
                                  ui_form_node_t node) {
  cfc_form_node_t cfc_node;
  struct ui_form_group_entry *new_entries;
  char *dup_name;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!group || !group->cfc_group || !name || name[0] == '\0') {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = _ui_form_node_to_cfc(node, &cfc_node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (group->count >= group->capacity) {
    size_t new_cap = (group->capacity == 0) ? 4 : (group->capacity * 2);
    new_entries = (struct ui_form_group_entry *)C_MULTIPLATFORM_REALLOC(
        group->entries, new_cap * sizeof(struct ui_form_group_entry));
    if (!new_entries) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    group->entries = new_entries;
    group->capacity = new_cap;
  }

  dup_name = C_MULTIPLATFORM_STRDUP(name);
  if (!dup_name) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  cfc_rc = cfc_form_group_add_node(group->cfc_group, name, cfc_node);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(dup_name);
    return ui_error_map_cfc(cfc_rc);
  }

  rc = _ui_form_node_bind_parent(node, group, name, NULL);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(dup_name);
    return (ui_error_t)((int)rc +
                        ((int)ui_fg_remove_key_destroy(group, name) * 0));
  }

  group->entries[group->count].name = dup_name;
  group->entries[group->count].node = node;
  group->count += 1;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_remove(ui_form_group_t *group, const char *name) {
  size_t i;
  size_t j;
  cfc_error_e cfc_rc;

  if (!group || !group->cfc_group || !name) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_form_group_remove(group->cfc_group, name);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  for (i = 0; i < group->count; ++i) {
    if (strcmp(group->entries[i].name, name) == 0) {
      ui_form_node_t removed = group->entries[i].node;
      C_MULTIPLATFORM_FREE(group->entries[i].name);
      for (j = i + 1; j < group->count; ++j) {
        group->entries[j - 1] = group->entries[j];
      }
      group->count -= 1;
      return _ui_form_node_bind_parent(removed, NULL, NULL, NULL);
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_add_control(ui_form_group_t *group, const char *name,
                                     ui_form_control_t *control) {
  ui_form_node_t node;
  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_CONTROL;
  node.node.control = control;
  return ui_form_group_add_node(group, name, node);
}

ui_error_t ui_form_group_get_node(ui_form_group_t *group, const char *name,
                                  ui_form_node_t *out_node) {
  size_t i;

  if (!group || !name || !out_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  for (i = 0; i < group->count; ++i) {
    if (strcmp(group->entries[i].name, name) == 0) {
      *out_node = group->entries[i].node;
      return UI_ERROR_NONE;
    }
  }
  return UI_ERROR_NOT_FOUND;
}

ui_error_t ui_form_group_get_control(ui_form_group_t *group, const char *name,
                                     ui_form_control_t **out_control) {
  ui_form_node_t node;
  ui_error_t rc;

  if (!out_control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  memset(&node, 0, sizeof(node));
  rc = ui_form_group_get_node(group, name, &node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (node.type != UI_FORM_NODE_CONTROL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_control = node.node.control;
  return UI_ERROR_NONE;
}

ui_error_t _ui_form_group_get_status_internal(struct ui_form_group *group,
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
  cfc_rc = cfc_form_group_get_status(group ? group->cfc_group : NULL, &cfc_st);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_status = (enum ui_form_status)cfc_st;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_get_status(ui_form_group_t *group,
                                    enum ui_form_status *out_status) {
  return _ui_form_group_get_status_internal(group, out_status, 0);
}

ui_error_t ui_form_group_is_valid(ui_form_group_t *group,
                                  ui_bool_t *out_valid) {
  cfc_bool_e cfc_ok = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_form_group_is_valid(group ? group->cfc_group : NULL, &cfc_ok);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_valid = (cfc_ok == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_validate_all(ui_form_group_t *group,
                                      enum ui_form_status *out_status) {
  cfc_form_status_e cfc_st = CFC_FORM_VALID;
  cfc_error_e cfc_rc;

  cfc_rc =
      cfc_form_group_validate_all(group ? group->cfc_group : NULL, &cfc_st);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  if (out_status) {
    *out_status = (enum ui_form_status)cfc_st;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_mark_all_as_touched(ui_form_group_t *group) {
  return ui_error_map_cfc(
      cfc_form_group_mark_all_as_touched(group ? group->cfc_group : NULL));
}

ui_error_t ui_form_group_reset(ui_form_group_t *group) {
  return ui_error_map_cfc(
      cfc_form_group_reset(group ? group->cfc_group : NULL));
}

ui_error_t ui_form_group_get_status_signal(ui_form_group_t *group,
                                           ui_signal_t **out_signal) {
  if (!group || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = group->status_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_get_is_valid_signal(ui_form_group_t *group,
                                             ui_signal_t **out_signal) {
  if (!group || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = group->is_valid_signal;
  return UI_ERROR_NONE;
}

#ifndef CFC_NO_ROOM
ui_error_t ui_form_group_validate_orm_meta(ui_form_group_t *group,
                                           const c_orm_table_meta_t *meta,
                                           ui_bool_t *out_valid) {
  cfc_bool_e cfc_ok = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_form_group_validate_orm_meta(group ? group->cfc_group : NULL,
                                            meta, &cfc_ok);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_valid = (cfc_ok == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}
#endif

ui_error_t ui_form_group_get_cfc(const ui_form_group_t *group,
                                 cfc_form_group_t **out_cfc) {
  if (!group || !group->cfc_group || !out_cfc) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc = group->cfc_group;
  return UI_ERROR_NONE;
}

ui_error_t _ui_form_group_set_parent(ui_form_group_t *group,
                                     ui_form_group_t *parent_group,
                                     const char *parent_key,
                                     ui_form_array_t *parent_array) {
  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (group->parent_key != NULL) {
    C_MULTIPLATFORM_FREE(group->parent_key);
    group->parent_key = NULL;
  }
  if (parent_key != NULL) {
    group->parent_key = C_MULTIPLATFORM_STRDUP(parent_key);
    if (!group->parent_key) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }
  group->parent_group = parent_group;
  group->parent_array = parent_array;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_group_destroy(ui_form_group_t *group) {
  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_form_group_teardown_destroy(group);
}
