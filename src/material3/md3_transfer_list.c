/**
 * @file md3_transfer_list.c
 * @brief Implementation of Material 3 Dual-List Transfer component.
 */

/* clang-format off */
#include "material3/md3_transfer_list.h"
#include "material3/md3_data_hierarchy_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_transfer_list_base_init.
 * @param b Transfer list base.
 * @param c Component.
 * @param a Accessor.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_transfer_list_base_init(struct ui_transfer_list_base *b,
                             struct ui_component *c,
                             struct ui_control_value_accessor *a) {
  if (g_md3_data_hierarchy_mock_fail == 21) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_transfer_list_base_init(b, c, a);
}

/** @cond */
#undef ui_transfer_list_base_init
#define ui_transfer_list_base_init mock_transfer_list_base_init
/** @endcond */
#endif

ui_error_t
md3_transfer_list_create(struct ui_engine *engine,
                         struct md3_transfer_list **out_transfer_list) {
  struct md3_transfer_list *tl;
  ui_error_t rc;

  if (engine == NULL || out_transfer_list == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tl = (struct md3_transfer_list *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_transfer_list));
  if (tl == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(tl, 0, sizeof(struct md3_transfer_list));

  rc = ui_transfer_list_base_init(&tl->base, &tl->comp, NULL);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(tl);
    return rc;
  }

  tl->left_head = NULL;
  tl->right_head = NULL;
  tl->left_filter[0] = '\0';
  tl->right_filter[0] = '\0';
  tl->is_expressive = 0;

  *out_transfer_list = tl;
  return UI_ERROR_NONE;
}

