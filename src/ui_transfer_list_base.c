/**
 * @file ui_transfer_list_base.c
 * @brief Transfer list base implementation.
 */
/* clang-format off */
#include "ui_transfer_list_base.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for transfer list unit tests. */
int g_transfer_mock_fail = 0;
#endif

/**
 * @brief Frees a linked list of transfer list items.
 *
 * @param head Head of the item linked list (may be NULL).
 * @return UI_ERROR_NONE on success, or a fault-injected error code.
 */
static ui_error_t transfer_list_items_free(struct ui_transfer_list_item *head) {
  struct ui_transfer_list_item *curr = head;
  struct ui_transfer_list_item *next_item = NULL;

  while (curr) {
    next_item = curr->next;
    C_MULTIPLATFORM_FREE(curr);
    curr = next_item;
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_transfer_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  return UI_ERROR_NONE;
}

/**
 * @brief Fires the registered CVA `on_change` callback with a transient payload
 * snapshot, freeing the transient buffer immediately after the callback
 * returns.
 *
 * @param list Transfer list instance.
 * @return Callback status or UI_ERROR_NONE.
 */
static ui_error_t trigger_cva_change(struct ui_transfer_list_base *list) {
  struct ui_transfer_list_payload *pl = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (list->cva_on_change) {
    union ui_signal_payload payload;
    pl = (struct ui_transfer_list_payload *)C_MULTIPLATFORM_MALLOC(
        sizeof(struct ui_transfer_list_payload));
    if (pl) {
      pl->left_list = list->left_list;
      pl->right_list = list->right_list;
      payload.ptr_val = pl;
      rc = list->cva_on_change(payload, list->cva_on_change_user_data);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
  }

cleanup:
  if (pl) {
    C_MULTIPLATFORM_FREE(pl);
  }
  return rc;
}

/**
 * @brief Fires the registered CVA `on_touched` callback if present.
 *
 * @param list Transfer list instance.
 * @return Callback status or UI_ERROR_NONE.
 */
static ui_error_t trigger_cva_touched(struct ui_transfer_list_base *list) {
  if (list->cva_on_touched) {
    return list->cva_on_touched(list->cva_on_touched_user_data);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief CVA `write_value` implementation replacing the left and right item
 * lists after freeing any previously owned item lists.
 *
 * @param component Transfer list instance.
 * @param value Signal payload whose `ptr_val` points to an allocated
 * `ui_transfer_list_payload` (or NULL).
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t transfer_list_cva_write_value(void *component,
                                                union ui_signal_payload value) {
  struct ui_transfer_list_base *list =
      (struct ui_transfer_list_base *)component;
  struct ui_transfer_list_payload *pl = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  pl = (struct ui_transfer_list_payload *)value.ptr_val;
  if (pl) {
    if (list->left_list && list->left_list != pl->left_list) {
      rc = ui_error_coalesce_destroy(rc,
                                     transfer_list_items_free(list->left_list));
    }
    if (list->right_list && list->right_list != pl->right_list) {
      rc = ui_error_coalesce_destroy(
          rc, transfer_list_items_free(list->right_list));
    }
    list->left_list = pl->left_list;
    list->right_list = pl->right_list;
    C_MULTIPLATFORM_FREE(pl);
  }

  return rc;
}

/**
 * @brief CVA `register_on_change` implementation.
 *
 * @param component Transfer list instance.
 * @param callback Callback function.
 * @param user_data Opaque user data.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t transfer_list_cva_register_on_change(
    void *component,
    ui_error_t (*callback)(union ui_signal_payload new_value, void *user_data),
    void *user_data) {
  struct ui_transfer_list_base *list =
      (struct ui_transfer_list_base *)component;
  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  list->cva_on_change = callback;
  list->cva_on_change_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief CVA `register_on_touched` implementation.
 *
 * @param component Transfer list instance.
 * @param callback Callback function.
 * @param user_data Opaque user data.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t transfer_list_cva_register_on_touched(
    void *component, ui_error_t (*callback)(void *user_data), void *user_data) {
  struct ui_transfer_list_base *list =
      (struct ui_transfer_list_base *)component;
  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  list->cva_on_touched = callback;
  list->cva_on_touched_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief CVA `set_disabled_state` implementation.
 *
 * @param component Transfer list instance.
 * @param is_disabled Non-zero to disable, 0 to enable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t transfer_list_cva_set_disabled_state(void *component,
                                                       int is_disabled) {
  struct ui_transfer_list_base *list =
      (struct ui_transfer_list_base *)component;
  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  list->is_disabled = is_disabled;
  return UI_ERROR_NONE;
}

/**
 * @brief Initializes a base transfer list component.
 *
 * @param list Pointer to the transfer list struct.
 * @param component The UI component to bind to.
 * @param out_cva Optional pointer to receive the CVA interface.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_transfer_list_base_init(struct ui_transfer_list_base *list,
                           struct ui_component *component,
                           struct ui_control_value_accessor *out_cva) {
  if (!list || !component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  list->component = component;
  list->left_list = NULL;
  list->right_list = NULL;
  list->cva_on_change = NULL;
  list->cva_on_change_user_data = NULL;
  list->cva_on_touched = NULL;
  list->cva_on_touched_user_data = NULL;
  list->is_disabled = 0;

  if (out_cva) {
    out_cva->component = list;
    out_cva->write_value = transfer_list_cva_write_value;
    out_cva->register_on_change = transfer_list_cva_register_on_change;
    out_cva->register_on_touched = transfer_list_cva_register_on_touched;
    out_cva->set_disabled_state = transfer_list_cva_set_disabled_state;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Adds an item to one of the lists.
 *
 * @param list Pointer to the transfer list struct.
 * @param to_right If 1, adds to the right list; otherwise to the left.
 * @param id The unique identifier for the item.
 * @param data User data associated with the item.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_transfer_list_base_add_item(struct ui_transfer_list_base *list,
                                          int to_right, int id, void *data) {
  struct ui_transfer_list_item *item = NULL;

  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  item = (struct ui_transfer_list_item *)C_MULTIPLATFORM_MALLOC(sizeof(*item));
  if (!item) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  item->id = id;
  item->data = data;
  item->selected = 0;

  if (to_right) {
    item->next = list->right_list;
    list->right_list = item;
  } else {
    item->next = list->left_list;
    list->left_list = item;
  }

  return trigger_cva_change(list);
}

/**
 * @brief Searches both lists for an item matching `id`.
 *
 * @param left_head Left list head.
 * @param right_head Right list head.
 * @param id Item identifier.
 * @param out_item Output item pointer.
 * @return UI_ERROR_NONE if found, or UI_ERROR_NOT_FOUND.
 */
static ui_error_t find_item(struct ui_transfer_list_item *left_head,
                            struct ui_transfer_list_item *right_head, int id,
                            struct ui_transfer_list_item **out_item) {
  struct ui_transfer_list_item *curr = left_head;
  *out_item = NULL;
  while (curr) {
    if (curr->id == id) {
      *out_item = curr;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }
  curr = right_head;
  while (curr) {
    if (curr->id == id) {
      *out_item = curr;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }
  return UI_ERROR_NOT_FOUND;
}

/**
 * @brief Selects or unselects an item by ID.
 *
 * @param list Pointer to the transfer list struct.
 * @param id The ID of the item.
 * @param selected The selection state to apply (non-zero for selected).
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_transfer_list_base_set_selected(struct ui_transfer_list_base *list, int id,
                                   int selected) {
  struct ui_transfer_list_item *item = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (list->is_disabled) {
    return UI_ERROR_NONE;
  }

  rc = find_item(list->left_list, list->right_list, id, &item);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (item->selected != selected) {
    item->selected = selected;
    rc = trigger_cva_touched(list);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = trigger_cva_change(list);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Moves matching items from `src_head` to `dst_head`.
 *
 * @param src_head Source list head pointer.
 * @param dst_head Destination list head pointer.
 * @param only_selected Non-zero to move only selected items, 0 to move all.
 * @param out_moved Output pointer receiving count of moved items.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t move_items(struct ui_transfer_list_item **src_head,
                             struct ui_transfer_list_item **dst_head,
                             int only_selected, int *out_moved) {
  struct ui_transfer_list_item *curr = *src_head;
  struct ui_transfer_list_item *prev = NULL;
  struct ui_transfer_list_item *next_item = NULL;
  int moved_count = 0;
  *out_moved = 0;

#ifdef UI_TEST_MOCK_ALLOC
  if (g_transfer_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
#endif

  while (curr) {
    next_item = curr->next;
    if (!only_selected || curr->selected) {
      if (prev) {
        prev->next = next_item;
      } else {
        *src_head = next_item;
      }

      curr->next = *dst_head;
      *dst_head = curr;
      curr->selected = 0;
      moved_count++;
    } else {
      prev = curr;
    }
    curr = next_item;
  }
  *out_moved = moved_count;
  return UI_ERROR_NONE;
}

/**
 * @brief Moves selected items between lists.
 *
 * @param list Pointer to the transfer list struct.
 * @param to_right If 1, moves selected left items to right; otherwise right to
 * left.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_transfer_list_base_move_selected(struct ui_transfer_list_base *list,
                                    int to_right) {
  struct ui_transfer_list_item **src_head = NULL;
  struct ui_transfer_list_item **dst_head = NULL;
  int moved = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (list->is_disabled) {
    return UI_ERROR_NONE;
  }

  rc = trigger_cva_touched(list);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  src_head = to_right ? &list->left_list : &list->right_list;
  dst_head = to_right ? &list->right_list : &list->left_list;
  rc = move_items(src_head, dst_head, 1, &moved);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (moved > 0) {
    rc = trigger_cva_change(list);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Moves all items between lists regardless of selection state.
 *
 * @param list Pointer to the transfer list struct.
 * @param to_right If 1, moves all left items to right; otherwise right to left.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_transfer_list_base_move_all(struct ui_transfer_list_base *list,
                                          int to_right) {
  struct ui_transfer_list_item **src_head = NULL;
  struct ui_transfer_list_item **dst_head = NULL;
  int moved = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (list->is_disabled) {
    return UI_ERROR_NONE;
  }

  rc = trigger_cva_touched(list);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  src_head = to_right ? &list->left_list : &list->right_list;
  dst_head = to_right ? &list->right_list : &list->left_list;
  rc = move_items(src_head, dst_head, 0, &moved);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (moved > 0) {
    rc = trigger_cva_change(list);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Cleans up resources allocated by the transfer list.
 *
 * @param list Pointer to the transfer list struct.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_transfer_list_base_cleanup(struct ui_transfer_list_base *list) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!list) {
    return UI_ERROR_NONE;
  }

  rc = ui_error_coalesce_destroy(rc, transfer_list_items_free(list->left_list));
  list->left_list = NULL;

  rc =
      ui_error_coalesce_destroy(rc, transfer_list_items_free(list->right_list));
  list->right_list = NULL;
  return rc;
}
