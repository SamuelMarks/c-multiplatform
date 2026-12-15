/**
 * @file test_ui_form_control.c
 * @brief Unit tests for `ui_form_control` and
 * `ui_control_value_accessor_to_cfc`
 * (`cfc_cva_t`, keystroke debounce, ticketed async validation, custom
 * equality/destructor bridges, parent detachment, and OOM coverage).
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
__declspec(dllimport) void __stdcall Sleep(unsigned long dwMilliseconds);
#elif !defined(__EMSCRIPTEN__)
#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>
#endif
#include "greatest.h"
#include "../src/ui_form_node_internal.h"
#include "ui_atomic.h"
#include "ui_checkbox_base.h"
#include "ui_form_validators.h"
#include "ui_input_base.h"
#include "ui_reactor.h"
#include "ui_select_base.h"
#include "ui_slider_base.h"
#include "ui_toggle_base.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
extern int g_malloc_called;
#endif

static void test_sleep_us(unsigned long usec) {
#if defined(_WIN32)
  Sleep(usec / 1000UL);
#elif defined(__EMSCRIPTEN__)
  if (usec) {
  }
#else
  struct timeval tv;
  tv.tv_sec = (long)(usec / 1000000UL);
  tv.tv_usec = (long)(usec % 1000000UL);
  if (select(0, NULL, NULL, NULL, &tv) < 0) {
  }
#endif
}

static ui_error_t gt_10_validator(struct ui_form_control *control,
                                  union ui_signal_payload value,
                                  void *user_data, ui_bool_t *out_is_valid) {
  struct ui_form_control *unused_c = control;
  void *unused_u = user_data;
  control = unused_c;
  user_data = unused_u;
  *out_is_valid = (value.int_val > 10) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

static ui_error_t failing_cb_validator(struct ui_form_control *control,
                                       union ui_signal_payload value,
                                       void *user_data,
                                       ui_bool_t *out_is_valid) {
  struct ui_form_control *unused_c = control;
  void *unused_u = user_data;
  control = unused_c;
  user_data = unused_u;
  *out_is_valid = UI_TRUE;
  return (value.int_val == 999) ? UI_ERROR_UNKNOWN : UI_ERROR_NONE;
}

static ui_error_t async_gt_20_validator(struct ui_form_control *control,
                                        union ui_signal_payload value,
                                        void *user_data,
                                        ui_bool_t *out_is_valid) {
  struct ui_form_control *unused_c = control;
  void *unused_u = user_data;
  control = unused_c;
  user_data = unused_u;
  *out_is_valid = (value.int_val > 20) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

static ui_error_t async_err_validator(struct ui_form_control *control,
                                      union ui_signal_payload value,
                                      void *user_data,
                                      ui_bool_t *out_is_valid) {
  struct ui_form_control *unused_c = control;
  void *unused_u = user_data;
  control = unused_c;
  user_data = unused_u;
  if (value.int_val) {
  }
  *out_is_valid = UI_TRUE;
  return UI_ERROR_OUT_OF_MEMORY;
}

static uint64_t g_captured_tickets[4];
static size_t g_captured_ticket_count = 0;

static CFC_NO_DISCARD cfc_error_e capture_ticket_async_validator(
    cfc_form_control_t *ctrl, cfc_signal_payload_u value, uint64_t ticket_id,
    void *userdata) {
  cfc_form_control_t *unused_c = ctrl;
  void *unused_u = userdata;
  ctrl = unused_c;
  userdata = unused_u;
  if (value.i32_val) {
  }
  if (g_captured_ticket_count < 4u) {
    g_captured_tickets[g_captured_ticket_count++] = ticket_id;
  }
  return CFC_OK;
}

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

struct pool_gate_ctx {
  ui_atomic_t release_gate;
  ui_atomic_t entered;
};

/**
 * @brief Blocks a worker thread until release_gate becomes non-zero.
 * @param[in,out] user_data Pointer to struct pool_gate_ctx.
 * @return UI_ERROR_NONE on success, or atomic operation error.
 */
