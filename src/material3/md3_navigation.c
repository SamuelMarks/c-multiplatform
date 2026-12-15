/**
 * @file md3_navigation.c
 * @brief Material 3 Navigation components implementation.
 */

/* clang-format off */
#include "material3/md3_navigation.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure flag for ui_bottom_nav_item_base_get_component. */
int g_md3_nav_mock_item_get_comp_fail = 0;

/** @brief Mock wrapper for ui_bottom_nav_item_base_get_component. */
static ui_error_t
mock_md3_nav_item_get_component(struct ui_bottom_nav_item_base *item,
                                struct ui_component **out_component) {
  if (g_md3_nav_mock_item_get_comp_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_bottom_nav_item_base_get_component)(item, out_component);
}
#undef ui_bottom_nav_item_base_get_component
/** @cond */
#define ui_bottom_nav_item_base_get_component mock_md3_nav_item_get_component
/** @endcond */
#endif

/* =========================================================================
 * MD3 Navigation Bar
 * ========================================================================= */

/** @brief md3_navigation_bar_create function. */
ui_error_t md3_navigation_bar_create(struct ui_engine *engine,
                                     struct md3_navigation_bar **out_bar) {
  struct md3_navigation_bar *bar;
  ui_error_t rc;

  if (!engine || !out_bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  bar = (struct md3_navigation_bar *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_navigation_bar));
  if (!bar) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(bar, 0, sizeof(struct md3_navigation_bar));

  rc = ui_bottom_nav_base_create(&bar->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(bar);
    return rc;
  }

  *out_bar = bar;
  return UI_ERROR_NONE;
}

/** @brief md3_navigation_bar_destroy function. */
ui_error_t md3_navigation_bar_destroy(struct md3_navigation_bar *bar) {
  size_t i = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (bar->items) {
    for (i = 0; i < bar->item_count; ++i) {
      if (bar->items[i]) {
        rc = ui_error_coalesce_destroy(
            rc, ui_bottom_nav_item_base_destroy(bar->items[i]));
      }
    }
    C_MULTIPLATFORM_FREE(bar->items);
  }

  if (bar->base) {
    rc = ui_error_coalesce_destroy(rc, ui_bottom_nav_base_destroy(bar->base));
  }
  C_MULTIPLATFORM_FREE(bar);
  return rc;
}

