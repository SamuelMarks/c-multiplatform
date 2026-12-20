/**
 * @file test_material3_oom_controls.c
 * @brief OOM and mock fault-injection unit tests for core Material 3 buttons,
 * lists, FABs, search bars, sliders, segmented buttons, chips, navigation bars,
 * and dialogs.
 */

/* clang-format off */
#include "ui_test_greatest_oom.h"
#include "../src/ui_internal_mem.h"
#include "ui_focus_manager.h"
#include "ui_focus_trap.h"
#include "ui_dom_node.h"
#include "material3/md3_a11y.h"
#include "material3/md3_action_widgets.h"
#include "material3/md3_fab_menu.h"
#include "material3/md3_button.h"
#include "material3/md3_card.h"
#include "material3/md3_carousel.h"
#include "material3/md3_checkbox.h"
#include "material3/md3_chip.h"
#include "material3/md3_divider.h"
#include "material3/md3_fab.h"
#include "material3/md3_icon_button.h"
#include "material3/md3_list.h"
#include "material3/md3_navigation.h"
#include "material3/md3_overlay.h"
#include "material3/md3_overlay_menus.h"
#include "material3/md3_date_time_pickers.h"
#include "material3/md3_progress.h"
#include "material3/md3_radio_button.h"
#include "material3/md3_search.h"
#include "material3/md3_segmented_button.h"
#include "material3/md3_selection_controls.h"
#include "material3/md3_shell_layout.h"
#include "material3/md3_slider.h"
#include "material3/md3_split_button.h"
#include "material3/md3_switch.h"
#include "material3/md3_text_field.h"
#include "material3/md3_typography.h"
#include "ui_error.h"
#include "ui_font_manager.h"
#include <string.h>
/* clang-format on */

extern int g_md3_search_mock_fail;

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
extern int g_malloc_called;
extern int g_md3_fab_mock_fail;
extern int g_md3_segmented_button_mock_fail;

