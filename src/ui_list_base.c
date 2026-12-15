/**
 * @file ui_list_base.c
 * @brief ui_list_base.c implementation.
 */
/*
 * @file ui_list_base.c
 * @brief Implementation of the generic list base component.
 */
/* clang-format off */
#include "ui_list_base.h"
#include "ui_aria.h"
#include "ui_component.h"
#include <stdlib.h>
#include <string.h>
#include "ui_internal_mem.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for list base tests. */
int g_list_base_mock_fail = 0;

/**
 * @brief mock_list_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t mock_list_component_destroy(struct ui_component *comp) {
  if (g_list_base_mock_fail == 1) {
    (ui_component_destroy)(comp);
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_destroy)(comp);
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_list_component_destroy
/** @endcond */
#endif

/**
 * @struct ui_list_base
 * @struct ui_list_base
 * @brief Internal state for a generic list container widget.
 */
struct ui_list_base {
  struct ui_component *component;       /**< component */
  enum ui_list_orientation orientation; /**< orientation */
  struct ui_computed *data_signal;      /**< data_signal */
};

/**
 * @struct ui_list_item_base
 * @brief ui_list_item_base
 */
struct ui_list_item_base {
  struct ui_component *component; /**< component */
};

/**
 * @brief Creates a new list base widget.
 * @param[out] out_list Pointer to store the created list.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_base_create(struct ui_list_base **out_list) {
  struct ui_list_base *list = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  list = (struct ui_list_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_list_base));
  if (!list) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(list, 0, sizeof(*list));

  rc = ui_component_create(&list->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  list->orientation = UI_LIST_ORIENTATION_VERTICAL;

  /* In a full engine, we would set the role="list" on the shadow root */

  *out_list = list;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(list);
  return rc;
}

/**
 * @brief Destroys a list base widget.
 * @param[in,out] list The list widget to destroy.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_base_destroy(struct ui_list_base *list) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!list) {
    return UI_ERROR_NONE;
  }
  if (list->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(list->component));
  }
  C_MULTIPLATFORM_FREE(list);
  return rc;
}

/**
 * @brief Gets the underlying DOM component of the list widget.
 * @param[in] list The list widget.
 * @param[out] out_component Pointer to store the DOM component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_base_get_component(struct ui_list_base *list,
                                      struct ui_component **out_component) {
  if (!list || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = list->component;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the orientation of the list widget.
 * @param[in,out] list The list widget.
 * @param[in] orientation The orientation.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_base_set_orientation(struct ui_list_base *list,
                                        enum ui_list_orientation orientation) {
  if (!list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  list->orientation = orientation;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the orientation of the list widget.
 * @param[in] list The list widget.
 * @param[out] out_orientation Pointer to store the orientation.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_list_base_get_orientation(struct ui_list_base *list,
                             enum ui_list_orientation *out_orientation) {
  if (!list || !out_orientation) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_orientation = list->orientation;
  return UI_ERROR_NONE;
}

/**
 * @brief Appends an item to the end of the list.
 * @param[in,out] list The list widget.
 * @param[in,out] item The list item to append.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_base_append_item(struct ui_list_base *list,
                                    struct ui_list_item_base *item) {
  if (!list || !item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* In a real implementation we would append the item->component->host_node
   * to the list->component->shadow_root or a specific slot. */

  return UI_ERROR_NONE;
}

/**
 * @brief Creates a new list item widget.
 * @param[out] out_item Pointer to store the created item.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_item_base_create(struct ui_list_item_base **out_item) {
  struct ui_list_item_base *item = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  item = (struct ui_list_item_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_list_item_base));
  if (!item) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(item, 0, sizeof(*item));

  rc = ui_component_create(&item->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* Role="listitem" setup would occur here */

  *out_item = item;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(item);
  return rc;
}

/**
 * @brief Destroys a list item widget.
 * @param[in,out] item The list item to destroy.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_item_base_destroy(struct ui_list_item_base *item) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!item) {
    return UI_ERROR_NONE;
  }
  if (item->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(item->component));
  }
  C_MULTIPLATFORM_FREE(item);
  return rc;
}

/**
 * @brief Gets the component of the list item widget.
 * @param[in] item The list item widget.
 * @param[out] out_component Pointer to store the component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_list_item_base_get_component(struct ui_list_item_base *item,
                                struct ui_component **out_component) {
  if (!item || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = item->component;
  return UI_ERROR_NONE;
}

/**
 * @brief Binds arbitrary data to the list widget.
 * @param[in,out] widget The list widget.
 * @param[in,out] signal The data signal to bind.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_list_base_bind_data(struct ui_list_base *widget,
                                  struct ui_computed *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