/** @brief md3_navigation_bar_add_item function. */
ui_error_t md3_navigation_bar_add_item(struct md3_navigation_bar *bar,
                                       const char *label,
                                       const char *icon_name) {
  struct ui_bottom_nav_item_base *item = NULL;
  struct ui_bottom_nav_item_base **new_items = NULL;
  struct ui_component *comp = NULL;
  size_t new_cap = 0;
  size_t i = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!bar || !label) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (bar->item_count >= bar->item_capacity) {
    new_cap = (bar->item_capacity == 0) ? 8 : bar->item_capacity * 2;
    new_items = (struct ui_bottom_nav_item_base **)C_MULTIPLATFORM_MALLOC(
        sizeof(struct ui_bottom_nav_item_base *) * new_cap);
    if (!new_items) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    for (i = 0; i < bar->item_count; ++i) {
      new_items[i] = bar->items[i];
    }
    if (bar->items) {
      C_MULTIPLATFORM_FREE(bar->items);
    }
    bar->items = new_items;
    bar->item_capacity = new_cap;
  }

  rc = ui_bottom_nav_item_base_create(&item);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_bottom_nav_item_base_get_component(item, &comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_component_set_property(comp, "--md-nav-item-label", label);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (icon_name != NULL) {
    rc = ui_component_set_property(comp, "--md-nav-item-icon", icon_name);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  rc = ui_bottom_nav_base_append_item(bar->base, item);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  bar->items[bar->item_count++] = item;
  item = NULL;

cleanup:
  if (item) {
    ui_bottom_nav_item_base_destroy(item);
  }
  return rc;
}

/** @brief md3_navigation_bar_set_selected function. */
ui_error_t md3_navigation_bar_set_selected(struct md3_navigation_bar *bar,
                                           size_t index) {
  if (!bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  bar->selected_index = index;
  return UI_ERROR_NONE;
}

/** @brief md3_navigation_bar_get_selected function. */
ui_error_t md3_navigation_bar_get_selected(const struct md3_navigation_bar *bar,
                                           size_t *out_index) {
  if (!bar || !out_index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_index = bar->selected_index;
  return UI_ERROR_NONE;
}

/* =========================================================================
 * MD3 Navigation Rail
 * ========================================================================= */

/** @brief md3_navigation_rail_create function. */
ui_error_t md3_navigation_rail_create(struct ui_engine *engine,
                                      struct md3_navigation_rail **out_rail) {
  struct md3_navigation_rail *rail;
  ui_error_t rc;

  if (!engine || !out_rail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rail = (struct md3_navigation_rail *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_navigation_rail));
  if (!rail) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(rail, 0, sizeof(struct md3_navigation_rail));

  rc = ui_nav_rail_base_create(&rail->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(rail);
    return rc;
  }

  *out_rail = rail;
  return UI_ERROR_NONE;
}

/** @brief md3_navigation_rail_destroy function. */
ui_error_t md3_navigation_rail_destroy(struct md3_navigation_rail *rail) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!rail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (rail->base) {
    rc = ui_error_coalesce_destroy(rc, ui_nav_rail_base_destroy(rail->base));
  }
  C_MULTIPLATFORM_FREE(rail);
  return rc;
}

/** @brief md3_navigation_rail_set_expanded function. */
ui_error_t md3_navigation_rail_set_expanded(struct md3_navigation_rail *rail,
                                            int expanded) {
  if (!rail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rail->expanded = expanded ? 1 : 0;
  return UI_ERROR_NONE;
}

/* =========================================================================
 * MD3 Navigation Drawer
 * ========================================================================= */

/** @brief md3_navigation_drawer_create function. */
ui_error_t
md3_navigation_drawer_create(struct ui_engine *engine,
                             enum md3_navigation_drawer_variant variant,
                             struct md3_navigation_drawer **out_drawer) {
  struct md3_navigation_drawer *drawer;
  ui_error_t rc;

  if (!engine || !out_drawer ||
      (unsigned)variant > (unsigned)MD3_DRAWER_MODAL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  drawer = (struct md3_navigation_drawer *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_navigation_drawer));
  if (!drawer) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(drawer, 0, sizeof(struct md3_navigation_drawer));
  drawer->variant = variant;

  rc = ui_sidenav_base_create(&drawer->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(drawer);
    return rc;
  }

  *out_drawer = drawer;
  return UI_ERROR_NONE;
}

/** @brief md3_navigation_drawer_destroy function. */
ui_error_t md3_navigation_drawer_destroy(struct md3_navigation_drawer *drawer) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!drawer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (drawer->base) {
    rc = ui_error_coalesce_destroy(rc, ui_sidenav_base_destroy(drawer->base));
  }
  C_MULTIPLATFORM_FREE(drawer);
  return rc;
}

/** @brief md3_navigation_drawer_set_open function. */
ui_error_t md3_navigation_drawer_set_open(struct md3_navigation_drawer *drawer,
                                          int is_open) {
  int normalized = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!drawer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  normalized = is_open ? 1 : 0;
  rc = ui_sidenav_base_set_open(drawer->base, normalized);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  drawer->is_open = normalized;
  return UI_ERROR_NONE;
}

/* =========================================================================
 * MD3 Navigation Suite (Adaptive navigation)
 * ========================================================================= */

/** @brief md3_navigation_suite_create function. */
ui_error_t
md3_navigation_suite_create(struct ui_engine *engine,
                            struct md3_navigation_suite **out_suite) {
  struct md3_navigation_suite *suite = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_suite) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  suite = (struct md3_navigation_suite *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_navigation_suite));
  if (!suite) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(suite, 0, sizeof(struct md3_navigation_suite));
  suite->current_class = MD3_WINDOW_SIZE_COMPACT;

  rc = md3_navigation_bar_create(engine, &suite->bar);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = md3_navigation_rail_create(engine, &suite->rail);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc =
      md3_navigation_drawer_create(engine, MD3_DRAWER_STANDARD, &suite->drawer);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_suite = suite;
  suite = NULL;

cleanup:
  if (suite) {
    md3_navigation_suite_destroy(suite);
  }
  return rc;
}

