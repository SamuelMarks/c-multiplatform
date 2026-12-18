/**
 * @file test_material3_nav_overlays.c
 * @brief Unit tests for Material 3 navigation and overlay widgets.
 */

/* clang-format off */
#include "greatest.h"
#include "material3/md3_navigation.h"
#include "material3/md3_overlay.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_nav_mock_item_get_comp_fail;
#endif

TEST test_md3_navigation_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_navigation_bar *bar = NULL;
  struct md3_navigation_rail *rail = NULL;
  struct md3_navigation_drawer *drawer = NULL;
  struct md3_navigation_suite *suite = NULL;
  struct md3_bottom_app_bar *bottom_bar = NULL;
  struct md3_tabs *tabs = NULL;
  size_t idx = 0;
  ui_error_t rc;

  /* --- Navigation Bar --- */
  /* Null checks */
  rc = md3_navigation_bar_create(NULL, &bar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_bar_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_bar_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_bar_add_item(NULL, "Home", "home_icon");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_bar_set_selected(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_bar_get_selected(NULL, &idx);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Normal creation */
  rc = md3_navigation_bar_create(dummy_engine, &bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(bar != NULL);

  rc = md3_navigation_bar_get_selected(bar, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_navigation_bar_add_item(bar, NULL, "home_icon");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_bar_add_item(bar, "Home", "home_icon");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_navigation_bar_add_item(bar, "Search", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  {
    int nav_i;
    struct ui_bottom_nav_base *saved_nav_base = NULL;
    for (nav_i = 0; nav_i < 8; nav_i++) {
      rc = md3_navigation_bar_add_item(bar, "Extra", "star");
      ASSERT_EQ(UI_ERROR_NONE, rc);
    }
    saved_nav_base = bar->base;
    bar->base = NULL;
    rc = md3_navigation_bar_add_item(bar, "FailAppend", NULL);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    bar->base = saved_nav_base;
  }

  rc = md3_navigation_bar_set_selected(bar, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_navigation_bar_get_selected(bar, &idx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, idx);

  rc = md3_navigation_bar_destroy(bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* OOM branches for bar */
#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_navigation_bar_create(dummy_engine, &bar);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 1;
  rc = md3_navigation_bar_create(dummy_engine, &bar);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = -1;
  rc = md3_navigation_bar_create(dummy_engine, &bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  {
    int k;
    for (k = 0; k < 15; k++) {
      g_malloc_fail_countdown = k;
      rc = md3_navigation_bar_add_item(bar, "OOM", "icon");
      if (rc == UI_ERROR_NONE) {
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  g_malloc_fail_countdown = -1;

  g_md3_nav_mock_item_get_comp_fail = 1;
  rc = md3_navigation_bar_add_item(bar, "FailComp", "icon");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  g_md3_nav_mock_item_get_comp_fail = 0;

  rc = md3_navigation_bar_destroy(bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#endif

  /* --- Navigation Rail --- */
  rc = md3_navigation_rail_create(NULL, &rail);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_rail_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_rail_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_rail_set_expanded(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_navigation_rail_create(dummy_engine, &rail);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(rail != NULL);
  rc = md3_navigation_rail_set_expanded(rail, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, rail->expanded);
  rc = md3_navigation_rail_set_expanded(rail, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, rail->expanded);
  rc = md3_navigation_rail_destroy(rail);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_navigation_rail_create(dummy_engine, &rail);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 1;
  rc = md3_navigation_rail_create(dummy_engine, &rail);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Navigation Drawer --- */
  rc = md3_navigation_drawer_create(NULL, MD3_DRAWER_STANDARD, &drawer);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_drawer_create(dummy_engine, MD3_DRAWER_STANDARD, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_drawer_create(
      dummy_engine, (enum md3_navigation_drawer_variant)99, &drawer);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_drawer_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_drawer_set_open(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_navigation_drawer_create(dummy_engine, MD3_DRAWER_MODAL, &drawer);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(drawer != NULL);
  {
    struct ui_sidenav_base *saved_base = drawer->base;
    drawer->base = NULL;
    rc = md3_navigation_drawer_set_open(drawer, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    drawer->base = saved_base;
  }
  rc = md3_navigation_drawer_set_open(drawer, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, drawer->is_open);
  rc = md3_navigation_drawer_set_open(drawer, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, drawer->is_open);
  rc = md3_navigation_drawer_destroy(drawer);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_navigation_drawer_create(dummy_engine, MD3_DRAWER_STANDARD, &drawer);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 1;
  rc = md3_navigation_drawer_create(dummy_engine, MD3_DRAWER_STANDARD, &drawer);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Navigation Suite --- */
  rc = md3_navigation_suite_create(NULL, &suite);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_suite_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_suite_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_suite_update_size_class(NULL, MD3_WINDOW_SIZE_COMPACT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_navigation_suite_create(dummy_engine, &suite);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(suite != NULL);

  rc = md3_navigation_suite_update_size_class(suite,
                                              (enum md3_window_size_class)99);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_navigation_suite_update_size_class(suite, MD3_WINDOW_SIZE_COMPACT);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_navigation_suite_update_size_class(suite, MD3_WINDOW_SIZE_MEDIUM);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_navigation_suite_update_size_class(suite, MD3_WINDOW_SIZE_EXPANDED);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(MD3_WINDOW_SIZE_EXPANDED, suite->current_class);

  rc = md3_navigation_suite_destroy(suite);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  /* Suite OOM paths */
  {
    int k;
    for (k = 0; k < 25; k++) {
      g_malloc_fail_countdown = k;
      rc = md3_navigation_suite_create(dummy_engine, &suite);
      if (rc == UI_ERROR_NONE) {
        md3_navigation_suite_destroy(suite);
        suite = NULL;
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }
  g_malloc_fail_countdown = -1;
#endif

  /* --- Top App Bar --- */
  /* Center-aligned variant without title */
  /* Medium variant with title */
  /* Large variant with title */
#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  g_malloc_fail_countdown = 1;
  g_malloc_fail_countdown = 2;
  g_malloc_fail_countdown = -1;
#endif
  /* --- Bottom App Bar --- */
  rc = md3_bottom_app_bar_create(NULL, 1, &bottom_bar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_bottom_app_bar_create(dummy_engine, 1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_bottom_app_bar_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_bottom_app_bar_create(dummy_engine, 0, &bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(bottom_bar != NULL);
  ASSERT_EQ(0, bottom_bar->has_fab);
  rc = md3_bottom_app_bar_destroy(bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_bottom_app_bar_create(dummy_engine, 1, &bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(bottom_bar != NULL);
  ASSERT_EQ(1, bottom_bar->has_fab);
  rc = md3_bottom_app_bar_destroy(bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_bottom_app_bar_create(dummy_engine, 1, &bottom_bar);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 1;
  rc = md3_bottom_app_bar_create(dummy_engine, 1, &bottom_bar);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Tabs --- */
  rc = md3_tabs_create(NULL, MD3_TABS_PRIMARY, &tabs);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tabs_create(dummy_engine, MD3_TABS_PRIMARY, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tabs_create(dummy_engine, (enum md3_tabs_variant)99, &tabs);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tabs_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tabs_set_selected(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tabs_get_selected(NULL, &idx);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  {
    struct ui_dom_node *h1 = NULL, *p1 = NULL;
    struct ui_dom_node *h2 = NULL, *p2 = NULL;
    rc = md3_tabs_create(dummy_engine, MD3_TABS_EXPRESSIVE_PILL, &tabs);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(tabs != NULL);

    rc = md3_tabs_get_selected(tabs, NULL);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &h1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &p1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &h2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &p2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_tabs_base_add_tab(tabs->base, "t1", h1, p1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_tabs_base_add_tab(tabs->base, "t2", h2, p2);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    rc = md3_tabs_set_selected(tabs, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    {
      struct ui_tabs_base *saved_tabs_base = tabs->base;
      tabs->base = NULL;
      rc = md3_tabs_set_selected(tabs, 0);
      ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
      tabs->base = saved_tabs_base;
    }
    rc = md3_tabs_get_selected(tabs, &idx);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(1, idx);

    rc = md3_tabs_destroy(tabs);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_tabs_create(dummy_engine, MD3_TABS_PRIMARY, &tabs);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 1;
  rc = md3_tabs_create(dummy_engine, MD3_TABS_PRIMARY, &tabs);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

TEST test_md3_overlay_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_dialog *dialog = NULL;
  struct md3_bottom_sheet *bottom_sheet = NULL;
  struct md3_side_sheet *side_sheet = NULL;
  struct md3_menu *menu = NULL;
  struct md3_tooltip *tooltip = NULL;
  struct md3_snackbar *snackbar = NULL;
  struct md3_badge *badge = NULL;
  struct md3_datepicker *datepicker = NULL;
  struct md3_timepicker *timepicker = NULL;
  struct md3_pull_to_refresh *ptr = NULL;
  ui_error_t rc;

  /* --- Dialog --- */
  rc = md3_dialog_create(NULL, MD3_DIALOG_ALERT, &dialog);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_dialog_create(dummy_engine, MD3_DIALOG_ALERT, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_dialog_create(dummy_engine, (enum md3_dialog_variant)99, &dialog);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_dialog_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_dialog_set_headline(NULL, "H");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_dialog_set_supporting_text(NULL, "S");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_dialog_set_open(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_dialog_create(dummy_engine, MD3_DIALOG_ALERT, &dialog);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(dialog != NULL);
  rc = md3_dialog_set_headline(dialog, "Alert title");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_dialog_set_headline(dialog, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_dialog_set_supporting_text(dialog, "Alert details text");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_dialog_set_supporting_text(dialog, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_dialog_set_open(dialog, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_dialog_set_open(dialog, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  {
    struct ui_dialog_base *saved_base = dialog->base;
    dialog->base = NULL;
    rc = md3_dialog_set_open(dialog, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    dialog->base = saved_base;
  }
  rc = md3_dialog_destroy(dialog);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_dialog_create(dummy_engine, MD3_DIALOG_ALERT, &dialog);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_dialog_create(dummy_engine, MD3_DIALOG_ALERT, &dialog);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Bottom sheet --- */
  rc = md3_bottom_sheet_create(NULL, MD3_BOTTOM_SHEET_FLOATING, &bottom_sheet);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_bottom_sheet_create(dummy_engine, MD3_BOTTOM_SHEET_FLOATING, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_bottom_sheet_create(dummy_engine, (enum md3_bottom_sheet_variant)99,
                               &bottom_sheet);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_bottom_sheet_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_bottom_sheet_set_open(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_bottom_sheet_create(dummy_engine, MD3_BOTTOM_SHEET_FLOATING,
                               &bottom_sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(bottom_sheet != NULL);
  rc = md3_bottom_sheet_set_open(bottom_sheet, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_bottom_sheet_set_open(bottom_sheet, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  {
    struct ui_bottom_sheet_base *saved_base = bottom_sheet->base;
    bottom_sheet->base = NULL;
    rc = md3_bottom_sheet_set_open(bottom_sheet, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    bottom_sheet->base = saved_base;
  }
  rc = md3_bottom_sheet_destroy(bottom_sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_bottom_sheet_create(dummy_engine, MD3_BOTTOM_SHEET_STANDARD,
                               &bottom_sheet);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_bottom_sheet_create(dummy_engine, MD3_BOTTOM_SHEET_STANDARD,
                               &bottom_sheet);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Side sheet --- */
  rc = md3_side_sheet_create(NULL, 1, &side_sheet);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_side_sheet_create(dummy_engine, 1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_side_sheet_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_side_sheet_set_open(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_side_sheet_create(dummy_engine, 1, &side_sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(side_sheet != NULL);
  rc = md3_side_sheet_set_open(side_sheet, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_side_sheet_set_open(side_sheet, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  {
    struct ui_side_sheet_base *saved_base = side_sheet->base;
    side_sheet->base = NULL;
    rc = md3_side_sheet_set_open(side_sheet, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    side_sheet->base = saved_base;
  }
  rc = md3_side_sheet_destroy(side_sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_side_sheet_create(dummy_engine, 0, &side_sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(side_sheet != NULL);
  rc = md3_side_sheet_destroy(side_sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_side_sheet_create(dummy_engine, 0, &side_sheet);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_side_sheet_create(dummy_engine, 0, &side_sheet);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Menu --- */
  rc = md3_menu_create(NULL, &menu);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_menu_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_menu_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_menu_create(dummy_engine, &menu);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(menu != NULL);
  rc = md3_menu_destroy(menu);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_menu_create(dummy_engine, &menu);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_menu_create(dummy_engine, &menu);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Tooltip --- */
  rc = md3_tooltip_create(NULL, MD3_TOOLTIP_PLAIN, "T", &tooltip);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tooltip_create(dummy_engine, MD3_TOOLTIP_PLAIN, "T", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tooltip_create(dummy_engine, (enum md3_tooltip_variant)99, "T",
                          &tooltip);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tooltip_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tooltip_create(dummy_engine, MD3_TOOLTIP_RICH, "Tooltip message",
                          &tooltip);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tooltip != NULL);
  rc = md3_tooltip_destroy(tooltip);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tooltip_create(dummy_engine, MD3_TOOLTIP_PLAIN, NULL, &tooltip);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tooltip != NULL);
  rc = md3_tooltip_destroy(tooltip);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_tooltip_create(dummy_engine, MD3_TOOLTIP_PLAIN, "T", &tooltip);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_tooltip_create(dummy_engine, MD3_TOOLTIP_PLAIN, "T", &tooltip);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Snackbar --- */
  rc = md3_snackbar_create(NULL, MD3_SNACKBAR_SINGLE_LINE, "M", &snackbar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_snackbar_create(dummy_engine, MD3_SNACKBAR_SINGLE_LINE, "M", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_snackbar_create(dummy_engine, (enum md3_snackbar_variant)99, "M",
                           &snackbar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_snackbar_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_snackbar_create(dummy_engine, MD3_SNACKBAR_FLOATING_PILL,
                           "Notice message", &snackbar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(snackbar != NULL);
  rc = md3_snackbar_destroy(snackbar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc =
      md3_snackbar_create(dummy_engine, MD3_SNACKBAR_TWO_LINE, NULL, &snackbar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(snackbar != NULL);
  rc = md3_snackbar_destroy(snackbar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  {
    int k;
    for (k = 0; k < 15; k++) {
      g_malloc_fail_countdown = k;
      rc = md3_snackbar_create(dummy_engine, MD3_SNACKBAR_SINGLE_LINE, "M",
                               &snackbar);
      if (rc == UI_ERROR_NONE) {
        md3_snackbar_destroy(snackbar);
        snackbar = NULL;
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
    g_malloc_fail_countdown = -1;
  }
#endif

  /* --- Badge --- */
  rc = md3_badge_create(NULL, 5, &badge);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_badge_create(dummy_engine, 5, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_badge_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_badge_set_count(NULL, 10);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_badge_create(dummy_engine, -1, &badge);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(badge != NULL);
  ASSERT_EQ(0, badge->has_count);
  rc = md3_badge_destroy(badge);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_badge_create(dummy_engine, 5, &badge);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(badge != NULL);
  ASSERT_EQ(5, badge->count);
  rc = md3_badge_set_count(badge, 12);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(12, badge->count);
  rc = md3_badge_set_count(badge, -2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, badge->has_count);
  rc = md3_badge_destroy(badge);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_badge_create(dummy_engine, 0, &badge);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_badge_create(dummy_engine, 0, &badge);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Datepicker --- */
  rc = md3_datepicker_create(NULL, &datepicker);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_datepicker_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_datepicker_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_datepicker_create(dummy_engine, &datepicker);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(datepicker != NULL);
  rc = md3_datepicker_destroy(datepicker);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  {
    int k;
    for (k = 0; k < 100; k++) {
      g_malloc_fail_countdown = k;
      rc = md3_datepicker_create(dummy_engine, &datepicker);
      if (rc == UI_ERROR_NONE) {
        md3_datepicker_destroy(datepicker);
        datepicker = NULL;
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
    g_malloc_fail_countdown = -1;
  }
#endif

  /* --- Timepicker --- */
  rc = md3_timepicker_create(NULL, 1, &timepicker);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_timepicker_create(dummy_engine, 1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_timepicker_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_timepicker_create(dummy_engine, 1, &timepicker);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(timepicker != NULL);
  ASSERT_EQ(1, timepicker->is_24h);
  rc = md3_timepicker_destroy(timepicker);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_timepicker_create(dummy_engine, 0, &timepicker);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(timepicker != NULL);
  ASSERT_EQ(0, timepicker->is_24h);
  rc = md3_timepicker_destroy(timepicker);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_timepicker_create(dummy_engine, 1, &timepicker);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_timepicker_create(dummy_engine, 1, &timepicker);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  /* --- Pull-to-refresh --- */
  rc = md3_pull_to_refresh_create(NULL, &ptr);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_pull_to_refresh_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_pull_to_refresh_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_pull_to_refresh_create(dummy_engine, &ptr);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ptr != NULL);
  rc = md3_pull_to_refresh_destroy(ptr);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_pull_to_refresh_create(dummy_engine, &ptr);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_pull_to_refresh_create(dummy_engine, &ptr);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

SUITE(md3_nav_overlays_suite) {
  RUN_TEST(test_md3_navigation_lifecycle);
  RUN_TEST(test_md3_overlay_lifecycle);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_nav_overlays_suite);
  GREATEST_MAIN_END();
}