static ui_error_t pool_blocker_task(void *user_data) {
  struct pool_gate_ctx *ctx = (struct pool_gate_ctx *)user_data;
  long open = 0;
  ui_error_t rc;

  rc = ui_atomic_store(&ctx->entered, 1);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  while (open == 0) {
    rc = ui_atomic_load(&ctx->release_gate, &open);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (open == 0) {
      test_sleep_us(500);
    }
  }
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Marks barrier_ctx->entered = 1 after prior queued tasks finish.
 * @param[in,out] user_data Pointer to struct pool_gate_ctx.
 * @return UI_ERROR_NONE on success, or atomic store error.
 */
static ui_error_t pool_barrier_task(void *user_data) {
  struct pool_gate_ctx *ctx = (struct pool_gate_ctx *)user_data;
  return ui_atomic_store(&ctx->entered, 1);
}
#endif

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

  /* Direct adapter NULL-widget & repeat registration guard checks */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_control_value_accessor_to_cfc(&cva, UI_SIGNAL_TYPE_INT32,
                                             &bridge_tmp, &raw_cva));
  memset(&raw_p, 0, sizeof(raw_p));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.write_value_fn(NULL, raw_p));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.register_on_change_fn(NULL, NULL, NULL));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.register_on_touched_fn(NULL, NULL, NULL));
  ASSERT_EQ(CFC_ERR_INVAL, raw_cva.set_disabled_state_fn(NULL, CFC_TRUE));
  /* Second non-NULL registration when already registered on widget */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, &raw_cva));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, &raw_cva));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, NULL));

  /* Error propagation from CVA hooks */
  s_cva_write_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_bind_cva(ctrl, &cva));
  s_cva_write_rc = UI_ERROR_NONE;

  s_cva_reg_chg_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_bind_cva(ctrl, &cva));
  s_cva_reg_chg_rc = UI_ERROR_NONE;

  s_cva_reg_tch_rc = UI_ERROR_UNKNOWN;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_bind_cva(ctrl, &cva));
  s_cva_reg_tch_rc = UI_ERROR_NONE;

  /* Successful bind */
  s_cva_last_written = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(ctrl, &cva));
  ASSERT_EQ(42, s_cva_last_written);
  ASSERT(s_cva_on_change_cb != NULL);
  ASSERT(s_cva_on_touch_cb != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, s_cva_on_change_cb(val, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, s_cva_on_touch_cb(NULL));

  /* View -> Model propagation */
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

  /* Model -> View propagation & error handling */
  val.int_val = 123;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(123, s_cva_last_written);

  s_cva_write_rc = UI_ERROR_UNKNOWN;
  val.int_val = 456;
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_reset(ctrl));
  s_cva_write_rc = UI_ERROR_NONE;

  /* Disable / Enable propagation */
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

  /* Reset restores initial value 42 & clears dirty/touched */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_reset(ctrl));
  ASSERT_EQ(42, s_cva_last_written);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(drt_sig, &val));
  ASSERT_EQ(UI_FALSE, val.bool_val);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(tch_sig, &val));
  ASSERT_EQ(UI_FALSE, val.bool_val);

  /* Unbind clears cfc_change_cb / cfc_touch_cb; late widget callbacks no-op */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));
  ASSERT_EQ(UI_ERROR_NONE, s_cva_on_touch_cb(s_cva_on_touch_ud));

  /* Unbind error propagation inside ui_form_control_bind_cva */
  memset(&raw_cva, 0, sizeof(raw_cva));
  raw_cva.write_value_fn = raw_cfc_write_noop;
  raw_cva.register_on_change_fn = raw_cfc_fail_on_unbind;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cfc_cva(ctrl, &raw_cva));
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_form_control_bind_cva(ctrl, &cva));

  /* Null-callback CVA */
  memset(&cva_null, 0, sizeof(cva_null));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(ctrl, &cva_null));

  /* Custom equality_fn, destructor_fn, string NULL init, and parent detach */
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
    /* Equal value -> eq == UI_TRUE */
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(pctrl, val));
    /* Distinct value -> eq == UI_FALSE; replacing again invokes dtor on obj2 */
    val.ptr_val = &obj2;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(pctrl, val));
    val.ptr_val = &obj3;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(pctrl, val));
    ASSERT_EQ(1, s_dtor_calls);

    /* Equality error & destructor error propagation */
    s_eq_rc = UI_ERROR_UNKNOWN;
    ASSERT_EQ(UI_ERROR_UNKNOWN, ui_form_control_set_value(pctrl, val));
    s_eq_rc = UI_ERROR_NONE;

    s_dtor_rc = UI_ERROR_IO_FAILED;
    val.ptr_val = &obj2;
    ASSERT_EQ(UI_ERROR_IO_FAILED, ui_form_control_set_value(pctrl, val));
    s_dtor_rc = UI_ERROR_NONE;

    /* Trigger CVA widget on_change when g_active_ui_fc == NULL to cover
     * fallback branches in ui_fc_equality_bridge & ui_fc_destructor_bridge */
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_bind_cva(pctrl, &cva));
    ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));
    val.ptr_val = &obj3;
    ASSERT_EQ(UI_ERROR_NONE, s_cva_on_change_cb(val, s_cva_on_change_ud));

    s_dtor_rc = UI_ERROR_PARSE_FAILED;
    ASSERT_EQ(UI_ERROR_PARSE_FAILED, ui_form_control_destroy(pctrl));
    s_dtor_rc = UI_ERROR_NONE;

    /* Detach control from parent array and parent group on destroy */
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

  /* Real UI widgets (`ui_input_base`, `ui_checkbox_base`, `ui_toggle_base`,
   * `ui_select_base`, `ui_slider_base`) bridged onto `cfc_cva_t` */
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

