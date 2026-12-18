/**
 * @file test_material3_buttons.c
 * @brief Unit tests for Material 3 button, split button, segmented button, icon
 * button, and FAB widgets.
 */

/* clang-format off */
#include "greatest.h"
#include "material3/md3_button.h"
#include "material3/md3_fab.h"
#include "material3/md3_icon_button.h"
#include "material3/md3_segmented_button.h"
#include "material3/md3_split_button.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Failing CVA on_touched callback for segmented button tests. */
static ui_error_t failing_segmented_cva_touched(void *user_data) {
  if (user_data) {
  }
  return UI_ERROR_UNKNOWN;
}

static ui_error_t on_test_button_clicked(struct ui_button_base *button,
                                         void *user_data) {
  int *clicked;
  if (!button || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  clicked = (int *)user_data;
  *clicked += 1;
  return UI_ERROR_NONE;
}

TEST test_md3_button_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_button *button = NULL;
  struct ui_button_base *base = NULL;
  int clicked_count = 0;
  ui_error_t rc;

  /* Invalid args */
  rc = md3_button_create(NULL, MD3_BUTTON_FILLED, &button);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_create(dummy_engine, (enum md3_button_variant) - 1, &button);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_create(dummy_engine, MD3_BUTTON_VARIANT_COUNT, &button);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_create(dummy_engine, MD3_BUTTON_FILLED, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_set_text(NULL, "Submit");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_set_loading(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_set_icon(NULL, "check");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_set_on_click(NULL, on_test_button_clicked, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Successful creation */
  rc = md3_button_create(dummy_engine, MD3_BUTTON_FILLED, &button);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(button != NULL);

  rc = md3_button_get_base(button, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_button_set_text(button, "Submit");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_button_set_disabled(button, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_button_set_disabled(button, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_button_set_loading(button, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, button->is_loading);

  rc = md3_button_set_loading(button, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, button->is_loading);

  rc = md3_button_set_icon(button, "check");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("check", button->icon_name);

  rc = md3_button_set_icon(button, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', button->icon_name[0]);

  rc = md3_button_set_on_click(button, on_test_button_clicked, &clicked_count);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_button_get_base(button, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  {
    struct md3_button *btn2 = NULL;
    rc = md3_button_create(dummy_engine, MD3_BUTTON_FILLED, &btn2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(btn2 != NULL);
    ui_button_base_destroy(btn2->base);
    btn2->base = NULL;
    rc = md3_button_destroy(btn2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_button_destroy(button);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

static ui_error_t on_split_test_main_click(struct ui_button_base *btn,
                                           void *user_data) {
  int *c;
  if (!btn || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  c = (int *)user_data;
  *c += 1;
  return UI_ERROR_NONE;
}

static ui_error_t on_split_test_trigger_click(struct ui_button_base *btn,
                                              void *user_data) {
  int *c;
  if (!btn || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  c = (int *)user_data;
  *c += 10;
  return UI_ERROR_NONE;
}

static ui_error_t trigger_button_click(struct ui_button_base *btn) {
  struct ui_event ev;
  ui_error_t rc;

  if (!btn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  rc = ui_button_base_process_event(btn, &ev, 10.0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ev.type = UI_EVENT_MOUSE_UP;
  return ui_button_base_process_event(btn, &ev, 20.0);
}

TEST test_md3_split_button_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_split_button *sb = NULL;
  struct ui_split_button_base *base = NULL;
  struct ui_button_base *main_b = NULL;
  struct ui_button_base *trig_b = NULL;
  int main_clicked = 0;
  int trig_clicked = 0;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_split_button_create(NULL, MD3_BUTTON_FILLED, &sb);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_split_button_create(dummy_engine, MD3_BUTTON_FILLED, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      md3_split_button_create(dummy_engine, (enum md3_button_variant) - 1, &sb);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_split_button_create(dummy_engine, MD3_BUTTON_VARIANT_COUNT, &sb);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_get_main_button(NULL, &main_b);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_get_trigger_button(NULL, &trig_b);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_set_text(NULL, "Save");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_set_on_click(NULL, on_split_test_main_click,
                                     &main_clicked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_set_on_trigger_click(NULL, on_split_test_trigger_click,
                                             &trig_clicked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_create(dummy_engine, MD3_BUTTON_FILLED, &sb);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sb != NULL);

  rc = md3_split_button_get_base(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_get_base(sb, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_split_button_get_main_button(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_get_main_button(sb, &main_b);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(main_b != NULL);

  rc = md3_split_button_get_trigger_button(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_split_button_get_trigger_button(sb, &trig_b);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(trig_b != NULL);

  rc = md3_split_button_set_text(sb, "Save");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_split_button_set_on_click(sb, on_split_test_main_click,
                                     &main_clicked);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_split_button_set_on_trigger_click(sb, on_split_test_trigger_click,
                                             &trig_clicked);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = trigger_button_click(main_b);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, main_clicked);

  rc = trigger_button_click(trig_b);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(10, trig_clicked);

  rc = md3_split_button_set_disabled(sb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_split_button_set_disabled(sb, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  {
    struct ui_split_button_base *saved_base = sb->base;
    sb->base = NULL;
    rc = md3_split_button_set_text(sb, "Save");
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_split_button_set_on_click(sb, on_split_test_main_click, NULL);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_split_button_set_on_trigger_click(sb, on_split_test_trigger_click,
                                               NULL);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    sb->base = saved_base;
  }

  {
    struct md3_split_button *sb2 = NULL;
    rc = md3_split_button_create(dummy_engine, MD3_BUTTON_FILLED, &sb2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(sb2 != NULL);
    ui_split_button_base_destroy(sb2->base);
    sb2->base = NULL;
    rc = md3_split_button_destroy(sb2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_split_button_destroy(sb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_segmented_button_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_segmented_button *sb = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_segmented_control_base *base = NULL;
  struct ui_segmented_button_base *seg = NULL;
  int is_sel;
  int i;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_segmented_button_create(NULL, UI_SEGMENTED_CONTROL_MODE_SINGLE, &sb,
                                   &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_segmented_button_create(
      dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_segmented_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Single-select mode */
  rc = md3_segmented_button_create(dummy_engine,
                                   UI_SEGMENTED_CONTROL_MODE_SINGLE, &sb, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sb != NULL);
  ASSERT(cva != NULL);

  rc = md3_segmented_button_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_segmented_button_get_base(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_segmented_button_get_base(sb, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_segmented_button_add_segment(NULL, "Day", "sun", 101, &seg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_segmented_button_add_segment(sb, "Day", "sun", 101, &seg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(seg != NULL);

  /* Icon only and label only */
  rc = md3_segmented_button_add_segment(sb, "Week", NULL, 102, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_segmented_button_add_segment(sb, NULL, "grid", 103, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_segmented_button_add_segment(sb, NULL, NULL, 104, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_segmented_button_select_segment(NULL, 102);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_segmented_button_select_segment(sb, 102);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_segmented_button_is_selected(NULL, 102, &is_sel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_segmented_button_is_selected(sb, 102, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_segmented_button_is_selected(sb, 102, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_sel);

  rc = md3_segmented_button_is_selected(sb, 101, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, is_sel);

  /* Non-existent segment */
  rc = md3_segmented_button_select_segment(sb, 999);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);
  rc = md3_segmented_button_is_selected(sb, 999, &is_sel);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);

  /* CVA invocation */
  {
    union ui_signal_payload payload;
    payload.int_val = 101;
    rc = cva->write_value(NULL, payload);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = cva->write_value(cva->component, payload);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_segmented_button_is_selected(sb, 101, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_sel);

  rc = cva->set_disabled_state(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = cva->set_disabled_state(cva->component, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = cva->set_disabled_state(cva->component, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Fill up segments to test capacity guard */
  for (i = 0; i < 12; i++) {
    rc = md3_segmented_button_add_segment(sb, "Extra", NULL, 200 + i, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_segmented_button_add_segment(sb, "Overflow", NULL, 999, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_segmented_button_destroy(sb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Test destroy with a segment having NULL base */
  {
    struct md3_segmented_button *sb_null_seg = NULL;
    rc = md3_segmented_button_create(
        dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &sb_null_seg, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_segmented_button_add_segment(sb_null_seg, "Seg", NULL, 1, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    sb_null_seg->segments[0].base = NULL;
    rc = md3_segmented_button_destroy(sb_null_seg);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* Multi-select mode */
  rc = md3_segmented_button_create(dummy_engine,
                                   UI_SEGMENTED_CONTROL_MODE_MULTI, &sb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_segmented_button_add_segment(sb, "Bold", "format_bold", 1, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_segmented_button_add_segment(sb, "Italic", "format_italic", 2, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_segmented_button_select_segment(sb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_segmented_button_select_segment(sb, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_segmented_button_is_selected(sb, 1, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_sel);
  rc = md3_segmented_button_is_selected(sb, 2, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_sel);

  /* Toggle segment 1 off */
  rc = md3_segmented_button_select_segment(sb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_segmented_button_is_selected(sb, 1, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, is_sel);

  rc = md3_segmented_button_destroy(sb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Error branches in md3_segmented_button_select_segment */
  {
    struct md3_segmented_button *sb_err = NULL;
    struct ui_segmented_button_base *saved_seg = NULL;
    struct ui_control_value_accessor base_cva;

    /* Single-select: set_selected(..., 1) and set_selected(..., 0) failures */
    rc = md3_segmented_button_create(
        dummy_engine, UI_SEGMENTED_CONTROL_MODE_SINGLE, &sb_err, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_segmented_button_add_segment(sb_err, "A", NULL, 1, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_segmented_button_add_segment(sb_err, "B", NULL, 2, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    saved_seg = sb_err->segments[0].base;
    sb_err->segments[0].base = NULL;

    rc = md3_segmented_button_select_segment(sb_err, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

    rc = md3_segmented_button_select_segment(sb_err, 2);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

    sb_err->segments[0].base = saved_seg;
    rc = md3_segmented_button_destroy(sb_err);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* Multi-select: get_selected failure */
    sb_err = NULL;
    rc = md3_segmented_button_create(
        dummy_engine, UI_SEGMENTED_CONTROL_MODE_MULTI, &sb_err, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_segmented_button_add_segment(sb_err, "A", NULL, 1, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    saved_seg = sb_err->segments[0].base;
    sb_err->segments[0].base = NULL;
    rc = md3_segmented_button_select_segment(sb_err, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    sb_err->segments[0].base = saved_seg;
    rc = md3_segmented_button_destroy(sb_err);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* Multi-select: set_selected failure after get_selected succeeds */
    sb_err = NULL;
    memset(&base_cva, 0, sizeof(base_cva));
    rc = md3_segmented_button_create(
        dummy_engine, UI_SEGMENTED_CONTROL_MODE_MULTI, &sb_err, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_segmented_control_base_destroy(sb_err->base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_segmented_control_base_create(&sb_err->base, &base_cva);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_segmented_control_base_set_mode(sb_err->base,
                                            UI_SEGMENTED_CONTROL_MODE_MULTI);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = base_cva.register_on_touched(sb_err->base,
                                      failing_segmented_cva_touched, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_segmented_button_add_segment(sb_err, "A", NULL, 1, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_segmented_button_select_segment(sb_err, 1);
    ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
    rc = md3_segmented_button_destroy(sb_err);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  PASS();
}

TEST test_md3_icon_button_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_icon_button *ib = NULL;
  struct ui_button_base *base = NULL;
  int is_sel;
  int clicked = 0;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_icon_button_create(NULL, MD3_ICON_BUTTON_STANDARD, "star", &ib);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_button_create(dummy_engine, MD3_ICON_BUTTON_STANDARD, "star",
                              NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_button_create(dummy_engine, (enum md3_icon_button_variant) - 1,
                              "star", &ib);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_button_create(dummy_engine, MD3_ICON_BUTTON_VARIANT_COUNT,
                              "star", &ib);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc =
      md3_icon_button_create(dummy_engine, MD3_ICON_BUTTON_STANDARD, NULL, &ib);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ib != NULL);
  rc = md3_icon_button_destroy(ib);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_icon_button_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_set_on_click(NULL, on_test_button_clicked, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_set_toggleable(NULL, 1, "star");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_set_selected(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_is_selected(NULL, &is_sel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_set_icon(NULL, "star");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_create(dummy_engine, MD3_ICON_BUTTON_OUTLINED, "star",
                              &ib);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ib != NULL);

  rc = md3_icon_button_get_base(ib, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_is_selected(ib, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_icon_button_set_icon(ib, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', ib->icon_name[0]);

  rc = md3_icon_button_get_base(ib, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_icon_button_set_disabled(ib, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_icon_button_set_disabled(ib, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_icon_button_set_on_click(ib, on_test_button_clicked, &clicked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = trigger_button_click(base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, clicked);

  /* Non-toggleable selected state change */
  rc = md3_icon_button_set_selected(ib, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Toggleable configuration */
  rc = md3_icon_button_set_toggleable(ib, 1, "star_filled");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_icon_button_set_selected(ib, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_icon_button_is_selected(ib, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_sel);

  rc = md3_icon_button_set_selected(ib, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_icon_button_is_selected(ib, &is_sel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, is_sel);

  rc = md3_icon_button_set_toggleable(ib, 0, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Toggleable without selected icon name */
  rc = md3_icon_button_set_toggleable(ib, 1, "");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_icon_button_set_selected(ib, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_icon_button_set_toggleable(ib, 0, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_icon_button_set_icon(ib, "favorite");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Non-toggleable selected changes with valid base and icon_name present */
  rc = md3_icon_button_set_selected(ib, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_icon_button_set_selected(ib, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Set selected on button with no icon */
  {
    struct md3_icon_button *no_icon = NULL;
    struct ui_button_base *saved_base = NULL;
    struct ui_component *comp = NULL;
    struct ui_dom_node *saved_root = NULL;
    rc = md3_icon_button_create(dummy_engine, MD3_ICON_BUTTON_STANDARD, NULL,
                                &no_icon);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_icon_button_set_selected(no_icon, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_icon_button_set_selected(no_icon, 0);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_button_base_get_component(no_icon->base, &comp);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    saved_root = comp->shadow_root;
    comp->shadow_root = NULL;
    rc = md3_icon_button_set_selected(no_icon, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    comp->shadow_root = saved_root;
    saved_base = no_icon->base;
    no_icon->base = NULL;
    rc = md3_icon_button_set_selected(no_icon, 0);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    no_icon->base = saved_base;
    rc = md3_icon_button_destroy(no_icon);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* Failure path with base = NULL when toggleable is true and selected is 1 */
  {
    struct ui_button_base *saved_base = NULL;
    rc = md3_icon_button_set_toggleable(ib, 1, "favorite_sel");
    ASSERT_EQ(UI_ERROR_NONE, rc);
    saved_base = ib->base;
    ib->base = NULL;
    rc = md3_icon_button_set_selected(ib, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_icon_button_set_selected(ib, 0);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    ib->base = saved_base;
  }

  {
    struct md3_icon_button *ib2 = NULL;
    rc = md3_icon_button_create(dummy_engine, MD3_ICON_BUTTON_STANDARD, NULL,
                                &ib2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(ib2 != NULL);
    ui_button_base_destroy(ib2->base);
    ib2->base = NULL;
    rc = md3_icon_button_destroy(ib2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_icon_button_destroy(ib);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

static ui_error_t on_fab_speed_dial_click(struct ui_button_base *btn,
                                          void *user_data) {
  int *c;
  if (!btn || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  c = (int *)user_data;
  *c += 5;
  return UI_ERROR_NONE;
}

TEST test_md3_fab_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_fab *fab = NULL;
  struct md3_fab *fab_alt = NULL;
  struct ui_fab_base *base = NULL;
  struct md3_fab dummy_fab;
  enum ui_fab_state state;
  int action_clicked = 0;
  int fab_clicked = 0;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_fab_create(NULL, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY, "add", NULL,
                      &fab);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_create(dummy_engine, (enum md3_fab_size) - 1, MD3_FAB_PRIMARY,
                      "add", NULL, &fab);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_COUNT, MD3_FAB_PRIMARY, "add",
                      NULL, &fab);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR,
                      (enum md3_fab_variant) - 1, "add", NULL, &fab);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_VARIANT_COUNT,
                      "add", NULL, &fab);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_PRIMARY,
                      "add", NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_fab_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Alternative label/icon combinations */
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_SMALL, MD3_FAB_SURFACE, NULL,
                      "LabelOnly", &fab_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fab_alt != NULL);
  rc = md3_fab_destroy(fab_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_LARGE, MD3_FAB_SECONDARY,
                      "IconOnly", NULL, &fab_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fab_alt != NULL);
  rc = md3_fab_destroy(fab_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_REGULAR, MD3_FAB_TERTIARY,
                      NULL, NULL, &fab_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fab_alt != NULL);
  rc = md3_fab_destroy(fab_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  fab_alt = NULL;

  /* Extended FAB */
  rc = md3_fab_create(dummy_engine, MD3_FAB_SIZE_EXTENDED, MD3_FAB_PRIMARY,
                      "edit", "Compose", &fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fab != NULL);

  rc = md3_fab_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_get_base(fab, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_get_base(fab, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_fab_set_elevation(NULL, 2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_set_elevation(fab, 4);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_fab_set_elevation(fab, 99);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_fab_add_speed_dial_action(NULL, "attach_file", "Attach",
                                     on_fab_speed_dial_click, &action_clicked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_add_speed_dial_action(fab, "attach_file", "Attach",
                                     on_fab_speed_dial_click, &action_clicked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_fab_add_speed_dial_action(fab, "icon_only", NULL, NULL, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_fab_add_speed_dial_action(fab, NULL, NULL, NULL, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_fab_toggle(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_toggle(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_fab_get_speed_dial_state(NULL, &state);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_get_speed_dial_state(fab, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_get_speed_dial_state(fab, &state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_FAB_STATE_EXPANDING, state);

  rc = md3_fab_tick(NULL, 350.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_fab_tick(fab, 350.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_fab_get_speed_dial_state(fab, &state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_FAB_STATE_EXPANDED, state);

  rc = md3_fab_set_on_click(NULL, on_test_button_clicked, &fab_clicked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  memset(&dummy_fab, 0, sizeof(dummy_fab));
  rc = md3_fab_set_on_click(&dummy_fab, on_test_button_clicked, &fab_clicked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_fab_set_on_click(fab, on_test_button_clicked, &fab_clicked);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_fab_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

SUITE(md3_buttons_suite) {
  RUN_TEST(test_md3_button_lifecycle);
  RUN_TEST(test_md3_split_button_lifecycle);
  RUN_TEST(test_md3_segmented_button_lifecycle);
  RUN_TEST(test_md3_icon_button_lifecycle);
  RUN_TEST(test_md3_fab_lifecycle);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_buttons_suite);
  GREATEST_MAIN_END();
}
