/**
 * @file test_fluent2_controls.c
 * @brief Unit and OOM fault-injection tests for Fluent 2 interactive controls.
 */

/* clang-format off */
#include "fluent2/fluent2_controls.h"
#include "greatest.h"
#include <math.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
extern int g_malloc_called;
extern int g_fluent2_mock_split_main_fail;
#endif

SUITE(fluent2_controls_suite);

TEST test_fluent2_buttons_and_split(void) {
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct fluent2_button *btn = NULL;
  struct fluent2_split_button *sp = NULL;
  struct ui_button_base *bbase = NULL;
  struct ui_split_button_base *sbase = NULL;
  enum fluent2_button_appearance app = FLUENT2_BUTTON_SUBTLE;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int i;
#endif

  rc = fluent2_button_create(NULL, FLUENT2_BUTTON_PRIMARY, &btn);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_create(eng, FLUENT2_BUTTON_PRIMARY, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_create(eng, FLUENT2_BUTTON_APPEARANCE_COUNT, &btn);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = fluent2_button_create(eng, FLUENT2_BUTTON_PRIMARY, &btn);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(btn != NULL);

  rc = fluent2_button_get_appearance(NULL, &app);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_get_appearance(btn, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_get_appearance(btn, &app);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(FLUENT2_BUTTON_PRIMARY, app);

  rc = fluent2_button_get_base(NULL, &bbase);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_get_base(btn, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_get_base(btn, &bbase);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(bbase != NULL);

  rc = fluent2_button_set_text(NULL, "Save");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_set_text(btn, "Save");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_button_destroy(btn);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Split button */
  rc = fluent2_split_button_create(NULL, &sp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_create(eng, &sp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sp != NULL);

  rc = fluent2_split_button_get_base(NULL, &sbase);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_get_base(sp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_get_base(sp, &sbase);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sbase != NULL);

  rc = fluent2_split_button_set_text(NULL, "Deploy");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_set_text(sp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_set_text(sp, "Deploy");
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_fluent2_mock_split_main_fail = 1;
  rc = fluent2_split_button_set_text(sp, "Deploy");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_fluent2_mock_split_main_fail = 0;
#endif

  rc = fluent2_split_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_split_button_destroy(sp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  btn = NULL;
  rc = fluent2_button_create(eng, FLUENT2_BUTTON_STANDARD, &btn);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_button_destroy(btn);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    btn = NULL;
    g_malloc_fail_countdown = i;
    rc = fluent2_button_create(eng, FLUENT2_BUTTON_STANDARD, &btn);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  sp = NULL;
  rc = fluent2_split_button_create(eng, &sp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_split_button_destroy(sp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    sp = NULL;
    g_malloc_fail_countdown = i;
    rc = fluent2_split_button_create(eng, &sp);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

TEST test_fluent2_selection_controls(void) {
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct fluent2_toggle_button *tb = NULL;
  struct fluent2_checkbox *cb = NULL;
  struct fluent2_radio_group *rg = NULL;
  struct fluent2_switch *sw = NULL;
  struct ui_radio_group_base *rg_base = NULL;
  struct ui_control_value_accessor cva;
  enum ui_checkbox_state cb_state = UI_CHECKBOX_STATE_UNCHECKED;
  int checked = 0;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int i;
#endif

  /* Toggle button */
  rc = fluent2_toggle_button_create(NULL, &tb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_toggle_button_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_toggle_button_create(eng, &tb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_toggle_button_destroy(tb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  memset(&cva, 0, sizeof(cva));
  rc = fluent2_toggle_button_create(eng, &tb, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);
  rc = fluent2_toggle_button_set_checked(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_toggle_button_set_checked(tb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_toggle_button_is_checked(NULL, &checked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_toggle_button_is_checked(tb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_toggle_button_is_checked(tb, &checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, checked);
  rc = fluent2_toggle_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_toggle_button_destroy(tb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Checkbox */
  rc = fluent2_checkbox_create(NULL, &cb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_create(eng, &cb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_checkbox_destroy(cb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  memset(&cva, 0, sizeof(cva));
  rc = fluent2_checkbox_create(eng, &cb, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);
  rc = fluent2_checkbox_set_state(NULL, UI_CHECKBOX_STATE_INDETERMINATE);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_set_state(cb, UI_CHECKBOX_STATE_INDETERMINATE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_checkbox_get_state(NULL, &cb_state);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_get_state(cb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_get_state(cb, &cb_state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_CHECKBOX_STATE_INDETERMINATE, cb_state);
  rc = fluent2_checkbox_set_label(NULL, "Accept");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_set_label(cb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_set_label(cb, "Accept");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_checkbox_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_checkbox_destroy(cb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Radio group */
  rc = fluent2_radio_group_create(NULL, &rg, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_radio_group_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  memset(&cva, 0, sizeof(cva));
  rc = fluent2_radio_group_create(eng, &rg, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);
  rc = fluent2_radio_group_get_base(NULL, &rg_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_radio_group_get_base(rg, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_radio_group_get_base(rg, &rg_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(rg_base != NULL);
  rc = fluent2_radio_group_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_radio_group_destroy(rg);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Switch */
  rc = fluent2_switch_create(NULL, &sw, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_switch_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  memset(&cva, 0, sizeof(cva));
  rc = fluent2_switch_create(eng, &sw, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);
  rc = fluent2_switch_set_checked(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_switch_set_checked(sw, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  checked = 0;
  rc = fluent2_switch_get_checked(NULL, &checked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_switch_get_checked(sw, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_switch_get_checked(sw, &checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, checked);
  rc = fluent2_switch_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_switch_destroy(sw);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = fluent2_toggle_button_create(eng, &tb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_toggle_button_destroy(tb);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_toggle_button_create(eng, &tb, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_checkbox_create(eng, &cb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_checkbox_destroy(cb);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_checkbox_create(eng, &cb, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_radio_group_create(eng, &rg, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_radio_group_destroy(rg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_radio_group_create(eng, &rg, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_switch_create(eng, &sw, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_switch_destroy(sw);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_switch_create(eng, &sw, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

TEST test_fluent2_slider_input_combobox(void) {
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct fluent2_slider *sl = NULL;
  struct fluent2_input *in = NULL;
  struct fluent2_combobox *combo = NULL;
  struct ui_select_base *sel_base = NULL;
  struct ui_control_value_accessor cva;
  const char *txt = NULL;
  float val = 0.0f;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int i;
#endif

  /* Slider */
  rc = fluent2_slider_create(NULL, &sl, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_slider_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  memset(&cva, 0, sizeof(cva));
  rc = fluent2_slider_create(eng, &sl, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);

  rc = fluent2_slider_configure(NULL, 0.0f, 100.0f, 40.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_slider_configure(sl, 100.0f, 50.0f, 40.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_slider_configure(sl, 0.0f, 100.0f, 42.5f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  /* Force OOM inside set_min and set_max attribute updates */
  g_malloc_fail_countdown = 0;
  rc = fluent2_slider_configure(sl, 10.0f, 200.0f, 50.0f);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_slider_configure(sl, 5.0f, 150.0f, 60.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_slider_configure(sl, 2.0f + (float)i, 250.0f + (float)i,
                                  75.0f + (float)i);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;
  rc = fluent2_slider_configure(sl, 0.0f, 100.0f, 42.5f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#endif

  rc = fluent2_slider_get_value(NULL, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_slider_get_value(sl, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_slider_get_value(sl, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)(val - 42.5f)) < 1e-4);

  rc = fluent2_slider_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_slider_destroy(sl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Input */
  rc = fluent2_input_create(NULL, &in, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_create(eng, &in, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_input_destroy(in);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  memset(&cva, 0, sizeof(cva));
  rc = fluent2_input_create(eng, &in, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);

  rc = fluent2_input_set_text_and_placeholder(NULL, "abc", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_set_text_and_placeholder(in, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_set_text_and_placeholder(in, "hello", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_input_set_text_and_placeholder(in, "world", "Search...");
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = fluent2_input_set_text_and_placeholder(in, "oom_text", "oom_ph");
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif

  rc = fluent2_input_get_text(NULL, &txt);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_get_text(in, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_get_text(in, &txt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("world", txt);

  rc = fluent2_input_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_input_destroy(in);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Combobox */
  rc = fluent2_combobox_create(NULL, &combo, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_create(eng, &combo, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_combobox_destroy(combo);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  memset(&cva, 0, sizeof(cva));
  rc = fluent2_combobox_create(eng, &combo, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);

  rc = fluent2_combobox_add_option(NULL, "One", "1");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_add_option(combo, NULL, "1");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_add_option(combo, "One", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_add_option(combo, "One", "1");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_combobox_get_base(NULL, &sel_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_get_base(combo, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_get_base(combo, &sel_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sel_base != NULL);

  rc = fluent2_combobox_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_combobox_destroy(combo);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = fluent2_slider_create(eng, &sl, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_slider_destroy(sl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_slider_create(eng, &sl, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_input_create(eng, &in, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_input_destroy(in);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_input_create(eng, &in, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_combobox_create(eng, &combo, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_combobox_destroy(combo);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_combobox_create(eng, &combo, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

SUITE(fluent2_controls_suite) {
  RUN_TEST(test_fluent2_buttons_and_split);
  RUN_TEST(test_fluent2_selection_controls);
  RUN_TEST(test_fluent2_slider_input_combobox);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(fluent2_controls_suite);
  GREATEST_MAIN_END();
}
