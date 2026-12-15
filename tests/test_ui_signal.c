/**
 * @file test_ui_signal.c
 * @brief Exhaustive greatest.h unit tests for ui_signal backed by cfc_signal_t.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_signal.h"
#include "../include/ui_effect.h"
#include "../include/ui_reactive_graph.h"
#include "../src/ui_signal_internal.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static int g_eq_fail = 0;
static int g_dest_fail = 0;
static int g_dest_calls = 0;
static int g_legacy_notify_count = 0;
static int g_legacy_notify_fail = 0;

static ui_error_t custom_eq_fn(union ui_signal_payload a,
                               union ui_signal_payload b,
                               ui_bool_t *out_equal) {
  if (g_eq_fail) {
    return UI_ERROR_LAYOUT_VIOLATION;
  }
  *out_equal = (a.int_val == b.int_val) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

static ui_error_t custom_dest_fn(union ui_signal_payload payload) {
  union ui_signal_payload unused_p = payload;
  payload = unused_p;
  g_dest_calls += 1;
  if (g_dest_fail) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  return UI_ERROR_NONE;
}

static ui_error_t inc_update_fn(union ui_signal_payload cur,
                                union ui_signal_payload *out_val) {
  out_val->int_val = cur.int_val + 5;
  return UI_ERROR_NONE;
}

static ui_error_t same_update_fn(union ui_signal_payload cur,
                                 union ui_signal_payload *out_val) {
  *out_val = cur;
  return UI_ERROR_NONE;
}

static ui_error_t fail_update_fn(union ui_signal_payload cur,
                                 union ui_signal_payload *out_val) {
  union ui_signal_payload unused_cur = cur;
  cur = unused_cur;
  if (out_val) {
    out_val->int_val = 0;
  }
  return UI_ERROR_EOF;
}

static ui_error_t legacy_notify_cb(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  g_legacy_notify_count += 1;
  if (g_legacy_notify_fail) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  return UI_ERROR_NONE;
}

struct batch_watch_ctx {
  ui_signal_t *a;
  ui_signal_t *b;
  int runs;
  int last_sum;
  int fail_now;
};

static ui_error_t batch_watch_effect(void *user_data) {
  struct batch_watch_ctx *ctx = (struct batch_watch_ctx *)user_data;
  union ui_signal_payload va;
  union ui_signal_payload vb;
  ui_error_t rc;

  rc = ui_signal_get(ctx->a, &va);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_signal_untracked_begin();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_signal_get(ctx->b, &vb);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_signal_untracked_end();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ctx->runs += 1;
  ctx->last_sum = va.int_val + vb.int_val;
  if (ctx->fail_now) {
    return UI_ERROR_QUEUE_EMPTY;
  }
  return UI_ERROR_NONE;
}

static ui_error_t simple_read_effect(void *user_data) {
  ui_signal_t *sig = (ui_signal_t *)user_data;
  union ui_signal_payload v;
  return ui_signal_get(sig, &v);
}

TEST test_signal_types_lifecycle_and_callbacks(void) {
  ui_signal_t *sig = NULL;
  cfc_signal_t *raw_cfc = NULL;
  ui_signal_t *borrowed = NULL;
  struct ui_arena *arena = NULL;
  union ui_signal_payload val;
  union ui_signal_payload out_val;
  ui_error_t rc;

  /* Verify first-error-wins recording in ui_reactive_record_cb_error */
  ASSERT_EQ(CFC_ERR_IO, ui_reactive_record_cb_error(UI_ERROR_IO_FAILED));
  ASSERT_EQ(CFC_ERR_NOT_FOUND, ui_reactive_record_cb_error(UI_ERROR_NOT_FOUND));
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_reactive_consume_cfc_error(CFC_ERR_NOMEM));

  val.int_val = 10;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             (enum ui_signal_mode)99, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get(NULL, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_peek(NULL, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_set(NULL, val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_update(NULL, inc_update_fn));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get_cfc(NULL, &raw_cfc));
  ASSERT_EQ(
      UI_ERROR_INVALID_ARGUMENT,
      ui_signal_wrap_borrowed_cfc(NULL, NULL, UI_SIGNAL_TYPE_INT32, &borrowed));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get_default_graph(NULL));

  g_dest_calls = 0;
  rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, custom_eq_fn,
                        custom_dest_fn, UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(sig != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get(sig, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_peek(sig, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_update(sig, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get_cfc(sig, NULL));

  /* Graph cannot shut down while live signal exists */
  ASSERT_EQ(UI_ERROR_CONFLICT, ui_signal_shutdown_default_graph());

  rc = ui_signal_get_cfc(sig, &raw_cfc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(raw_cfc != NULL);

  /* Wrap borrowed cfc_signal_t on heap and arena (including OOM paths) */
  ASSERT_EQ(
      UI_ERROR_INVALID_ARGUMENT,
      ui_signal_wrap_borrowed_cfc(NULL, raw_cfc, UI_SIGNAL_TYPE_INT32, NULL));
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_signal_wrap_borrowed_cfc(NULL, raw_cfc, UI_SIGNAL_TYPE_INT32,
                                        &borrowed));
  g_malloc_fail_countdown = -1;

  rc = ui_signal_wrap_borrowed_cfc(NULL, raw_cfc, UI_SIGNAL_TYPE_INT32,
                                   &borrowed);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_signal_peek(borrowed, &out_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(10, out_val.int_val);
  rc = ui_signal_destroy(borrowed);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_arena_create(512, &arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_signal_wrap_borrowed_cfc(arena, raw_cfc, UI_SIGNAL_TYPE_INT32,
                                   &borrowed);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_destroy(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  {
    int bstep;
    for (bstep = 0; bstep <= 2; ++bstep) {
      ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(16, &arena));
      g_malloc_fail_countdown = bstep;
      rc = ui_signal_wrap_borrowed_cfc(arena, raw_cfc, UI_SIGNAL_TYPE_INT32,
                                       &borrowed);
      g_malloc_fail_countdown = -1;
      ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    }
  }

  /* Equal set skips destructor */
  rc = ui_signal_set(sig, val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, g_dest_calls);

  /* Unequal set runs destructor on old value */
  val.int_val = 25;
  rc = ui_signal_set(sig, val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, g_dest_calls);

  rc = ui_signal_get(sig, &out_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(25, out_val.int_val);

  /* Functional update */
  rc = ui_signal_update(sig, inc_update_fn);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_signal_peek(sig, &out_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(30, out_val.int_val);

  /* Callback error fidelity */
  g_eq_fail = 1;
  val.int_val = 99;
  ASSERT_EQ(UI_ERROR_LAYOUT_VIOLATION, ui_signal_set(sig, val));
  ASSERT_EQ(UI_ERROR_LAYOUT_VIOLATION, ui_signal_update(sig, inc_update_fn));
  g_eq_fail = 0;

  g_dest_fail = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_set(sig, val));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_update(sig, inc_update_fn));
  g_dest_fail = 0;

  ASSERT_EQ(UI_ERROR_EOF, ui_signal_update(sig, fail_update_fn));

  g_dest_fail = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_destroy(sig));
  g_dest_fail = 0;

  /* FLOAT32, BOOL (TRUE & FALSE), POINTER, and unknown fallback types */
  {
    ui_signal_t *sf = NULL;
    ui_signal_t *sb = NULL;
    ui_signal_t *sp = NULL;
    ui_signal_t *su = NULL;

    val.float_val = 1.5f;
    rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_FLOAT32, NULL, NULL,
                          UI_SIGNAL_MODE_MULTI_THREADED, &sf);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    val.float_val = 3.25f;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(sf, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(sf, &out_val));
    ASSERT(out_val.float_val > 3.24f && out_val.float_val < 3.26f);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_peek(sf, &out_val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sf));

    val.bool_val = UI_TRUE;
    rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &sb);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(sb, &out_val));
    ASSERT_EQ(UI_TRUE, out_val.bool_val);
    val.bool_val = UI_FALSE;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(sb, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(sb, &out_val));
    ASSERT_EQ(UI_FALSE, out_val.bool_val);
    val.bool_val = UI_TRUE;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(sb, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_peek(sb, &out_val));
    ASSERT_EQ(UI_TRUE, out_val.bool_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sb));

    val.ptr_val = (void *)0x1234;
    rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &sp);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    val.ptr_val = (void *)0x5678;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(sp, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(sp, &out_val));
    ASSERT_EQ((void *)0x5678, out_val.ptr_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_peek(sp, &out_val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sp));

    val.ptr_val = (void *)0x9999;
    rc = ui_signal_create(NULL, val, (enum ui_signal_type)99, NULL, NULL,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &su);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    val.ptr_val = (void *)0x7777;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(su, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(su, &out_val));
    ASSERT_EQ((void *)0x7777, out_val.ptr_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_peek(su, &out_val));
    ASSERT_EQ((void *)0x7777, out_val.ptr_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(su));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_signal_batching_untracked_and_legacy_bridge(void) {
  struct batch_watch_ctx ctx;
  ui_effect_t *eff = NULL;
  union ui_signal_payload val;
  union ui_signal_payload out_val;
  struct ui_reactive_node nodes[6];
  struct ui_reactive_node null_node;
  ui_error_t rc;
  int i;

  /* Graph lazy-init OOM on batch/untracked scope functions */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_batch_begin());
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_batch_end());
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_untracked_begin());
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_untracked_end());
  g_malloc_fail_countdown = -1;

  ASSERT_EQ(UI_ERROR_EMPTY_STACK, ui_signal_batch_end());
  ASSERT_EQ(UI_ERROR_EMPTY_STACK, ui_signal_untracked_end());

  memset(&ctx, 0, sizeof(ctx));
  val.int_val = 1;
  rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &ctx.a);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  val.int_val = 10;
  rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &ctx.b);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* OOM inside cfc_signal_get dependent allocation during effect tracking */
  for (i = 0; i <= 4; ++i) {
    eff = NULL;
    g_malloc_fail_countdown = i;
    rc = ui_effect_create(NULL, simple_read_effect, ctx.a, NULL, &eff);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));
      eff = NULL;
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  rc = ui_effect_create(NULL, batch_watch_effect, &ctx, NULL, &eff);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, ctx.runs);
  ASSERT_EQ(11, ctx.last_sum);

  /* Mutating untracked b does NOT re-run effect */
  val.int_val = 20;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.b, val));
  ASSERT_EQ(1, ctx.runs);

  /* Coalesced batch: 3 updates to a produce 1 effect run at batch_end */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_batch_begin());
  val.int_val = 2;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.a, val));
  val.int_val = 3;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.a, val));
  val.int_val = 4;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.a, val));
  ASSERT_EQ(1, ctx.runs);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_batch_end());
  ASSERT_EQ(2, ctx.runs);
  ASSERT_EQ(24, ctx.last_sum);

  /* Error inside batch flush percolates exact ui_error_t */
  ctx.fail_now = 1;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_batch_begin());
  val.int_val = 5;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.a, val));
  ASSERT_EQ(UI_ERROR_QUEUE_EMPTY, ui_signal_batch_end());
  ctx.fail_now = 0;

  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));

  /* Legacy ui_reactive_graph subscriber bridge + realloc OOM */
  null_node.notify_fn = NULL;
  null_node.user_data = NULL;
  rc = ui_reactive_graph_set_current_node(&null_node, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_get(ctx.a, &out_val));
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(ctx.a, &out_val));

  for (i = 0; i < 6; ++i) {
    nodes[i].notify_fn = legacy_notify_cb;
    nodes[i].user_data = NULL;
    rc = ui_reactive_graph_set_current_node(&nodes[i], NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(ctx.a, &out_val));
    /* Duplicate subscribe */
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(ctx.a, &out_val));
  }
  rc = ui_reactive_graph_set_current_node(NULL, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_legacy_notify_count = 0;
  /* Same value set and update do not notify legacy subs */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_peek(ctx.a, &out_val));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.a, out_val));
  ASSERT_EQ(0, g_legacy_notify_count);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_update(ctx.a, same_update_fn));
  ASSERT_EQ(0, g_legacy_notify_count);

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_update(ctx.a, inc_update_fn));
  ASSERT_EQ(6, g_legacy_notify_count);

  val.int_val = 500;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(ctx.a, val));
  ASSERT_EQ(12, g_legacy_notify_count);

  g_legacy_notify_fail = 1;
  val.int_val = 999;
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, ui_signal_set(ctx.a, val));
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, ui_signal_update(ctx.a, inc_update_fn));
  g_legacy_notify_fail = 0;

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(ctx.a));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(ctx.b));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_signal_arena_and_oom(void) {
  struct ui_arena *arena = NULL;
  ui_signal_t *sig = NULL;
  cfc_signal_t *raw_cfc = NULL;
  union ui_signal_payload val;
  union ui_signal_payload out_val;
  ui_error_t rc;
  int step;

  val.int_val = 7;
  for (step = 0; step <= 4; ++step) {
    sig = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sig));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
    rc = ui_signal_shutdown_default_graph();
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* Arena-owned signals cleaned up automatically on ui_arena_destroy */
  rc = ui_arena_create(512, &arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, custom_dest_fn,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_dest_calls = 0;
  rc = ui_arena_destroy(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, g_dest_calls);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  /* Arena signal explicit destroy (failing & succeeding) + post-destroy guards
   */
  rc = ui_arena_create(512, &arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, custom_dest_fn,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_dest_fail = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_signal_destroy(sig));
  g_dest_fail = 0;

  /* Now sig->cfc_sig is NULL inside live arena storage */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get(sig, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_peek(sig, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_set(sig, val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_update(sig, inc_update_fn));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_signal_get_cfc(sig, &raw_cfc));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  /* Arena OOM loop (with both succeeding and failing destructor rollback) */
  for (step = 0; step <= 5; ++step) {
    rc = ui_arena_create(32, &arena);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    sig = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  for (step = 0; step <= 5; ++step) {
    rc = ui_arena_create(32, &arena);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    sig = NULL;
    g_dest_fail = 1;
    g_malloc_fail_countdown = step;
    rc = ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL,
                          custom_dest_fn, UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
    g_malloc_fail_countdown = -1;
    g_dest_fail = 0;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  PASS();
}

SUITE(ui_signal_suite) {
  RUN_TEST(test_signal_types_lifecycle_and_callbacks);
  RUN_TEST(test_signal_batching_untracked_and_legacy_bridge);
  RUN_TEST(test_signal_arena_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_signal_suite);
  GREATEST_MAIN_END();
}
