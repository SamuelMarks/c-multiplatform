/**
 * @file test_ui_cva_bridge.c
 * @brief Unit tests for `ui_control_value_accessor_to_cfc`, `ui_form_control`
 * CVA binding, custom equality/destructor bridges, parent detachment, and
 * widget CVA adapters (`ui_input_base`, `ui_checkbox_base`, `ui_toggle_base`,
 * `ui_select_base`, `ui_slider_base`).
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "greatest.h"
#include "../src/ui_form_node_internal.h"
#include "ui_checkbox_base.h"
#include "ui_input_base.h"
#include "ui_select_base.h"
#include "ui_slider_base.h"
#include "ui_toggle_base.h"
/* clang-format on */

static ui_error_t s_eq_rc = UI_ERROR_NONE;
static ui_error_t custom_ptr_eq(union ui_signal_payload a,
                                union ui_signal_payload b,
                                ui_bool_t *out_equal) {
  if (s_eq_rc != UI_ERROR_NONE) {
    return s_eq_rc;
  }
  *out_equal = (a.ptr_val == b.ptr_val) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

static ui_error_t s_dtor_rc = UI_ERROR_NONE;
static int s_dtor_calls = 0;
static ui_error_t custom_ptr_dtor(union ui_signal_payload val) {
  if (val.ptr_val) {
    s_dtor_calls += 1;
  }
  return s_dtor_rc;
}

static ui_error_t s_cva_write_rc = UI_ERROR_NONE;
static ui_int32 s_cva_last_written = -1;
static ui_error_t mock_cva_write(void *comp, union ui_signal_payload val) {
  if (comp) {
  }
  s_cva_last_written = val.int_val;
  return s_cva_write_rc;
}

static ui_error_t s_cva_reg_chg_rc = UI_ERROR_NONE;
static ui_error_t (*s_cva_on_change_cb)(union ui_signal_payload, void *) = NULL;
static void *s_cva_on_change_ud = NULL;
static ui_error_t mock_cva_reg_change(
    void *comp,
    ui_error_t (*callback)(union ui_signal_payload new_value, void *user_data),
    void *user_data) {
  if (comp) {
  }
  s_cva_on_change_cb = callback;
  s_cva_on_change_ud = user_data;
  return s_cva_reg_chg_rc;
}

static ui_error_t s_cva_reg_tch_rc = UI_ERROR_NONE;
static ui_error_t (*s_cva_on_touch_cb)(void *) = NULL;
static void *s_cva_on_touch_ud = NULL;
static ui_error_t mock_cva_reg_touch(void *comp,
                                     ui_error_t (*callback)(void *user_data),
                                     void *user_data) {
  if (comp) {
  }
  s_cva_on_touch_cb = callback;
  s_cva_on_touch_ud = user_data;
  return s_cva_reg_tch_rc;
}

static ui_error_t s_cva_set_dis_rc = UI_ERROR_NONE;
static ui_bool_t s_cva_last_disabled = UI_FALSE;
static ui_error_t mock_cva_set_disabled(void *comp, ui_bool_t disabled) {
  if (comp) {
  }
  s_cva_last_disabled = disabled;
  return s_cva_set_dis_rc;
}

static CFC_NO_DISCARD cfc_error_e raw_cfc_write_noop(void *widget,
                                                     cfc_signal_payload_u val) {
  if (widget || val.i32_val) {
  }
  return CFC_OK;
}

static CFC_NO_DISCARD cfc_error_e raw_cfc_fail_on_unbind(void *widget,
                                                         cfc_cva_change_cb cb,
                                                         void *userdata) {
  if (widget || userdata) {
  }
  if (cb == NULL) {
    return CFC_ERR_IO;
  }
  return CFC_OK;
}

TEST test_form_control_cva_and_widgets(void) {
  struct ui_arena *arena = NULL;
  ui_form_control_t *ctrl = NULL;
  struct ui_control_value_accessor cva;
  struct ui_control_value_accessor cva_null;
  struct ui_cfc_cva_bridge bridge_tmp;
  cfc_cva_t raw_cva;
  cfc_signal_payload_u raw_p;
  union ui_signal_payload val;
  ui_signal_t *val_sig = NULL;
  ui_signal_t *tch_sig = NULL;
  ui_signal_t *drt_sig = NULL;
  ui_signal_t *st_sig = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(16384, &arena));
  memset(&val, 0, sizeof(val));
  val.int_val = 42;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));

  memset(&cva, 0, sizeof(cva));
  cva.component = (void *)0x1234;
  cva.write_value = mock_cva_write;
  cva.register_on_change = mock_cva_reg_change;
  cva.register_on_touched = mock_cva_reg_touch;
  cva.set_disabled_state = mock_cva_set_disabled;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_bind_cva(NULL, &cva));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_bind_cva(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_control_value_accessor_to_cfc(NULL, UI_SIGNAL_TYPE_INT32,
                                             &bridge_tmp, &raw_cva));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_control_value_accessor_to_cfc(&cva, UI_SIGNAL_TYPE_INT32, NULL,
                                             &raw_cva));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_control_value_accessor_to_cfc(&cva, UI_SIGNAL_TYPE_INT32,
                                             &bridge_tmp, NULL));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_control_value_accessor_to_cfc(&cva, UI_SIGNAL_TYPE_INT32,
                                             &bridge_tmp, &raw_cva));
  memset(&raw_p, 0, sizeof(raw_p));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.write_value_fn(NULL, raw_p));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.register_on_change_fn(NULL, NULL, NULL));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.register_on_touched_fn(NULL, NULL, NULL));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.set_disabled_state_fn(NULL, CFC_TRUE));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, &raw_cva));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, &raw_cva));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, NULL));

  s_cva_write_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_bind_cva(ctrl, &cva));
  s_cva_write_rc = UI_ERROR_NONE;

  s_cva_reg_chg_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_bind_cva(ctrl, &cva));
  s_cva_reg_chg_rc = UI_ERROR_NONE;

  s_cva_reg_tch_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_bind_cva(ctrl, &cva));
  s_cva_reg_tch_rc = UI_ERROR_NONE;

  s_cva_last_written = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(ctrl, &cva));
  ASSERT_EQ(42, s_cva_last_written);
  ASSERT(s_cva_on_change_cb != NULL);
  ASSERT(s_cva_on_touch_cb != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, s_cva_on_change_cb(val, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, s_cva_on_touch_cb(NULL));

  val.int_val = 99;
  ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_value_signal(ctrl, &val_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(val_sig, &val));
  ASSERT_EQ(99, val.int_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_dirty_signal(ctrl, &drt_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(drt_sig, &val));
  ASSERT_EQ(UI_TRUE, val.bool_val);

  ASSERT_EQ(UI_ERROR_NONE, s_cva_on_touch_cb(s_cva_on_touch_ud));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_touched_signal(ctrl, &tch_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(tch_sig, &val));
  ASSERT_EQ(UI_TRUE, val.bool_val);

  val.int_val = 123;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(123, s_cva_last_written);

  s_cva_write_rc = UI_ERROR_UNKNOWN;
  val.int_val = 456;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_reset(ctrl));
  s_cva_write_rc = UI_ERROR_NONE;

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_disable(ctrl));
  ASSERT_EQ(UI_TRUE, s_cva_last_disabled);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_status_signal(ctrl, &st_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_DISABLED, val.int_val);

  s_cva_set_dis_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_enable(ctrl));
  s_cva_set_dis_rc = UI_ERROR_NONE;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_enable(ctrl));
  ASSERT_EQ(UI_FALSE, s_cva_last_disabled);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_reset(ctrl));
  ASSERT_EQ(42, s_cva_last_written);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(drt_sig, &val));
  ASSERT_EQ(UI_FALSE, val.bool_val);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(tch_sig, &val));
  ASSERT_EQ(UI_FALSE, val.bool_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));
  ASSERT_EQ(UI_ERROR_NONE, s_cva_on_touch_cb(s_cva_on_touch_ud));

  memset(&raw_cva, 0, sizeof(raw_cva));
  raw_cva.write_value_fn = raw_cfc_write_noop;
  raw_cva.register_on_change_fn = raw_cfc_fail_on_unbind;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, &raw_cva));
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_form_control_bind_cva(ctrl, &cva));

  memset(&cva_null, 0, sizeof(cva_null));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(ctrl, &cva_null));

  {
    ui_form_control_t *pctrl = NULL;
    ui_form_control_t *snull = NULL;
    ui_form_control_t *arr_ctrl = NULL;
    ui_form_array_t *parr = NULL;
    ui_form_node_t cnode;
    ui_bool_t is_str = UI_FALSE;
    int obj1 = 1;
    int obj2 = 2;
    int obj3 = 3;

    ASSERT_EQ(UI_ERROR_NONE,
              ui_form_control_create_string(
                  arena, NULL, UI_SIGNAL_MODE_SINGLE_THREADED, &snull));
    ASSERT_EQ(UI_ERROR_NONE, _ui_form_control_is_string(snull, &is_str));
    ASSERT_EQ(UI_TRUE, is_str);
    memset(&val, 0, sizeof(val));
    val.ptr_val = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(snull, val));
    val.ptr_val = (void *)(size_t) "non_null_str";
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(snull, val));

    s_eq_rc = UI_ERROR_NONE;
    s_dtor_rc = UI_ERROR_NONE;
    s_dtor_calls = 0;
    memset(&val, 0, sizeof(val));
    val.ptr_val = &obj1;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_form_control_create(arena, val, UI_SIGNAL_TYPE_POINTER,
                                     custom_ptr_eq, custom_ptr_dtor,
                                     UI_SIGNAL_MODE_SINGLE_THREADED, &pctrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(pctrl, val));
    val.ptr_val = &obj2;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(pctrl, val));
    val.ptr_val = &obj3;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(pctrl, val));
    ASSERT_EQ(1, s_dtor_calls);

    s_eq_rc = UI_ERROR_UNKNOWN;
    ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_set_value(pctrl, val));
    s_eq_rc = UI_ERROR_NONE;

    s_dtor_rc = UI_ERROR_IO_FAILED;
    val.ptr_val = &obj2;
    ASSERT_EQ(UI_ERROR_IO_FAILED, ui_form_control_set_value(pctrl, val));
    s_dtor_rc = UI_ERROR_NONE;

    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(pctrl, &cva));
    ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));
    val.ptr_val = &obj3;
    ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));

    s_dtor_rc = UI_ERROR_PARSE_FAILED;
    ASSERT_EQ(UI_ERROR_PARSE_FAILED, ui_form_control_destroy(pctrl));
    s_dtor_rc = UI_ERROR_NONE;

    ASSERT_EQ(UI_ERROR_NONE, ui_form_array_create(
                                 arena, UI_SIGNAL_MODE_SINGLE_THREADED, &parr));
    val.int_val = 7;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &arr_ctrl));
    memset(&cnode, 0, sizeof(cnode));
    cnode.type = UI_FORM_NODE_CONTROL;
    cnode.node.control = arr_ctrl;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(parr, cnode));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(arr_ctrl));
    {
      ui_form_group_t *pgrp = NULL;
      ui_form_control_t *grp_ctrl = NULL;
      ASSERT_EQ(
          UI_ERROR_NONE,
          ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &pgrp));
      val.int_val = 8;
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                   arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &grp_ctrl));
      ASSERT_EQ(UI_ERROR_NONE,
                ui_form_group_add_control(pgrp, "child_key", grp_ctrl));
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(grp_ctrl));
    }
  }

  {
    struct ui_input_base *inp = NULL;
    struct ui_checkbox_base *chk = NULL;
    struct ui_toggle_base *tog = NULL;
    struct ui_select_base *sel = NULL;
    struct ui_slider_base *sld = NULL;
    struct ui_control_value_accessor wcva;
    ui_form_control_t *s_ctrl = NULL;
    ui_form_control_t *chk_ctrl = NULL;
    ui_form_control_t *tog_ctrl = NULL;
    ui_form_control_t *sel_ctrl = NULL;
    ui_form_control_t *sld_ctrl = NULL;
    const char *txt = NULL;
    float fval = 0.0f;

    ASSERT_EQ(UI_ERROR_NONE, ui_input_base_create(&inp));
    ASSERT_EQ(UI_ERROR_NONE, ui_input_base_get_cva(inp, &wcva));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_form_control_create_string(
                  arena, "hello", UI_SIGNAL_MODE_SINGLE_THREADED, &s_ctrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(s_ctrl, &wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_input_base_get_text(inp, &txt));
    ASSERT_STR_EQ("hello", txt);

    ASSERT_EQ(UI_ERROR_NONE, ui_checkbox_base_create(&chk));
    memset(&wcva, 0, sizeof(wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_checkbox_base_get_cva(chk, &wcva));
    memset(&val, 0, sizeof(val));
    val.int_val = (ui_int32)UI_CHECKBOX_STATE_UNCHECKED;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &chk_ctrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(chk_ctrl, &wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_checkbox_base_toggle(chk));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_form_control_get_value_signal(chk_ctrl, &val_sig));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(val_sig, &val));
    ASSERT_EQ((ui_int32)UI_CHECKBOX_STATE_CHECKED, val.int_val);

    ASSERT_EQ(UI_ERROR_NONE,
              ui_toggle_base_create(UI_TOGGLE_TYPE_CHECKBOX, &tog));
    memset(&wcva, 0, sizeof(wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_toggle_base_get_cva(tog, &wcva));
    memset(&val, 0, sizeof(val));
    val.bool_val = UI_TRUE;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &tog_ctrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(tog_ctrl, &wcva));
    val.bool_val = UI_FALSE;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(tog_ctrl, val));

    ASSERT_EQ(UI_ERROR_NONE, ui_select_base_create(&sel));
    memset(&wcva, 0, sizeof(wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_select_base_get_cva(sel, &wcva));
    memset(&val, 0, sizeof(val));
    val.ptr_val = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &sel_ctrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(sel_ctrl, &wcva));

    memset(&wcva, 0, sizeof(wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_slider_base_create(&sld, &wcva));
    memset(&val, 0, sizeof(val));
    val.float_val = 0.75f;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_FLOAT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &sld_ctrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(sld_ctrl, &wcva));
    ASSERT_EQ(UI_ERROR_NONE, ui_slider_base_get_value(sld, &fval));
    ASSERT_IN_RANGE(0.75f, fval, 0.01f);

    ASSERT_EQ(UI_ERROR_NONE, ui_slider_base_destroy(sld));
    ASSERT_EQ(UI_ERROR_NONE, ui_select_base_destroy(sel));
    ASSERT_EQ(UI_ERROR_NONE, ui_toggle_base_destroy(tog));
    ASSERT_EQ(UI_ERROR_NONE, ui_checkbox_base_destroy(chk));
    ASSERT_EQ(UI_ERROR_NONE, ui_input_base_destroy(inp));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

SUITE(ui_cva_bridge_suite) { RUN_TEST(test_form_control_cva_and_widgets); }

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_cva_bridge_suite);
  GREATEST_MAIN_END();
}