TEST test_form_control_debounce_sync_and_async_tickets(void) {
  struct ui_arena *arena = NULL;
  ui_form_control_t *ctrl = NULL;
  ui_form_control_t *str_ctrl = NULL;
  ui_signal_t *st_sig = NULL;
  ui_signal_t *err_sig = NULL;
  union ui_signal_payload val;
  enum ui_form_status st_out = UI_FORM_STATUS_INVALID;
  const char *err_msg = NULL;
  ui_uint32 deb_ms = 0;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(16384, &arena));
  memset(&val, 0, sizeof(val));
  val.int_val = 5;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));

  /* Sync validator + debounce_ms + tick + mark_as_touched/pristine + validate
   */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_mark_as_touched(ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_mark_as_pristine(ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_add_validator(ctrl, gt_10_validator, NULL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_add_validator(ctrl, failing_cb_validator, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_status_signal(ctrl, &st_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_errors_signal(ctrl, &err_sig));

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_INVALID, val.int_val);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(err_sig, &val));
  ASSERT(val.ptr_val != NULL);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_debounce_ms(ctrl, 300));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_debounce_ms(ctrl, &deb_ms));
  ASSERT_EQ(300u, deb_ms);

  val.int_val = 25;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_PENDING, val.int_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_tick(ctrl, 150));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_PENDING, val.int_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_tick(ctrl, 150));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_VALID, val.int_val);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(err_sig, &val));
  ASSERT(val.ptr_val == NULL);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_validate(ctrl, &st_out));
  ASSERT_EQ(UI_FORM_STATUS_VALID, st_out);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_validate(ctrl, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_debounce_ms(ctrl, 0));
  val.int_val = 999;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_patch_value(ctrl, val));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_INVALID, val.int_val);

  /* Rich cfc validator error message on string control */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create_string(
                arena, "bad_email", UI_SIGNAL_MODE_SINGLE_THREADED, &str_ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_add_cfc_validator(str_ctrl, cfc_validator_email,
                                              (void *)"Must be valid email"));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_error(str_ctrl, &err_msg));
  ASSERT(err_msg != NULL);
  ASSERT_STR_EQ("Must be valid email", err_msg);

  /* Ticketed async validation staleness protection */
  g_captured_ticket_count = 0;
  val.int_val = 50;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_ticketed_async_validator(
                               ctrl, capture_ticket_async_validator, NULL));
  val.int_val = 51;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrl, val));
  val.int_val = 52;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrl, val));
  ASSERT_EQ(2u, g_captured_ticket_count);

  /* Stale ticket 0 failure MUST be ignored while ticket 1 remains PENDING */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_complete_async_validation(
                               ctrl, g_captured_tickets[0], UI_FALSE, "Stale"));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_PENDING, val.int_val);

  /* Active ticket 1 succeeds -> VALID */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_complete_async_validation(
                               ctrl, g_captured_tickets[1], UI_TRUE, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_VALID, val.int_val);

  /* Thread-pool + reactor async validator, capacity growth, false outcome,
   * destroyed-while-in-flight, and reactor schedule OOM */
  {
    struct ui_thread_pool *pool = NULL;
    struct ui_reactor *reactor = NULL;
    ui_form_control_t *actrl = NULL;
    ui_form_control_t *dead_actrl = NULL;
    struct pool_gate_ctx gate;
    long entered = 0;
    int iter;
    int k;

    ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_create(1, &pool));
    ASSERT_EQ(UI_ERROR_NONE, ui_reactor_create(&reactor));
    val.int_val = 30;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &actrl));
    /* Register 5 async validators to trigger capacity 0 -> 4 -> 8 */
    for (k = 0; k < 5; ++k) {
      ASSERT_EQ(UI_ERROR_NONE,
                ui_form_control_add_async_validator(
                    actrl, async_gt_20_validator, NULL, pool, reactor));
    }
    for (iter = 0; iter < 50; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 2));
      test_sleep_us(1000);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_status_signal(actrl, &st_sig));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
    ASSERT_EQ((ui_int32)UI_FORM_STATUS_VALID, val.int_val);

    /* Async validator returning UI_FALSE (one_ok == UI_FALSE) */
    val.int_val = 15;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(actrl, val));
    for (iter = 0; iter < 50; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 2));
      test_sleep_us(1000);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
    ASSERT_EQ((ui_int32)UI_FORM_STATUS_INVALID, val.int_val);

    /* Async validator returning an error without reactor (inline complete) */
    val.int_val = 30;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(actrl, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_add_async_validator(
                                 actrl, async_err_validator, NULL, pool, NULL));
    for (iter = 0; iter < 50; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      test_sleep_us(1000);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
    ASSERT_EQ((ui_int32)UI_FORM_STATUS_INVALID, val.int_val);

    /* Gate the 1-thread pool to deterministically test:
     * 1) control destroyed BEFORE worker executes (`is_alive == 0` in worker &
     *    complete_cb), and
     * 2) OOM on `ui_reactor_schedule` inside worker */
    memset(&gate, 0, sizeof(gate));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_thread_pool_schedule(pool, pool_blocker_task, &gate));
