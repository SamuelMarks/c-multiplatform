/**
 * @file test_ui_form_control.c
 * @brief Unit tests for `ui_form_control` keystroke debounce, synchronous and
 * ticketed asynchronous validation, NULL guards, and OOM coverage.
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
#include "ui_form_validators.h"
#include "ui_reactor.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
extern int g_malloc_called;
#endif

static void test_sleep_us(unsigned long usec) {
#if defined(_WIN32)
  Sleep((usec == 0UL) ? 0UL : ((usec + 999UL) / 1000UL));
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

struct pool_gate_ctx {
  ui_atomic_t release_gate;
  ui_atomic_t entered;
};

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
static ui_error_t pool_barrier_task(void *user_data) {
  struct pool_gate_ctx *ctx = (struct pool_gate_ctx *)user_data;
  return ui_atomic_store(&ctx->entered, 1);
}

static ui_error_t drain_pool_barrier(struct ui_thread_pool *pool) {
  struct pool_gate_ctx bctx;
  long done_val = 0;
  int spin;
  ui_error_t rc;

  memset(&bctx, 0, sizeof(bctx));
  rc = ui_thread_pool_schedule(pool, pool_barrier_task, &bctx);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  for (spin = 0; spin < 30000; ++spin) {
    rc = ui_thread_pool_tick(pool);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_atomic_load(&bctx.entered, &done_val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (done_val != 0) {
      return UI_ERROR_NONE;
    }
    test_sleep_us(1000);
  }
  return (done_val != 0) ? UI_ERROR_NONE : UI_ERROR_UNKNOWN;
}
#endif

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

  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create_string(
                arena, "bad_email", UI_SIGNAL_MODE_SINGLE_THREADED, &str_ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_add_cfc_validator(str_ctrl, cfc_validator_email,
                                              (void *)"Must be valid email"));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_error(str_ctrl, &err_msg));
  ASSERT(err_msg != NULL);
  ASSERT_STR_EQ("Must be valid email", err_msg);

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

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_complete_async_validation(
                               ctrl, g_captured_tickets[0], UI_FALSE, "Stale"));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_PENDING, val.int_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_complete_async_validation(
                               ctrl, g_captured_tickets[1], UI_TRUE, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
  ASSERT_EQ((ui_int32)UI_FORM_STATUS_VALID, val.int_val);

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
    for (k = 0; k < 5; ++k) {
      ASSERT_EQ(UI_ERROR_NONE,
                ui_form_control_add_async_validator(
                    actrl, async_gt_20_validator, NULL, pool, reactor));
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_status_signal(actrl, &st_sig));
    for (iter = 0; iter < 30000; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
      ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
      if (val.int_val != (ui_int32)UI_FORM_STATUS_PENDING) {
        break;
      }
      test_sleep_us(1000);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
    ASSERT_EQ((ui_int32)UI_FORM_STATUS_VALID, val.int_val);

    val.int_val = 15;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(actrl, val));
    for (iter = 0; iter < 30000; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
      ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
      if (val.int_val != (ui_int32)UI_FORM_STATUS_PENDING) {
        break;
      }
      test_sleep_us(1000);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
    ASSERT_EQ((ui_int32)UI_FORM_STATUS_INVALID, val.int_val);

    val.int_val = 30;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(actrl, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_add_async_validator(
                                 actrl, async_err_validator, NULL, pool, NULL));
    for (iter = 0; iter < 30000; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
      if (val.int_val != (ui_int32)UI_FORM_STATUS_PENDING) {
        break;
      }
      test_sleep_us(1000);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(st_sig, &val));
    ASSERT_EQ((ui_int32)UI_FORM_STATUS_INVALID, val.int_val);

    memset(&gate, 0, sizeof(gate));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_thread_pool_schedule(pool, pool_blocker_task, &gate));
#ifndef UI_SINGLE_THREADED
    for (iter = 0; iter < 30000; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_atomic_load(&gate.entered, &entered));
      if (entered != 0) {
        break;
      }
      test_sleep_us(1000);
    }
    ASSERT(entered != 0);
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
#ifdef UI_TEST_MOCK_ALLOC
    ASSERT_EQ(UI_ERROR_NONE, drain_pool_barrier(pool));
    ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
#else
    for (iter = 0; iter < 50; ++iter) {
      ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_tick(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 2));
      test_sleep_us(1000);
    }
#endif

#ifdef UI_TEST_MOCK_ALLOC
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
      ASSERT_EQ(UI_ERROR_NONE, drain_pool_barrier(pool));
      memset(&gate, 0, sizeof(gate));
      entered = 0;
      ASSERT_EQ(UI_ERROR_NONE,
                ui_thread_pool_schedule(pool, pool_blocker_task, &gate));
#ifndef UI_SINGLE_THREADED
      for (iter = 0; iter < 30000; ++iter) {
        ASSERT_EQ(UI_ERROR_NONE, ui_atomic_load(&gate.entered, &entered));
        if (entered != 0) {
          break;
        }
        test_sleep_us(1000);
      }
      ASSERT(entered != 0);
#endif
      val.int_val = 60;
      g_malloc_fail_countdown = k;
      async_oom_rc = ui_form_control_set_value(oactrl, val);
      g_malloc_fail_countdown = -1;
      ASSERT_EQ(UI_ERROR_NONE, ui_atomic_store(&gate.release_gate, 1));
      ASSERT_EQ(UI_ERROR_NONE, drain_pool_barrier(pool));
      ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(oactrl));
      if (async_oom_rc == UI_ERROR_NONE) {
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, async_oom_rc);
    }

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
      for (iter = 0; iter < 30000; ++iter) {
        ASSERT_EQ(UI_ERROR_NONE, ui_atomic_load(&gate.entered, &entered));
        if (entered != 0) {
          break;
        }
        test_sleep_us(1000);
      }
      ASSERT(entered != 0);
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
      for (iter = 0; iter < 30000; ++iter) {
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
      for (iter = 0; iter < 30000; ++iter) {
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

      g_malloc_fail_countdown = 2;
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
  RUN_TEST(test_form_control_debounce_sync_and_async_tickets);
  RUN_TEST(test_form_control_null_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_control_suite);
  GREATEST_MAIN_END();
}
