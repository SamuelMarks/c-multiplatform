/**
 * @file test_ui_execution_context.c
 * @brief Exhaustive greatest.h unit tests for ui_execution_context and its
 * cfc_ui_dispatcher_t adapter.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include "greatest.h"
#include "../include/ui_execution_context.h"
#include "../include/ui_thread_pool.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static ui_error_t test_callback(void *user_data) {
  int *val = (int *)user_data;
  *val += 42;
  return UI_ERROR_NONE;
}

static ui_error_t failing_callback(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_UNKNOWN;
}

static ui_error_t second_failing_callback(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_IO_FAILED;
}

static ui_error_t test_cancel_callback(void *user_data) {
  int *val = (int *)user_data;
  *val = 99;
  return UI_ERROR_NONE;
}

static ui_error_t thread_pool_callback(void *user_data) {
  int *val = (int *)user_data;
  *val = 100;
  return UI_ERROR_NONE;
}

static ui_error_t dirty_ok_cb(void *user_data) {
  int *dirty_count = (int *)user_data;
  *dirty_count += 1;
  return UI_ERROR_NONE;
}

static ui_error_t dirty_fail_cb(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_SYNC_FAILED;
}

static CFC_NO_DISCARD cfc_error_e cfc_task_ok_cb(void *task_arg) {
  int *counter = (int *)task_arg;
  *counter += 7;
  return CFC_OK;
}

static CFC_NO_DISCARD cfc_error_e cfc_task_fail_cb(void *task_arg) {
  void *unused_arg = task_arg;
  task_arg = unused_arg;
  return CFC_ERR_CYCLE;
}

TEST test_execution_context_core_and_queue_bounds(void) {
  struct ui_execution_context *ctx = NULL;
  ui_error_t rc;
  int test_val = 0;
  int i;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_execution_context_create(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_execution_context_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_execution_context_schedule(NULL, test_callback, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_execution_context_cancel(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_execution_context_get_current(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_execution_context_tick(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_execution_context_set_dirty_callback(NULL, dirty_ok_cb, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_execution_context_as_cfc_dispatcher(NULL, NULL));

  g_malloc_fail_countdown = 0;
  rc = ui_execution_context_create(&ctx);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_EQ(NULL, ctx);

  rc = ui_execution_context_create(&ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ctx != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_execution_context_schedule(ctx, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_execution_context_as_cfc_dispatcher(ctx, NULL));

  rc = ui_execution_context_schedule(ctx, test_callback, &test_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(42, test_val);

  /* First error wins when multiple failing callbacks run in one tick */
  rc = ui_execution_context_schedule(ctx, failing_callback, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_schedule(ctx, second_failing_callback, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Cancellation */
  test_val = 0;
  rc = ui_execution_context_schedule(ctx, test_cancel_callback, &test_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_cancel(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, test_val);

  /* Fill 64-task ring to exercise QUEUE_FULL branch */
  for (i = 0; i < 64; ++i) {
    rc = ui_execution_context_schedule(ctx, test_callback, &test_val);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = ui_execution_context_schedule(ctx, test_callback, &test_val);
  ASSERT_EQ(UI_ERROR_QUEUE_FULL, rc);

  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(64 * 42, test_val);

  rc = ui_execution_context_destroy(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

TEST test_execution_context_cfc_dispatcher_and_dirty_hook(void) {
  struct ui_execution_context *ctx = NULL;
  cfc_ui_dispatcher_t disp;
  ui_error_t rc;
  cfc_error_e cfc_rc;
  int dirty_count = 0;
  int counter = 0;

  rc = ui_execution_context_create(&ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_execution_context_set_dirty_callback(ctx, dirty_ok_cb, &dirty_count);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_execution_context_as_cfc_dispatcher(ctx, &disp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(disp.dispatch_fn != NULL);
  ASSERT_EQ((void *)ctx, disp.ui_ctx);

  /* Invalid direct dispatch callback args */
  cfc_rc = disp.dispatch_fn(NULL, NULL, ctx);
  ASSERT_EQ(CFC_ERR_INVAL, cfc_rc);
  cfc_rc = disp.dispatch_fn(cfc_task_ok_cb, NULL, NULL);
  ASSERT_EQ(CFC_ERR_INVAL, cfc_rc);

  /* Schedule via cfc_ui_dispatch */
  cfc_rc = cfc_ui_dispatch(&disp, cfc_task_ok_cb, &counter);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT_EQ(1, dirty_count);
  ASSERT_EQ(0, counter);

  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(7, counter);

  /* Failing cfc task percolates exact mapped error on tick */
  cfc_rc = cfc_ui_dispatch(&disp, cfc_task_fail_cb, NULL);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT_EQ(2, dirty_count);
  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_CYCLE, rc);

  /* Dirty callback error percolation & slot rollback */
  rc = ui_execution_context_set_dirty_callback(ctx, dirty_fail_cb, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  cfc_rc = cfc_ui_dispatch(&disp, cfc_task_ok_cb, &counter);
  ASSERT_EQ(CFC_ERR_SYNC, cfc_rc);
  rc = ui_execution_context_tick(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(7, counter);

  rc = ui_execution_context_destroy(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

TEST test_execution_context_paradigms(void) {
  struct ui_execution_context *ctx = NULL;
  struct ui_execution_context *get_ctx = NULL;
  struct ui_thread_pool *pool = NULL;
  ui_error_t rc;
  int test_val = 0;

  rc = ui_execution_context_create(&ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_set_current(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_get_current(&get_ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(ctx, get_ctx);

  rc = ui_execution_context_set_current(NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_execution_context_destroy(ctx);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  if (ui_thread_pool_create(2, &pool) == UI_ERROR_NONE) {
    rc = ui_thread_pool_schedule(pool, thread_pool_callback, &test_val);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_thread_pool_destroy(pool);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(100, test_val);
  }

  PASS();
}

SUITE(ui_execution_context_suite) {
  RUN_TEST(test_execution_context_core_and_queue_bounds);
  RUN_TEST(test_execution_context_cfc_dispatcher_and_dirty_hook);
  RUN_TEST(test_execution_context_paradigms);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_execution_context_suite);
  GREATEST_MAIN_END();
}