#ifndef UI_SINGLE_THREADED
    for (iter = 0; iter < 100; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_atomic_load(&gate.entered, &entered));
      if (entered != 0) {
        break;
      }
      test_sleep_us(1000);
    }
#else
    if (entered) {
    }
#endif

    val.int_val = 40;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &dead_actrl));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_form_control_add_async_validator(
                  dead_actrl, async_gt_20_validator, NULL, pool, reactor));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(dead_actrl));
    ASSERT_EQ(UI_ERROR_NONE, ui_atomic_store(&gate.release_gate, 1));
    for (iter = 0; iter < 50; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 2));
      test_sleep_us(1000);
    }

#ifdef UI_TEST_MOCK_ALLOC
    /* OOM inside ui_fc_cfc_async_bridge (task malloc, snap malloc, pool
     * schedule) using a fresh control per countdown step */
    for (k = 0; k < 12; ++k) {
      ui_form_control_t *oactrl = NULL;
      ui_error_t async_oom_rc;
      val.int_val = 50;
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                   arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &oactrl));
      ASSERT_EQ(UI_ERROR_NONE,
                ui_form_control_add_async_validator(
                    oactrl, async_gt_20_validator, NULL, pool, NULL));
      for (iter = 0; iter < 30; ++iter) {
        ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
        test_sleep_us(500);
      }
      val.int_val = 60;
      g_malloc_fail_countdown = k;
      async_oom_rc = ui_form_control_set_value(oactrl, val);
      g_malloc_fail_countdown = -1;
      for (iter = 0; iter < 30; ++iter) {
        ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
        test_sleep_us(500);
      }
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(oactrl));
      if (async_oom_rc == UI_ERROR_NONE) {
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, async_oom_rc);
    }

    /* OOM on ui_reactor_schedule inside background worker */
    {
      ui_form_control_t *ractrl = NULL;
      struct pool_gate_ctx barrier_ctx;
      long done_val = 0;
      int before_mallocs;
      ui_error_t tick_rc;
      memset(&gate, 0, sizeof(gate));
      memset(&barrier_ctx, 0, sizeof(barrier_ctx));
      entered = 0;
      ASSERT_EQ(UI_ERROR_NONE,
                ui_thread_pool_schedule(pool, pool_blocker_task, &gate));
#ifndef UI_SINGLE_THREADED
      for (iter = 0; iter < 100; ++iter) {
        ASSERT_EQ(UI_ERROR_NONE, ui_atomic_load(&gate.entered, &entered));
        if (entered != 0) {
          break;
        }
        test_sleep_us(1000);
      }
#endif
      val.int_val = 45;
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                   arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &ractrl));
      ASSERT_EQ(UI_ERROR_NONE,
                ui_form_control_add_async_validator(
                    ractrl, async_gt_20_validator, NULL, pool, reactor));
      before_mallocs = g_malloc_called;
      g_malloc_fail_countdown = 0;
      ASSERT_EQ(UI_ERROR_NONE, ui_atomic_store(&gate.release_gate, 1));
      for (iter = 0; iter < 500; ++iter) {
        tick_rc = ui_thread_pool_tick(pool);
        ASSERT(tick_rc == UI_ERROR_NONE || tick_rc == UI_ERROR_OUT_OF_MEMORY);
        if (g_malloc_called > before_mallocs) {
          break;
        }
        test_sleep_us(1000);
      }
      g_malloc_fail_countdown = -1;
      ASSERT_EQ(UI_ERROR_NONE,
                ui_thread_pool_schedule(pool, pool_barrier_task, &barrier_ctx));
      for (iter = 0; iter < 500; ++iter) {
        ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
        ASSERT_EQ(UI_ERROR_NONE,
                  ui_atomic_load(&barrier_ctx.entered, &done_val));
        if (done_val != 0) {
          break;
        }
        test_sleep_us(1000);
      }
      ASSERT(done_val != 0);
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(ractrl));
    }
