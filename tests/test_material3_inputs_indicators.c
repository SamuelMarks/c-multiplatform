/**
 * @file test_material3_inputs_indicators.c
 * @brief Unit tests for Material 3 checkbox, radio button, switch, text field,
 * search, slider, and progress widgets.
 */

/* clang-format off */
#include "greatest.h"
#include "material3/md3_checkbox.h"
#include "material3/md3_progress.h"
#include "material3/md3_radio_button.h"
#include "material3/md3_search.h"
#include "material3/md3_slider.h"
#include "material3/md3_switch.h"
#include "material3/md3_text_field.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

TEST test_md3_checkbox_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_checkbox *cb = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_checkbox_base *base = NULL;
  int is_checked = 0;
  ui_error_t rc;

  /* Invalid args */
  rc = md3_checkbox_create(NULL, &cb, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_create(dummy_engine, NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_set_checked(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_get_checked(NULL, &is_checked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_set_indeterminate(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Creation with out_cva == NULL */
  rc = md3_checkbox_create(dummy_engine, &cb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cb != NULL);
  rc = md3_checkbox_destroy(cb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Successful creation */
  rc = md3_checkbox_create(dummy_engine, &cb, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cb != NULL);
  ASSERT(cva != NULL);

  rc = md3_checkbox_get_base(cb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_get_checked(cb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_checkbox_set_checked(cb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_checkbox_get_checked(cb, &is_checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_checked);

  rc = md3_checkbox_set_indeterminate(cb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, cb->is_indeterminate);

  rc = md3_checkbox_set_indeterminate(cb, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, cb->is_indeterminate);

  rc = md3_checkbox_set_disabled(cb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_checkbox_set_disabled(cb, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* CVA invocation */
  {
    union ui_signal_payload payload;
    memset(&payload, 0, sizeof(payload));
    rc = cva->write_value(NULL, payload);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

    payload.bool_val = UI_FALSE;
    rc = cva->write_value(cva->component, payload);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    payload.bool_val = UI_TRUE;
    rc = cva->write_value(cva->component, payload);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    rc = cva->set_disabled_state(NULL, UI_TRUE);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

    rc = cva->set_disabled_state(cva->component, UI_TRUE);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    rc = cva->set_disabled_state(cva->component, UI_FALSE);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_checkbox_get_checked(cb, &is_checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_checked);

  rc = md3_checkbox_get_base(cb, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  {
    struct ui_checkbox_base *saved_base = cb->base;
    cb->base = NULL;
    rc = md3_checkbox_get_checked(cb, &is_checked);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_checkbox_set_indeterminate(cb, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    cb->base = saved_base;
  }

  {
    struct md3_checkbox *cb2 = NULL;
    rc = md3_checkbox_create(dummy_engine, &cb2, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(cb2 != NULL);
    ui_checkbox_base_destroy(cb2->base);
    cb2->base = NULL;
    rc = md3_checkbox_destroy(cb2);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  }

  rc = md3_checkbox_destroy(cb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_radio_group_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_radio_group *grp = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_radio_group_base *base = NULL;
  int selected = -1;
  ui_error_t rc;

  /* Invalid args */
  rc = md3_radio_group_create(NULL, &grp, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_create(dummy_engine, NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_set_selected_index(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_get_selected_index(NULL, &selected);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Successful creation with out_cva NULL */
  rc = md3_radio_group_create(dummy_engine, &grp, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(grp != NULL);
  rc = md3_radio_group_destroy(grp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Successful creation */
  rc = md3_radio_group_create(dummy_engine, &grp, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(grp != NULL);
  ASSERT(cva != NULL);

  rc = md3_radio_group_get_base(grp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_get_selected_index(grp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_radio_group_set_selected_index(grp, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_radio_group_get_selected_index(grp, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, selected);

  rc = md3_radio_group_set_disabled(grp, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, grp->is_disabled);

  rc = md3_radio_group_set_disabled(grp, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, grp->is_disabled);

  /* CVA invocation */
  {
    union ui_signal_payload payload;
    memset(&payload, 0, sizeof(payload));
    rc = cva->write_value(NULL, payload);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    payload.int_val = 1;
    rc = cva->write_value(cva->component, payload);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_radio_group_get_selected_index(grp, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);

  rc = cva->set_disabled_state(NULL, UI_TRUE);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = cva->set_disabled_state(cva->component, UI_TRUE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, grp->is_disabled);

  rc = cva->set_disabled_state(cva->component, UI_FALSE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, grp->is_disabled);

  rc = md3_radio_group_get_base(grp, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  {
    struct md3_radio_group *grp2 = NULL;
    rc = md3_radio_group_create(dummy_engine, &grp2, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(grp2 != NULL);
    ui_radio_group_base_destroy(grp2->base);
    grp2->base = NULL;
    rc = md3_radio_group_destroy(grp2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_radio_group_destroy(grp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_switch_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_switch *sw = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_slide_toggle_base *base = NULL;
  int is_checked = 0;
  ui_error_t rc;

  /* Invalid args */
  rc = md3_switch_create(NULL, &sw, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_create(dummy_engine, NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_set_checked(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_get_checked(NULL, &is_checked);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_set_show_icon(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Successful creation with out_cva NULL */
  rc = md3_switch_create(dummy_engine, &sw, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sw != NULL);
  rc = md3_switch_destroy(sw);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Successful creation */
  rc = md3_switch_create(dummy_engine, &sw, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sw != NULL);
  ASSERT(cva != NULL);

  rc = md3_switch_get_base(sw, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_get_checked(sw, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_switch_set_checked(sw, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_switch_get_checked(sw, &is_checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_checked);

  rc = md3_switch_set_checked(sw, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_switch_get_checked(sw, &is_checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, is_checked);

  rc = md3_switch_set_show_icon(sw, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, sw->show_icon);

  rc = md3_switch_set_show_icon(sw, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, sw->show_icon);

  rc = md3_switch_set_disabled(sw, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_switch_set_disabled(sw, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* CVA invocation */
  {
    union ui_signal_payload payload;
    memset(&payload, 0, sizeof(payload));
    rc = cva->write_value(NULL, payload);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    payload.bool_val = UI_FALSE;
    rc = cva->write_value(cva->component, payload);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    payload.bool_val = UI_TRUE;
    rc = cva->write_value(cva->component, payload);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_switch_get_checked(sw, &is_checked);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_checked);

  rc = cva->set_disabled_state(NULL, UI_TRUE);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = cva->set_disabled_state(cva->component, UI_TRUE);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = cva->set_disabled_state(cva->component, UI_FALSE);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_switch_get_base(sw, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  {
    struct md3_switch *sw2 = NULL;
    rc = md3_switch_create(dummy_engine, &sw2, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(sw2 != NULL);
    ui_slide_toggle_base_destroy(sw2->base);
    sw2->base = NULL;
    rc = md3_switch_destroy(sw2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_switch_destroy(sw);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_text_field_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_text_field *tf = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_input_base *input = NULL;
  const char *val = NULL;
  struct md3_text_field *dummy_tf = NULL;
  union ui_signal_payload payload;
  ui_error_t rc;

  /* Invalid args */
  rc = md3_text_field_create(NULL, MD3_TEXT_FIELD_FILLED, &tf, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_text_field_create(dummy_engine, (enum md3_text_field_variant) - 1,
                             &tf, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_VARIANT_COUNT, &tf,
                             &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_FILLED, NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_text_field_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Test destroy with NULL internal fields */
  dummy_tf = (struct md3_text_field *)malloc(sizeof(struct md3_text_field));
  ASSERT(dummy_tf != NULL);
  memset(dummy_tf, 0, sizeof(struct md3_text_field));
  rc = md3_text_field_destroy(dummy_tf);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Successful creation with out_cva == NULL */
  rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_OUTLINED, &tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tf != NULL);
  rc = md3_text_field_destroy(tf);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  tf = NULL;

  /* Successful creation with out_cva */
  rc = md3_text_field_create(dummy_engine, MD3_TEXT_FIELD_FILLED, &tf, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tf != NULL);
  ASSERT(cva != NULL);

  /* NULL field invalid arguments */
  rc = md3_text_field_set_label(NULL, "Username");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_set_supporting_text(NULL, "Hint");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_set_prefix(NULL, "$");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_set_suffix(NULL, "%");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_set_text(NULL, "text");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_get_text(NULL, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_get_text(tf, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_set_error_text(NULL, "err");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_get_input_base(NULL, &input);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_text_field_get_input_base(tf, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Valid operations */
  rc = md3_text_field_set_label(tf, "Username");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_set_supporting_text(tf, "Required field");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_set_prefix(tf, "@");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("@", tf->prefix_text);

  rc = md3_text_field_set_prefix(tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', tf->prefix_text[0]);

  rc = md3_text_field_set_suffix(tf, ".com");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ(".com", tf->suffix_text);

  rc = md3_text_field_set_suffix(tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', tf->suffix_text[0]);

  rc = md3_text_field_set_text(tf, "johndoe");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_get_text(tf, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("johndoe", val);

  rc = md3_text_field_set_text(tf, "");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_set_text(tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_set_error_text(tf, "Invalid user");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_set_error_text(tf, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_set_disabled(tf, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_text_field_set_disabled(tf, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* CVA invocation */
  payload.ptr_val = (void *)"newuser";
  rc = cva->write_value(NULL, payload);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = cva->write_value(cva->component, payload);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  payload.ptr_val = NULL;
  rc = cva->write_value(cva->component, payload);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_get_text(tf, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("", val);

  rc = cva->set_disabled_state(NULL, UI_FALSE);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = cva->set_disabled_state(cva->component, UI_TRUE);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = cva->set_disabled_state(cva->component, UI_FALSE);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_text_field_get_input_base(tf, &input);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(input != NULL);

  rc = md3_text_field_destroy(tf);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_search_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_search_bar *sb = NULL;
  struct md3_search_bar *sb2 = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_search_bar_base *base = NULL;
  struct md3_search_view *view = NULL;
  const char *q = NULL;
  size_t count = 0;
  const char *item = NULL;
  size_t i;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_search_bar_create(NULL, "Search", &sb, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_create(dummy_engine, "Search", NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_search_bar_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Create with placeholder=NULL, out_cva=NULL */
  rc = md3_search_bar_create(dummy_engine, NULL, &sb2, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sb2 != NULL);
  rc = md3_search_bar_destroy(sb2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_search_bar_create(dummy_engine, "Search...", &sb, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sb != NULL);

  rc = md3_search_bar_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_get_base(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_get_base(sb, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_search_bar_set_query(NULL, "q");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_set_query(sb, "Material Design");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_search_bar_get_query(NULL, &q);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_get_query(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_get_query(sb, &q);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("Material Design", q);

  rc = md3_search_bar_set_loading(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_set_loading(sb, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_search_bar_set_loading(sb, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_search_bar_open_view(NULL, &view);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_open_view(sb, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_bar_open_view(sb, &view);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(view != NULL);
  ASSERT_EQ(1, view->is_open);

  rc = md3_search_view_add_history_item(NULL, "tokens");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_view_add_history_item(view, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_search_view_add_history_item(view, "tokens");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_search_view_add_history_item(view, "elevation");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_search_view_get_history_count(NULL, &count);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_view_get_history_count(view, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_view_get_history_count(view, &count);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, count);

  rc = md3_search_view_get_history_item(NULL, 0, &item);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_view_get_history_item(view, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_view_get_history_item(view, 0, &item);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("tokens", item);

  rc = md3_search_view_get_history_item(view, 99, &item);
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, rc);

  /* Fill up history to test overflow branch */
  for (i = 2; i < MD3_SEARCH_MAX_HISTORY; i++) {
    rc = md3_search_view_add_history_item(view, "dummy");
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_search_view_add_history_item(view, "overflow");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_search_view_close(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_search_view_close(view);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, view->is_open);

  rc = md3_search_bar_destroy(sb);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

static ui_error_t on_slider_change(struct ui_slider_base *s, float val,
                                   void *ud) {
  float *v;
  if (!s || !ud) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  v = (float *)ud;
  *v = val;
  return UI_ERROR_NONE;
}

TEST test_md3_slider_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_slider *s = NULL;
  struct ui_control_value_accessor *cva = NULL;
  struct ui_slider_base *base = NULL;
  struct md3_range_slider *rs = NULL;
  struct ui_range_slider_base *rbase = NULL;
  float val = 0.0f;
  float low = 0.0f;
  float high = 0.0f;
  float cb_val = 0.0f;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_slider_create(NULL, MD3_SLIDER_CONTINUOUS, 0.0f, 100.0f, &s, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_create(dummy_engine, MD3_SLIDER_CONTINUOUS, 100.0f, 0.0f, &s,
                         &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_create(dummy_engine, MD3_SLIDER_CONTINUOUS, 0.0f, 100.0f,
                         NULL, &cva);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_slider_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Continuous Slider */
  rc = md3_slider_create(dummy_engine, MD3_SLIDER_CONTINUOUS, 0.0f, 100.0f, &s,
                         &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(s != NULL);

  rc = md3_slider_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_get_base(s, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_get_base(s, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_slider_set_value(NULL, 42.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_set_value(s, 42.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_slider_get_value(NULL, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_get_value(s, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_get_value(s, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(42.0f, val, "%f");

  rc = md3_slider_set_step(NULL, 2.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_set_step(s, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  {
    struct ui_slider_base *saved_base = s->base;
    s->base = NULL;
    rc = md3_slider_set_step(s, 2.0f);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    s->base = saved_base;
  }
  rc = md3_slider_set_step(s, 2.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_slider_set_disabled(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_set_disabled(s, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_slider_set_disabled(s, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_slider_set_on_change(NULL, on_slider_change, &cb_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_slider_set_on_change(s, on_slider_change, &cb_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_slider_destroy(s);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Discrete Slider */
  rc = md3_slider_create(dummy_engine, MD3_SLIDER_DISCRETE, 0.0f, 10.0f, &s,
                         NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(s != NULL);
  rc = md3_slider_destroy(s);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Range Slider */
  rc = md3_range_slider_create(NULL, 0.0f, 100.0f, &rs);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_create(dummy_engine, 100.0f, 0.0f, &rs);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_create(dummy_engine, 0.0f, 100.0f, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_range_slider_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_range_slider_create(dummy_engine, 0.0f, 100.0f, &rs);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(rs != NULL);

  rc = md3_range_slider_get_base(NULL, &rbase);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_get_base(rs, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_get_base(rs, &rbase);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(rbase != NULL);

  rc = md3_range_slider_set_values(NULL, 20.0f, 80.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_set_values(rs, 20.0f, 80.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_range_slider_get_values(NULL, &low, &high);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_get_values(rs, NULL, &high);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_get_values(rs, &low, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_range_slider_get_values(rs, &low, &high);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(20.0f, low, "%f");
  ASSERT_EQ_FMT(80.0f, high, "%f");

  rc = md3_range_slider_destroy(rs);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_progress_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_progress *p = NULL;
  struct ui_progress_base *base = NULL;
  float pct = 0.0f;
  int is_ind = 0;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_progress_create(NULL, MD3_PROGRESS_LINEAR, &p);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_progress_create(dummy_engine, (enum md3_progress_type) - 1, &p);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_progress_create(dummy_engine, MD3_PROGRESS_TYPE_COUNT, &p);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_progress_create(dummy_engine, MD3_PROGRESS_LINEAR, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_set_determinate(NULL, 50.0f, 0.0f, 100.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_set_indeterminate(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_get_percentage(NULL, &pct);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_is_indeterminate(NULL, &is_ind);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Linear Progress */
  rc = md3_progress_create(dummy_engine, MD3_PROGRESS_LINEAR, &p);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(p != NULL);

  rc = md3_progress_set_determinate(p, 50.0f, 100.0f, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_get_percentage(p, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_is_indeterminate(p, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_get_base(p, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_progress_get_base(p, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_progress_set_determinate(p, 50.0f, 0.0f, 100.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_progress_get_percentage(p, &pct);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(0.5f, pct, "%f");

  rc = md3_progress_is_indeterminate(p, &is_ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, is_ind);

  rc = md3_progress_set_indeterminate(p);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_progress_is_indeterminate(p, &is_ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, is_ind);

  {
    struct md3_progress *p2 = NULL;
    rc = md3_progress_create(dummy_engine, MD3_PROGRESS_LINEAR, &p2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(p2 != NULL);
    rc = ui_progress_base_destroy(p2->base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    p2->base = NULL;
    rc = md3_progress_set_determinate(p2, 50.0f, 0.0f, 100.0f);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_progress_set_indeterminate(p2);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_progress_destroy(p2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_progress_destroy(p);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Circular Progress */
  rc = md3_progress_create(dummy_engine, MD3_PROGRESS_CIRCULAR, &p);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_progress_destroy(p);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Expressive Segmented Progress */
  rc = md3_progress_create(dummy_engine, MD3_PROGRESS_EXPRESSIVE_SEGMENTED, &p);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_progress_destroy(p);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

SUITE(md3_inputs_indicators_suite) {
  RUN_TEST(test_md3_checkbox_lifecycle);
  RUN_TEST(test_md3_radio_group_lifecycle);
  RUN_TEST(test_md3_switch_lifecycle);
  RUN_TEST(test_md3_text_field_lifecycle);
  RUN_TEST(test_md3_search_lifecycle);
  RUN_TEST(test_md3_slider_lifecycle);
  RUN_TEST(test_md3_progress_lifecycle);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_inputs_indicators_suite);
  GREATEST_MAIN_END();
}
