/**
 * @file test_ui_tick_engine.c
 * @brief Exhaustive greatest.h unit tests for ui_tick_engine and its
 * cfc_ui_dispatcher_t adapter.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include "greatest.h"
#include "../include/ui_tick_engine.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static ui_error_t test_callback(void *user_data) {
  int *val = (int *)user_data;
  (*val)++;
  return UI_ERROR_NONE;
}

static ui_error_t test_callback_fail(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_UNKNOWN;
}

static ui_error_t test_callback_fail_other(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_OUT_OF_MEMORY;
}

static ui_error_t dirty_ok_cb(void *user_data) {
  int *count = (int *)user_data;
  *count += 1;
  return UI_ERROR_NONE;
}

static ui_error_t dirty_fail_cb(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_SYNC_FAILED;
}

static CFC_NO_DISCARD cfc_error_e cfc_tick_task_ok(void *task_arg) {
  int *val = (int *)task_arg;
  *val += 11;
  return CFC_OK;
}

static CFC_NO_DISCARD cfc_error_e cfc_tick_task_fail(void *task_arg) {
  void *unused_arg = task_arg;
  task_arg = unused_arg;
  return CFC_ERR_VALIDATION;
}

TEST test_tick_engine_core_and_oom(void) {
  struct ui_tick_engine *engine = NULL;
  ui_error_t rc;
  int val1 = 0;
  int val2 = 0;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_tick_engine_create(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_tick_engine_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_tick_engine_schedule(NULL, test_callback, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_tick_engine_tick(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_tick_engine_set_dirty_callback(NULL, dirty_ok_cb, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_tick_engine_as_cfc_dispatcher(NULL, NULL));

  g_malloc_fail_countdown = 0;
  rc = ui_tick_engine_create(&engine);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_EQ(NULL, engine);

  rc = ui_tick_engine_create(&engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(engine != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_tick_engine_schedule(engine, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_tick_engine_as_cfc_dispatcher(engine, NULL));

  g_malloc_fail_countdown = 0;
  rc = ui_tick_engine_schedule(engine, test_callback, &val1);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  rc = ui_tick_engine_schedule(engine, test_callback, &val1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_tick_engine_schedule(engine, test_callback, &val2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, val1);
  ASSERT_EQ(1, val2);

  /* Queue cleared after tick */
  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, val1);

  /* First error wins across multiple failing callbacks */
  rc = ui_tick_engine_schedule(engine, test_callback_fail, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_tick_engine_schedule(engine, test_callback_fail_other, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Destroy with pending queued tasks */
  rc = ui_tick_engine_schedule(engine, test_callback, &val1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_tick_engine_schedule(engine, test_callback, &val2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_tick_engine_destroy(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_tick_engine_cfc_dispatcher_and_dirty_hook(void) {
  struct ui_tick_engine *engine = NULL;
  cfc_ui_dispatcher_t disp;
  ui_error_t rc;
  cfc_error_e cfc_rc;
  int dirty_count = 0;
  int sum = 0;

  rc = ui_tick_engine_create(&engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_tick_engine_set_dirty_callback(engine, dirty_ok_cb, &dirty_count);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_tick_engine_as_cfc_dispatcher(engine, &disp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(disp.dispatch_fn != NULL);
  ASSERT_EQ((void *)engine, disp.ui_ctx);

  cfc_rc = disp.dispatch_fn(NULL, NULL, engine);
  ASSERT_EQ(CFC_ERR_INVAL, cfc_rc);
  cfc_rc = disp.dispatch_fn(cfc_tick_task_ok, NULL, NULL);
  ASSERT_EQ(CFC_ERR_INVAL, cfc_rc);

  g_malloc_fail_countdown = 0;
  cfc_rc = cfc_ui_dispatch(&disp, cfc_tick_task_ok, &sum);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(CFC_ERR_NOMEM, cfc_rc);

  cfc_rc = cfc_ui_dispatch(&disp, cfc_tick_task_ok, &sum);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT_EQ(1, dirty_count);
  ASSERT_EQ(0, sum);

  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(11, sum);

  cfc_rc = cfc_ui_dispatch(&disp, cfc_tick_task_fail, NULL);
  ASSERT_EQ(CFC_OK, cfc_rc);
  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_VALIDATION_FAILED, rc);

  rc = ui_tick_engine_set_dirty_callback(engine, dirty_fail_cb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  cfc_rc = cfc_ui_dispatch(&disp, cfc_tick_task_ok, &sum);
  ASSERT_EQ(CFC_ERR_SYNC, cfc_rc);
  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(11, sum);

  /* Also verify rollback when queue already had a pending task */
  rc = ui_tick_engine_set_dirty_callback(engine, dirty_ok_cb, &dirty_count);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  cfc_rc = cfc_ui_dispatch(&disp, cfc_tick_task_ok, &sum);
  ASSERT_EQ(CFC_OK, cfc_rc);
  rc = ui_tick_engine_set_dirty_callback(engine, dirty_fail_cb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  cfc_rc = cfc_ui_dispatch(&disp, cfc_tick_task_ok, &sum);
  ASSERT_EQ(CFC_ERR_SYNC, cfc_rc);
  rc = ui_tick_engine_tick(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(22, sum);

  rc = ui_tick_engine_destroy(engine);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

SUITE(ui_tick_engine_suite) {
  RUN_TEST(test_tick_engine_core_and_oom);
  RUN_TEST(test_tick_engine_cfc_dispatcher_and_dirty_hook);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_tick_engine_suite);
  GREATEST_MAIN_END();
}
