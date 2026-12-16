/**
 * @file test_ui_effect.c
 * @brief Exhaustive greatest.h unit tests for ui_effect backed by cfc_effect_t.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_effect.h"
#include "../include/ui_signal.h"
/* clang-format on */

extern int g_malloc_fail_countdown;
#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection toggle forcing `ui_reactor_wake` to fail. */
extern int g_effect_mock_wake_fail;
#endif

struct effect_test_ctx {
  ui_signal_t *sig;
  int runs;
  int cleanups;
  int last_seen;
  int fail_effect;
  int fail_cleanup;
};

static ui_error_t tracked_effect_cb(void *user_data) {
  struct effect_test_ctx *ctx = (struct effect_test_ctx *)user_data;
  union ui_signal_payload val;
  ui_error_t rc;

  if (ctx->sig) {
    rc = ui_signal_get(ctx->sig, &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    ctx->last_seen = val.int_val;
  }
  ctx->runs += 1;
  if (ctx->fail_effect) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

static ui_error_t tracked_cleanup_cb(void *user_data) {
  struct effect_test_ctx *ctx = (struct effect_test_ctx *)user_data;
  ctx->cleanups += 1;
  if (ctx->fail_cleanup) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

TEST test_effect_sync_cleanup_and_reactor(void) {
  struct effect_test_ctx ctx;
  struct ui_reactor *reactor = NULL;
  ui_effect_t *eff = NULL;
  ui_effect_t *eff2 = NULL;
  union ui_signal_payload val;
  ui_error_t rc;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_effect_create(NULL, NULL, NULL, NULL, &eff));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_effect_create(NULL, tracked_effect_cb, &ctx, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_effect_destroy(NULL));

  memset(&ctx, 0, sizeof(ctx));
  val.int_val = 10;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &ctx.sig));

  rc = ui_effect_create_with_cleanup(NULL, tracked_effect_cb,
                                     tracked_cleanup_cb, &ctx, NULL, &eff);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, ctx.runs);
  ASSERT_EQ(0, ctx.cleanups);
  ASSERT_EQ(10, ctx.last_seen);

  /* Signal update triggers cleanup first, then effect re-run */
  val.int_val = 20;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.sig, val));
  ASSERT_EQ(2, ctx.runs);
  ASSERT_EQ(1, ctx.cleanups);
  ASSERT_EQ(20, ctx.last_seen);

  /* Cleanup failure on update percolates exact error */
  ctx.fail_cleanup = 1;
  val.int_val = 30;
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_signal_set(ctx.sig, val));
  ctx.fail_cleanup = 0;

  /* Destroy runs cleanup once more */
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));
  ASSERT_EQ(3, ctx.cleanups);

  /* Cleanup failure during heap sync effect destroy percolates exact error */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_effect_create_with_cleanup(
                NULL, tracked_effect_cb, tracked_cleanup_cb, &ctx, NULL, &eff));
  ctx.fail_cleanup = 1;
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_effect_destroy(eff));
  ctx.fail_cleanup = 0;

  /* Failing initial effect callback rolls back creation */
  ctx.fail_effect = 1;
  eff = NULL;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_effect_create(NULL, tracked_effect_cb, &ctx, NULL, &eff));
  ASSERT_EQ(NULL, eff);
  ctx.fail_effect = 0;

  /* Reactor-marshaled effect execution */
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_create(&reactor));
  ctx.runs = 0;
  ctx.cleanups = 0;

  /* Initial reactor poll failure when effect_fn fails */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_effect_create(NULL, tracked_effect_cb, &ctx, reactor, &eff2));
  ctx.fail_effect = 1;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_reactor_poll(reactor, 0));
  ctx.fail_effect = 0;
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff2));

  /* Reactor effect without cleanup_fn */
  ctx.runs = 0;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_effect_create(NULL, tracked_effect_cb, &ctx, reactor, &eff2));
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  val.int_val = 31;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.sig, val));
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff2));

  /* Reactor effect with cleanup_fn: normal run, cleanup fail on re-run, and
   * cleanup fail on destroy */
  ctx.runs = 0;
  ctx.cleanups = 0;
  rc = ui_effect_create_with_cleanup(NULL, tracked_effect_cb,
                                     tracked_cleanup_cb, &ctx, reactor, &eff);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, ctx.runs);

  /* First reactor poll runs initial effect and tracks ctx.sig */
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  ASSERT_EQ(1, ctx.runs);
  ASSERT_EQ(31, ctx.last_seen);

  /* Signal update schedules onto reactor rather than running inline */
  val.int_val = 55;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.sig, val));
  ASSERT_EQ(1, ctx.runs);
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  ASSERT_EQ(2, ctx.runs);
  ASSERT_EQ(1, ctx.cleanups);
  ASSERT_EQ(55, ctx.last_seen);
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));

  /* Fresh reactor effect for cleanup failure on re-run and destroy */
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_create_with_cleanup(
                               NULL, tracked_effect_cb, tracked_cleanup_cb,
                               &ctx, reactor, &eff));
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  val.int_val = 66;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.sig, val));
  ctx.fail_cleanup = 1;
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_reactor_poll(reactor, 0));
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_effect_destroy(eff));
  ctx.fail_cleanup = 0;

  /* Fresh reactor effect for OOM on ui_reactor_schedule inside bridge */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_effect_create(NULL, tracked_effect_cb, &ctx, reactor, &eff));
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  val.int_val = 77;
  g_malloc_fail_countdown = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_set(ctx.sig, val));
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));

  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_destroy(reactor));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(ctx.sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_effect_arena_and_oom(void) {
  struct effect_test_ctx ctx;
  struct ui_arena *arena = NULL;
  struct ui_reactor *reactor = NULL;
  ui_effect_t *eff = NULL;
  void *fill = NULL;
  ui_error_t rc;
  int step;

  memset(&ctx, 0, sizeof(ctx));
  for (step = 0; step <= 4; ++step) {
    eff = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_effect_create(NULL, tracked_effect_cb, &ctx, NULL, &eff);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  /* Heap & arena reactor schedule OOM */
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_create(&reactor));
  {
    cfc_signal_graph_t *g = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get_default_graph(&g));
    g_malloc_fail_countdown = 1;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
              ui_effect_create(NULL, tracked_effect_cb, &ctx, reactor, &eff));
    g_malloc_fail_countdown = -1;

    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(512, &arena));
    g_malloc_fail_countdown = 0;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
              ui_effect_create(arena, tracked_effect_cb, &ctx, reactor, &eff));
    g_malloc_fail_countdown = -1;

    /* Arena reactor effect successful initial poll */
    ASSERT_EQ(UI_ERROR_NONE,
              ui_effect_create(arena, tracked_effect_cb, &ctx, reactor, &eff));
    ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  }
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_destroy(reactor));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  /* Arena reactor cleanup-registration OOM (eff->cfc_eff == NULL branch) */
  for (step = 0; step <= 4; ++step) {
    ASSERT_EQ(UI_ERROR_NONE, ui_reactor_create(&reactor));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(64, &arena));
    g_malloc_fail_countdown = step;
    rc = ui_effect_create(arena, tracked_effect_cb, &ctx, reactor, &eff);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_reactor_destroy(reactor));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  /* Arena reactor wake failure after schedule succeeds */