/**
 * @brief Helper wrapper to clean up transfer list base for destroy coalescing.
 * @param base Transfer list base pointer.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
transfer_list_base_cleanup_destroy(struct ui_transfer_list_base *base) {
  return ui_transfer_list_base_cleanup(base);
}

ui_error_t md3_transfer_list_destroy(struct md3_transfer_list *tl) {
  struct md3_transfer_item *curr = NULL;
  struct md3_transfer_item *next = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(rc,
                                 transfer_list_base_cleanup_destroy(&tl->base));

  curr = tl->left_head;
  while (curr != NULL) {
    next = curr->next;
    C_MULTIPLATFORM_FREE(curr);
    curr = next;
  }

  curr = tl->right_head;
  while (curr != NULL) {
    next = curr->next;
    C_MULTIPLATFORM_FREE(curr);
    curr = next;
  }

  C_MULTIPLATFORM_FREE(tl);
  return rc;
}

ui_error_t md3_transfer_list_add_item(struct md3_transfer_list *tl,
                                      int to_right, int id, const char *label,
                                      void *data) {
  struct md3_transfer_item *item;
  struct md3_transfer_item **head;

  if (tl == NULL || label == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  item = (struct md3_transfer_item *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_transfer_item));
  if (item == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(item, 0, sizeof(struct md3_transfer_item));

  item->id = id;
  item->data = data;
  item->selected = 0;

#if defined(_MSC_VER)
  strncpy_s(item->label, sizeof(item->label), label, sizeof(item->label) - 1);
#else
  strncpy(item->label, label, sizeof(item->label) - 1);
  item->label[sizeof(item->label) - 1] = '\0';
#endif

  head = to_right ? &tl->right_head : &tl->left_head;
  item->next = *head;
  *head = item;

  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_set_item_selected(struct md3_transfer_list *tl,
                                               int is_right, int id,
                                               int selected) {
  struct md3_transfer_item *curr;

  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = is_right ? tl->right_head : tl->left_head;
  while (curr != NULL) {
    if (curr->id == id) {
      curr->selected = selected ? 1 : 0;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }

  return UI_ERROR_NOT_FOUND;
}

ui_error_t md3_transfer_list_move_selected_right(struct md3_transfer_list *tl) {
  struct md3_transfer_item *curr;
  struct md3_transfer_item *prev = NULL;
  struct md3_transfer_item *next;

  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = tl->left_head;
  while (curr != NULL) {
    next = curr->next;
    if (curr->selected) {
      if (prev == NULL) {
        tl->left_head = next;
      } else {
        prev->next = next;
      }
      curr->selected = 0;
      curr->next = tl->right_head;
      tl->right_head = curr;
    } else {
      prev = curr;
    }
    curr = next;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_move_all_right(struct md3_transfer_list *tl) {
  struct md3_transfer_item *curr;
  struct md3_transfer_item *next;

  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = tl->left_head;
  while (curr != NULL) {
    next = curr->next;
    curr->selected = 0;
    curr->next = tl->right_head;
    tl->right_head = curr;
    curr = next;
  }
  tl->left_head = NULL;
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_move_selected_left(struct md3_transfer_list *tl) {
  struct md3_transfer_item *curr;
  struct md3_transfer_item *prev = NULL;
  struct md3_transfer_item *next;

  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = tl->right_head;
  while (curr != NULL) {
    next = curr->next;
    if (curr->selected) {
      if (prev == NULL) {
        tl->right_head = next;
      } else {
        prev->next = next;
      }
      curr->selected = 0;
      curr->next = tl->left_head;
      tl->left_head = curr;
    } else {
      prev = curr;
    }
    curr = next;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_move_all_left(struct md3_transfer_list *tl) {
  struct md3_transfer_item *curr;
  struct md3_transfer_item *next;

  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = tl->right_head;
  while (curr != NULL) {
    next = curr->next;
    curr->selected = 0;
    curr->next = tl->left_head;
    tl->left_head = curr;
    curr = next;
  }
  tl->right_head = NULL;
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_set_left_filter(struct md3_transfer_list *tl,
                                             const char *query) {
  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (query == NULL) {
    tl->left_filter[0] = '\0';
  } else {
#if defined(_MSC_VER)
    strncpy_s(tl->left_filter, sizeof(tl->left_filter), query,
              sizeof(tl->left_filter) - 1);
#else
    strncpy(tl->left_filter, query, sizeof(tl->left_filter) - 1);
    tl->left_filter[sizeof(tl->left_filter) - 1] = '\0';
#endif
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_set_right_filter(struct md3_transfer_list *tl,
                                              const char *query) {
  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (query == NULL) {
    tl->right_filter[0] = '\0';
  } else {
#if defined(_MSC_VER)
    strncpy_s(tl->right_filter, sizeof(tl->right_filter), query,
              sizeof(tl->right_filter) - 1);
#else
    strncpy(tl->right_filter, query, sizeof(tl->right_filter) - 1);
    tl->right_filter[sizeof(tl->right_filter) - 1] = '\0';
#endif
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_get_left_counts(const struct md3_transfer_list *tl,
                                             size_t *out_selected,
                                             size_t *out_total) {
  const struct md3_transfer_item *curr;
  size_t selected = 0;
  size_t total = 0;

  if (tl == NULL || out_selected == NULL || out_total == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = tl->left_head;
  while (curr != NULL) {
    total++;
    if (curr->selected) {
      selected++;
    }
    curr = curr->next;
  }

  *out_selected = selected;
  *out_total = total;
  return UI_ERROR_NONE;
}

ui_error_t
md3_transfer_list_get_right_counts(const struct md3_transfer_list *tl,
                                   size_t *out_selected, size_t *out_total) {
  const struct md3_transfer_item *curr;
  size_t selected = 0;
  size_t total = 0;

  if (tl == NULL || out_selected == NULL || out_total == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = tl->right_head;
  while (curr != NULL) {
    total++;
    if (curr->selected) {
      selected++;
    }
    curr = curr->next;
  }

  *out_selected = selected;
  *out_total = total;
  return UI_ERROR_NONE;
}

ui_error_t md3_transfer_list_set_expressive(struct md3_transfer_list *tl,
                                            int enabled) {
  if (tl == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tl->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