/**
 * @brief Dummy click callback used for FAB speed dial mock failure testing.
 * @param btn Button base instance.
 * @param user_data User data pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t dummy_oom_fab_click(struct ui_button_base *btn,
                                      void *user_data) {
  if (!btn && !user_data) {
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}
#endif

TEST test_md3_oom_button(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_button *btn = NULL;
  ui_error_t rc;

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_button_create(dummy_engine, MD3_BUTTON_FILLED, &btn);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_button_create(dummy_engine, MD3_BUTTON_FILLED, &btn);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#else
  rc = md3_button_create(NULL, MD3_BUTTON_FILLED, &btn);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_list(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_list *list = NULL;
  struct md3_list_item *item = NULL;
  ui_error_t rc;

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_list_create(dummy_engine, &list);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_list_create(dummy_engine, &list);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_list_item_create(dummy_engine, MD3_LIST_ITEM_ONE_LINE, &item);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_list_item_create(dummy_engine, MD3_LIST_ITEM_ONE_LINE, &item);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#else
  rc = md3_list_create(NULL, &list);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_fab(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_fab *fab = NULL;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int c;
#endif

#ifdef UI_TEST_MOCK_ALLOC
  /* Warm up any one-time global buffers (e.g. WebAssembly web bridge buffer) */
  g_malloc_fail_countdown = -1;
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", "Add", &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  fab = NULL;

  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", "Add", &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    fab = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                        "add", "Add", &fab);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", NULL, &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    fab = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                        "add", NULL, &fab);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  /* Test OOM in add_speed_dial_action */
  g_malloc_fail_countdown = -1;
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", "Add", &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_malloc_called = 0;
  rc = md3_fab_add_speed_dial_action(fab, "icon", "Action", NULL, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;

  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  fab = NULL;

  for (c = 0; c < total_allocs; c++) {
    struct md3_fab *test_fab = NULL;
    g_malloc_fail_countdown = -1;
    rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                        "add", "Add", &test_fab);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    g_malloc_fail_countdown = c;
    rc = md3_fab_add_speed_dial_action(test_fab, "icon", "Action", NULL, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    g_malloc_fail_countdown = -1;
    rc = md3_fab_destroy(test_fab);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  g_malloc_fail_countdown = -1;
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", "Add", &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_malloc_called = 0;
  rc = md3_fab_add_speed_dial_action(fab, "icon", NULL, NULL, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;

  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  fab = NULL;

  for (c = 0; c < total_allocs; c++) {
    struct md3_fab *test_fab = NULL;
    g_malloc_fail_countdown = -1;
    rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                        "add", "Add", &test_fab);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    g_malloc_fail_countdown = c;
    rc = md3_fab_add_speed_dial_action(test_fab, "icon", NULL, NULL, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    g_malloc_fail_countdown = -1;
    rc = md3_fab_destroy(test_fab);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* Mock failures in md3_fab_create and md3_fab_add_speed_dial_action */
  g_malloc_fail_countdown = -1;
  g_md3_fab_mock_fail = 1;
  fab = NULL;
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", "Add", &fab);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_fab_mock_fail = 0;

  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", "Add", &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_fab_mock_fail = 2;
  rc = md3_fab_add_speed_dial_action(fab, "icon", "Action", dummy_oom_fab_click,
                                     NULL);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_fab_mock_fail = 0;
  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#else
  rc = md3_fab_create(NULL, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY, "add", "Add",
                      &fab);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_search(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_search_bar *sb = NULL;
  ui_error_t rc;

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_search_bar_create(dummy_engine, "Search", &sb, NULL);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = -1;
  g_md3_search_mock_fail = 1;
  rc = md3_search_bar_create(dummy_engine, "Search", &sb, NULL);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_search_mock_fail = 0;

  rc = md3_search_bar_create(dummy_engine, "Search", &sb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_malloc_fail_countdown = 0;
  rc = md3_search_bar_set_query(sb, "hello");
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
  rc = md3_search_bar_destroy(sb);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#else
  rc = md3_search_bar_create(NULL, "Search", &sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_text_field(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_text_field *tf = NULL;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int c;
#endif

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_FILLED, &tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_text_field_destroy(tf);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    tf = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_FILLED, &tf, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  g_malloc_fail_countdown = -1;
  rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_FILLED, &tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_malloc_fail_countdown = 0;
  rc = md3_text_field_set_text(tf, "some text");
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
  rc = md3_text_field_destroy(tf);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#else
  rc = md3_text_field_create(NULL, MD3_TEXT_FIELD_FILLED, &tf, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_slider(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_slider *s = NULL;
  struct md3_range_slider *rs = NULL;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int c;
#endif

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = md3_slider_create(dummy_engine, MD3_SLIDER_DISCRETE, 0.0f, 100.0f, &s,
                         NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_slider_destroy(s);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    s = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_slider_create(dummy_engine, MD3_SLIDER_DISCRETE, 0.0f, 100.0f, &s,
                           NULL);
    g_malloc_fail_countdown = -1;
    if (s) {
      md3_slider_destroy(s);
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  /* Discrete slider OOM with snapping triggered inside set_step */
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  s = NULL;
  rc = md3_slider_create(dummy_engine, MD3_SLIDER_DISCRETE, -0.5f, 10.0f, &s,
                         NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_slider_destroy(s);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    s = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_slider_create(dummy_engine, MD3_SLIDER_DISCRETE, -0.5f, 10.0f, &s,
                           NULL);
    g_malloc_fail_countdown = -1;
    if (s) {
      rc = md3_slider_destroy(s);
      ASSERT_EQ(UI_ERROR_NONE, rc);
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  /* Range slider OOM */
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = md3_range_slider_create(dummy_engine, 0.0f, 100.0f, &rs);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_range_slider_destroy(rs);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    rs = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_range_slider_create(dummy_engine, 0.0f, 100.0f, &rs);
    g_malloc_fail_countdown = -1;
    if (rs) {
      md3_range_slider_destroy(rs);
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
#else
  rc = md3_slider_create(NULL, MD3_SLIDER_DISCRETE, 0.0f, 100.0f, &s, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_segmented_button(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_segmented_button *btn = NULL;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int c;

  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = md3_segmented_button_create(
      dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &btn, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_segmented_button_destroy(btn);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < total_allocs; c++) {
    btn = NULL;
    g_malloc_fail_countdown = c;
    rc = md3_segmented_button_create(
        dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &btn, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  /* Test OOM in add_segment */
  g_malloc_fail_countdown = -1;
  rc = md3_segmented_button_create(
      dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &btn, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_malloc_called = 0;
  rc = md3_segmented_button_add_segment(btn, "Day", "sun", 1, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = md3_segmented_button_destroy(btn);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  btn = NULL;

  for (c = 0; c < total_allocs; c++) {
    struct md3_segmented_button *tbtn = NULL;
    g_malloc_fail_countdown = -1;
    rc = md3_segmented_button_create(
        dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &tbtn, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    g_malloc_fail_countdown = c;
    rc = md3_segmented_button_add_segment(tbtn, "Day", "sun", 1, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    g_malloc_fail_countdown = -1;
    rc = md3_segmented_button_destroy(tbtn);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  g_malloc_fail_countdown = -1;
  g_md3_segmented_button_mock_fail = 1;
  btn = NULL;
  rc = md3_segmented_button_create(
      dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &btn, NULL);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_segmented_button_mock_fail = 0;
#else
  rc = md3_segmented_button_create(NULL, UI_SEGMENTED_CONTROL_MODE_SINGLE, &btn,
                                   NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_chip(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_chip *chip = NULL;
  ui_error_t rc;

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_chip_create(dummy_engine, MD3_CHIP_FILTER, &chip, NULL);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_chip_create(dummy_engine, MD3_CHIP_FILTER, &chip, NULL);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#else
  rc = md3_chip_create(NULL, MD3_CHIP_FILTER, &chip, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_navigation_bar(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_navigation_bar *bar = NULL;
  ui_error_t rc;

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_navigation_bar_create(dummy_engine, &bar);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#else
  rc = md3_navigation_bar_create(NULL, &bar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

TEST test_md3_oom_dialog(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_dialog *dialog = NULL;
  ui_error_t rc;

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = md3_dialog_create(dummy_engine, MD3_DIALOG_ALERT, &dialog);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#else
  rc = md3_dialog_create(NULL, MD3_DIALOG_ALERT, &dialog);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#endif

  PASS();
}

#ifdef UI_TEST_MOCK_ALLOC
static greatest_err_t sweep_md3_controls_lifecycle(void *udata) {
  void *unused_udata = udata;
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_button *btn = NULL;
  struct md3_list *list = NULL;
  struct md3_dialog *dialog = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t d_rc = UI_ERROR_NONE;

  udata = unused_udata;
  rc = md3_button_create(dummy_engine, MD3_BUTTON_FILLED, &btn);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  d_rc = md3_button_destroy(btn);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }

  rc = md3_list_create(dummy_engine, &list);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  d_rc = md3_list_destroy(list);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }

  rc = md3_dialog_create(dummy_engine, MD3_DIALOG_ALERT, &dialog);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  d_rc = md3_dialog_destroy(dialog);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return GREATEST_ERR_SUCCESS;
}

TEST test_md3_greatest_oom_sweeps(void) {
  UI_ASSERT_OOM_SWEEP(sweep_md3_controls_lifecycle, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_md3_controls_lifecycle, NULL, 0);
  PASS();
}
#endif

/**
 * @brief Test suite for core Material 3 control OOM resilience.
 */
SUITE(md3_oom_controls_suite) {
  RUN_TEST(test_md3_oom_button);
  RUN_TEST(test_md3_oom_list);
  RUN_TEST(test_md3_oom_fab);
  RUN_TEST(test_md3_oom_search);
  RUN_TEST(test_md3_oom_text_field);
  RUN_TEST(test_md3_oom_slider);
  RUN_TEST(test_md3_oom_segmented_button);
  RUN_TEST(test_md3_oom_chip);
  RUN_TEST(test_md3_oom_navigation_bar);
  RUN_TEST(test_md3_oom_dialog);
#ifdef UI_TEST_MOCK_ALLOC
  RUN_TEST(test_md3_greatest_oom_sweeps);
#endif
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 core control OOM tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_oom_controls_suite);
  GREATEST_MAIN_END();
}