/** @brief md3_navigation_suite_destroy function. */
ui_error_t md3_navigation_suite_destroy(struct md3_navigation_suite *suite) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!suite) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (suite->drawer) {
    rc = ui_error_coalesce_destroy(
        rc, md3_navigation_drawer_destroy(suite->drawer));
  }
  if (suite->rail) {
    rc =
        ui_error_coalesce_destroy(rc, md3_navigation_rail_destroy(suite->rail));
  }
  if (suite->bar) {
    rc = ui_error_coalesce_destroy(rc, md3_navigation_bar_destroy(suite->bar));
  }

  C_MULTIPLATFORM_FREE(suite);
  return rc;
}

/** @brief md3_navigation_suite_update_size_class function. */
ui_error_t
md3_navigation_suite_update_size_class(struct md3_navigation_suite *suite,
                                       enum md3_window_size_class size_class) {
  if (!suite || (unsigned)size_class > (unsigned)MD3_WINDOW_SIZE_EXPANDED) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  suite->current_class = size_class;
  return UI_ERROR_NONE;
}

/* =========================================================================
 * MD3 Bottom App Bar
 * ========================================================================= */

/** @brief md3_bottom_app_bar_create function. */
ui_error_t md3_bottom_app_bar_create(struct ui_engine *engine, int has_fab,
                                     struct md3_bottom_app_bar **out_bar) {
  struct md3_bottom_app_bar *bar;
  ui_error_t rc;

  if (!engine || !out_bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  bar = (struct md3_bottom_app_bar *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_bottom_app_bar));
  if (!bar) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(bar, 0, sizeof(struct md3_bottom_app_bar));
  bar->has_fab = has_fab ? 1 : 0;

  rc = ui_bottom_app_bar_base_create(&bar->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(bar);
    return rc;
  }

  *out_bar = bar;
  return UI_ERROR_NONE;
}

/** @brief md3_bottom_app_bar_destroy function. */
ui_error_t md3_bottom_app_bar_destroy(struct md3_bottom_app_bar *bar) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (bar->base) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_bottom_app_bar_base_destroy(bar->base));
  }
  C_MULTIPLATFORM_FREE(bar);
  return rc;
}

/* =========================================================================
 * MD3 Tabs
 * ========================================================================= */

/** @brief md3_tabs_create function. */
ui_error_t md3_tabs_create(struct ui_engine *engine,
                           enum md3_tabs_variant variant,
                           struct md3_tabs **out_tabs) {
  struct md3_tabs *tabs;
  ui_error_t rc;

  if (!engine || !out_tabs ||
      (unsigned)variant > (unsigned)MD3_TABS_EXPRESSIVE_PILL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tabs = (struct md3_tabs *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_tabs));
  if (!tabs) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(tabs, 0, sizeof(struct md3_tabs));
  tabs->variant = variant;

  rc = ui_tabs_base_create(&tabs->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(tabs);
    return rc;
  }

  *out_tabs = tabs;
  return UI_ERROR_NONE;
}

/** @brief md3_tabs_destroy function. */
ui_error_t md3_tabs_destroy(struct md3_tabs *tabs) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!tabs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (tabs->base) {
    rc = ui_error_coalesce_destroy(rc, ui_tabs_base_destroy(tabs->base));
  }
  C_MULTIPLATFORM_FREE(tabs);
  return rc;
}

/** @brief md3_tabs_set_selected function. */
ui_error_t md3_tabs_set_selected(struct md3_tabs *tabs, size_t index) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!tabs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_tabs_base_set_active_index(tabs->base, (int)index);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  tabs->selected_tab = index;
  return UI_ERROR_NONE;
}

/** @brief md3_tabs_get_selected function. */
ui_error_t md3_tabs_get_selected(const struct md3_tabs *tabs,
                                 size_t *out_index) {
  if (!tabs || !out_index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_index = tabs->selected_tab;
  return UI_ERROR_NONE;
}
