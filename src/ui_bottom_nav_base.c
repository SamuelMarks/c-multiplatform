/**
 * @file ui_bottom_nav_base.c
 * @brief Implementation of the bottom navigation base component.
 */

/* clang-format off */
#include "ui_bottom_nav_base.h"
#include "ui_aria.h"
#include "ui_component.h"
#include <stdlib.h>
#include <string.h>
#include "ui_internal_mem.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_bottom_nav_mock_fail = 0;

/**
 * @brief mock_bottom_nav_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t mock_bottom_nav_component_destroy(struct ui_component *comp) {
  if (g_bottom_nav_mock_fail == 1) {
    (ui_component_destroy)(comp);
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_destroy)(comp);
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_bottom_nav_component_destroy
/** @endcond */
#endif

/**
 * @struct ui_bottom_nav_base
 * @struct ui_bottom_nav_base
 * @brief Internal representation of a bottom navigation bar base.
 */
struct ui_bottom_nav_base {
  struct ui_component *component; /**< Core UI component */
  struct ui_signal
      *active_index_signal; /**< Optional signal to bind active index */
};

/**
 * @struct ui_bottom_nav_item_base
 * @struct ui_bottom_nav_item_base
 * @brief Internal representation of a bottom navigation item.
 */
struct ui_bottom_nav_item_base {
  struct ui_component *component; /**< Core UI component for the item */
  int active;                     /**< Active state flag */
};

/** @brief ui_bottom_nav_base_create function. */
ui_error_t ui_bottom_nav_base_create(struct ui_bottom_nav_base **out_nav) {
  struct ui_bottom_nav_base *nav = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_nav) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  nav = (struct ui_bottom_nav_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_bottom_nav_base));
  if (!nav) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(nav, 0, sizeof(*nav));

  rc = ui_component_create(&nav->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_nav = nav;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(nav);
  return rc;
}

/** @brief ui_bottom_nav_base_destroy function. */
ui_error_t ui_bottom_nav_base_destroy(struct ui_bottom_nav_base *nav) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!nav) {
    return UI_ERROR_NONE;
  }
  if (nav->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(nav->component));
  }
  C_MULTIPLATFORM_FREE(nav);
  return rc;
}

/** @brief ui_bottom_nav_base_get_component function. */
ui_error_t
ui_bottom_nav_base_get_component(struct ui_bottom_nav_base *nav,
                                 struct ui_component **out_component) {
  if (!nav || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = nav->component;
  return UI_ERROR_NONE;
}

/** @brief ui_bottom_nav_base_append_item function. */
ui_error_t
ui_bottom_nav_base_append_item(struct ui_bottom_nav_base *nav,
                               struct ui_bottom_nav_item_base *item) {
  if (!nav || !item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  /* DOM node appending logic */
  return UI_ERROR_NONE;
}

/** @brief ui_bottom_nav_item_base_create function. */
ui_error_t
ui_bottom_nav_item_base_create(struct ui_bottom_nav_item_base **out_item) {
  struct ui_bottom_nav_item_base *item = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  item = (struct ui_bottom_nav_item_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_bottom_nav_item_base));
  if (!item) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(item, 0, sizeof(*item));

  rc = ui_component_create(&item->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_item = item;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(item);
  return rc;
}

/** @brief ui_bottom_nav_item_base_destroy function. */
ui_error_t
ui_bottom_nav_item_base_destroy(struct ui_bottom_nav_item_base *item) {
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

/** @brief ui_bottom_nav_item_base_get_component function. */
ui_error_t
ui_bottom_nav_item_base_get_component(struct ui_bottom_nav_item_base *item,
                                      struct ui_component **out_component) {
  if (!item || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = item->component;
  return UI_ERROR_NONE;
}

/** @brief ui_bottom_nav_item_base_set_active function. */
ui_error_t
ui_bottom_nav_item_base_set_active(struct ui_bottom_nav_item_base *item,
                                   int active) {
  if (!item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  item->active = active;
  return UI_ERROR_NONE;
}

/** @brief ui_bottom_nav_item_base_get_active function. */
ui_error_t
ui_bottom_nav_item_base_get_active(struct ui_bottom_nav_item_base *item,
                                   int *out_active) {
  if (!item || !out_active) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_active = item->active;
  return UI_ERROR_NONE;
}

/** @brief ui_bottom_nav_base_bind_active_index function. */
ui_error_t
ui_bottom_nav_base_bind_active_index(struct ui_bottom_nav_base *widget,
                                     struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->active_index_signal = signal;
  return UI_ERROR_NONE;
}