#endif

    ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_destroy(pool));
    ASSERT_EQ(UI_ERROR_NONE, ui_reactor_destroy(reactor));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(actrl));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

TEST test_form_control_null_and_oom(void) {
  struct ui_arena *arena = NULL;
  ui_form_control_t *ctrl = NULL;
  ui_form_control_t *dead_ctrl = NULL;
  struct ui_thread_pool *pool = NULL;
  struct ui_control_value_accessor cva;
  ui_signal_t *sig = NULL;
  cfc_form_control_t *cfc_ctrl = NULL;
  const char *err_msg = NULL;
  enum ui_form_status st = UI_FORM_STATUS_VALID;
  ui_uint32 ms = 0;
  ui_bool_t is_str = UI_FALSE;
  union ui_signal_payload val;
#ifdef UI_TEST_MOCK_ALLOC
  int i;
#endif

  memset(&val, 0, sizeof(val));
  memset(&cva, 0, sizeof(cva));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &dead_ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(dead_ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_create(1, &pool));

  /* Exhaustive NULL and destroyed-handle checks */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_destroy(NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_set_value(NULL, val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_set_value(dead_ctrl, val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_patch_value(NULL, val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_reset(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_reset(dead_ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_mark_as_touched(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_mark_as_pristine(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_disable(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_enable(NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_value_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_value_signal(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_status_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_status_signal(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_touched_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_touched_signal(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_dirty_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_dirty_signal(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_errors_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_errors_signal(ctrl, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_set_error(NULL, "e"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_error(NULL, &err_msg));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_get_error(ctrl, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_validator(NULL, gt_10_validator, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_validator(dead_ctrl, gt_10_validator, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_validator(ctrl, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_cfc_validator(NULL, cfc_validator_email, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_cfc_validator(ctrl, NULL, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_async_validator(NULL, async_gt_20_validator,
                                                NULL, pool, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_async_validator(
                dead_ctrl, async_gt_20_validator, NULL, pool, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_async_validator(ctrl, NULL, NULL, pool, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_add_async_validator(ctrl, async_gt_20_validator,
                                                NULL, NULL, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_set_ticketed_async_validator(NULL, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_complete_async_validation(NULL, 1u, UI_TRUE, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_validate(NULL, &st));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_set_debounce_ms(NULL, 100u));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_debounce_ms(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_debounce_ms(NULL, &ms));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_tick(NULL, 50u));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_bind_cva(dead_ctrl, &cva));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_bind_cfc_cva(NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_cfc(NULL, &cfc_ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_control_get_cfc(dead_ctrl, &cfc_ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_control_get_cfc(ctrl, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_control_is_string(NULL, &is_str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, _ui_form_control_is_string(ctrl, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_control_set_parent(NULL, NULL, NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_control_set_parent(ctrl, NULL, "k1", NULL));
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_control_set_parent(ctrl, NULL, "k2", NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));

#ifdef UI_TEST_MOCK_ALLOC
  /* Full OOM sweep across default graph + ui_form_control_create */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  for (i = 0; i < 45; ++i) {
    ui_error_t rc;
    arena = NULL;
    ctrl = NULL;
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(24, &arena));

    g_malloc_fail_countdown = i;
    rc = ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      g_malloc_fail_countdown = 0;
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
                ui_form_control_set_error(ctrl, "oom error message"));
      g_malloc_fail_countdown = -1;

      g_malloc_fail_countdown = 0;
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
                ui_form_control_add_validator(ctrl, gt_10_validator, NULL));
      g_malloc_fail_countdown = -1;

      /* OOM on async_shared malloc & arena async_validators array alloc */
      g_malloc_fail_countdown = 0;
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
                ui_form_control_add_async_validator(ctrl, async_gt_20_validator,
                                                    NULL, pool, NULL));
      g_malloc_fail_countdown = -1;

      g_malloc_fail_countdown = 1;
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
                ui_form_control_add_async_validator(ctrl, async_gt_20_validator,
                                                    NULL, pool, NULL));
      g_malloc_fail_countdown = -1;

      ASSERT_EQ(UI_ERROR_NONE,
                _ui_form_control_set_parent(ctrl, NULL, "prev_key", NULL));
      g_malloc_fail_countdown = 0;
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
                _ui_form_control_set_parent(ctrl, NULL, "oom_key", NULL));
      g_malloc_fail_countdown = -1;

      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(ctrl));
      ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  }
  g_malloc_fail_countdown = -1;
#endif

  ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_destroy(pool));
  PASS();
}

SUITE(ui_form_control_suite) {
  RUN_TEST(test_form_control_cva_and_widgets);
  RUN_TEST(test_form_control_debounce_sync_and_async_tickets);
  RUN_TEST(test_form_control_null_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_control_suite);
  GREATEST_MAIN_END();
}