#ifdef UI_TEST_MOCK_ALLOC
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_create(&reactor));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(512, &arena));
  g_effect_mock_wake_fail = 1;
  ASSERT_EQ(UI_ERROR_IO_FAILED,
            ui_effect_create(arena, tracked_effect_cb, &ctx, reactor, &eff));
  g_effect_mock_wake_fail = 0;
  ASSERT_EQ(NULL, eff);
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_destroy(reactor));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  /* Heap reactor wake failure after schedule succeeds */
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_create(&reactor));
  g_effect_mock_wake_fail = 1;
  ASSERT_EQ(UI_ERROR_IO_FAILED,
            ui_effect_create(NULL, tracked_effect_cb, &ctx, reactor, &eff));
  g_effect_mock_wake_fail = 0;
  ASSERT_EQ(NULL, eff);
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_poll(reactor, 0));
  ASSERT_EQ(UI_ERROR_NONE, ui_reactor_destroy(reactor));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
#endif

  /* Arena sync cleanup-registration OOM (eff->cfc_eff != NULL branch) */
  for (step = 0; step <= 5; ++step) {
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(64, &arena));
    g_malloc_fail_countdown = step;
    rc = ui_effect_create(arena, tracked_effect_cb, &ctx, NULL, &eff);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  /* Arena effect callback failure, explicit destroy (error & ok), and OOM */
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(512, &arena));
  ctx.fail_effect = 1;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_effect_create(arena, tracked_effect_cb, &ctx, NULL, &eff));
  ctx.fail_effect = 0;

  ASSERT_EQ(UI_ERROR_NONE, ui_effect_create_with_cleanup(
                               arena, tracked_effect_cb, tracked_cleanup_cb,
                               &ctx, NULL, &eff));
  ctx.fail_cleanup = 1;
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_effect_destroy(eff));
  ctx.fail_cleanup = 0;

  ASSERT_EQ(UI_ERROR_NONE,
            ui_effect_create(arena, tracked_effect_cb, &ctx, NULL, &eff));
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_alloc(arena, 512, 8, &fill));
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_effect_create(arena, tracked_effect_cb, &ctx, NULL, &eff));
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  PASS();
}

SUITE(ui_effect_suite) {
  RUN_TEST(test_effect_sync_cleanup_and_reactor);
  RUN_TEST(test_effect_arena_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_effect_suite);
  GREATEST_MAIN_END();
}
