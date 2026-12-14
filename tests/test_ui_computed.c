/**
 * @file test_ui_computed.c
 * @brief Exhaustive greatest.h unit tests for ui_computed backed by
 * cfc_computed_t (diamond DAG glitch-freedom, dynamic branch re-tracking,
 * cycle detection, and OOM).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_computed.h"
#include "../include/ui_effect.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

struct diamond_ctx {
  ui_signal_t *root;
  ui_computed_t *left;
  ui_computed_t *right;
  ui_computed_t *sum;
  int sum_evals;
  int effect_runs;
  int observed_sum;
  int glitch_detected;
};

static ui_error_t compute_left(void *user_data,
                               union ui_signal_payload *out_val) {
  struct diamond_ctx *ctx = (struct diamond_ctx *)user_data;
  union ui_signal_payload v;
  ui_error_t rc = ui_signal_get(ctx->root, &v);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  out_val->int_val = v.int_val * 2;
  return UI_ERROR_NONE;
}

static ui_error_t compute_right(void *user_data,
                                union ui_signal_payload *out_val) {
  struct diamond_ctx *ctx = (struct diamond_ctx *)user_data;
  union ui_signal_payload v;
  ui_error_t rc = ui_signal_get(ctx->root, &v);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  out_val->int_val = v.int_val * 10;
  return UI_ERROR_NONE;
}

static ui_error_t compute_diamond_sum(void *user_data,
                                      union ui_signal_payload *out_val) {
  struct diamond_ctx *ctx = (struct diamond_ctx *)user_data;
  union ui_signal_payload vl;
  union ui_signal_payload vr;
  ui_error_t rc;

  rc = ui_computed_get(ctx->left, &vl);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_computed_get(ctx->right, &vr);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  ctx->sum_evals += 1;
  out_val->int_val = vl.int_val + vr.int_val;
  return UI_ERROR_NONE;
}

static ui_error_t diamond_observer_effect(void *user_data) {
  struct diamond_ctx *ctx = (struct diamond_ctx *)user_data;
  union ui_signal_payload vr;
  union ui_signal_payload vs;
  ui_error_t rc;

  rc = ui_signal_peek(ctx->root, &vr);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_computed_get(ctx->sum, &vs);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  /* Invariant: sum is ALWAYS root * 12 (never stale root*2 + new_root*10) */
  if (vs.int_val != vr.int_val * 12) {
    ctx->glitch_detected = 1;
  }
  ctx->observed_sum = vs.int_val;
  ctx->effect_runs += 1;
  return UI_ERROR_NONE;
}

struct branch_ctx {
  ui_signal_t *cond;
  ui_signal_t *branch_a;
  ui_signal_t *branch_b;
  int evals;
};

static ui_error_t compute_dynamic_branch(void *user_data,
                                         union ui_signal_payload *out_val) {
  struct branch_ctx *ctx = (struct branch_ctx *)user_data;
  union ui_signal_payload vc;
  ui_error_t rc;

  ctx->evals += 1;
  rc = ui_signal_get(ctx->cond, &vc);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (vc.bool_val) {
    return ui_signal_get(ctx->branch_a, out_val);
  }
  return ui_signal_get(ctx->branch_b, out_val);
}

struct cycle_ctx {
  ui_signal_t *trigger;
  ui_computed_t *self_comp;
  int use_peek;
};

static ui_error_t compute_self_cycle(void *user_data,
                                     union ui_signal_payload *out_val) {
  struct cycle_ctx *ctx = (struct cycle_ctx *)user_data;
  union ui_signal_payload vt;
  ui_error_t rc = ui_signal_get(ctx->trigger, &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (vt.int_val > 0 && ctx->self_comp != NULL) {
    if (ctx->use_peek) {
      return ui_computed_peek(ctx->self_comp, out_val);
    }
    return ui_computed_get(ctx->self_comp, out_val);
  }
  out_val->int_val = 0;
  return UI_ERROR_NONE;
}

static ui_error_t compute_always_fail(void *user_data,
                                      union ui_signal_payload *out_val) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  if (out_val) {
    out_val->int_val = 0;
  }
  return UI_ERROR_NOT_FOUND;
}

static ui_error_t compute_passthrough(void *user_data,
                                      union ui_signal_payload *out_val) {
  ui_signal_t *src = (ui_signal_t *)user_data;
  if (!src) {
    out_val->int_val = 123;
    return UI_ERROR_NONE;
  }
  return ui_signal_get(src, out_val);
}

TEST test_computed_diamond_dag_and_dynamic_branches(void) {
  struct diamond_ctx dctx;
  struct branch_ctx bctx;
  ui_effect_t *eff = NULL;
  ui_computed_t *bcomp = NULL;
  cfc_computed_t *raw_cfc = NULL;
  union ui_signal_payload val;
  union ui_signal_payload out_val;
  ui_error_t rc;

  memset(&dctx, 0, sizeof(dctx));
  val.int_val = 3;
  rc = ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &dctx.root);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_computed_create(NULL, compute_left, &dctx, UI_SIGNAL_TYPE_INT32,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &dctx.left);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_computed_create(NULL, compute_right, &dctx, UI_SIGNAL_TYPE_INT32,
                          UI_SIGNAL_MODE_MULTI_THREADED, &dctx.right);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc =
      ui_computed_create(NULL, compute_diamond_sum, &dctx, UI_SIGNAL_TYPE_INT32,
                         UI_SIGNAL_MODE_SINGLE_THREADED, &dctx.sum);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, dctx.sum_evals);

  rc = ui_computed_peek(dctx.sum, &out_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(36, out_val.int_val);

  rc = ui_computed_get_cfc(dctx.sum, &raw_cfc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(raw_cfc != NULL);

  rc = ui_effect_create(NULL, diamond_observer_effect, &dctx, NULL, &eff);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, dctx.glitch_detected);
  ASSERT_EQ(36, dctx.observed_sum);
  ASSERT_EQ(1, dctx.effect_runs);

  /* Mutate root -> left and right both depend on root, sum depends on both:
   * topological sort evaluates sum ONCE and effect ONCE with zero glitches! */
  val.int_val = 5;
  rc = ui_signal_set(dctx.root, val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, dctx.glitch_detected);
  ASSERT_EQ(60, dctx.observed_sum);
  ASSERT_EQ(2, dctx.sum_evals);
  ASSERT_EQ(2, dctx.effect_runs);

  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(dctx.sum));
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(dctx.right));
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(dctx.left));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(dctx.root));

  /* FLOAT32, BOOL (TRUE & FALSE), POINTER, and unknown fallback types */
  {
    ui_signal_t *src = NULL;
    ui_computed_t *c = NULL;

    val.float_val = 2.5f;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_signal_create(NULL, val, UI_SIGNAL_TYPE_FLOAT32, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &src));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_computed_create(NULL, compute_passthrough, src,
                                 UI_SIGNAL_TYPE_FLOAT32,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &c));
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_get(c, &out_val));
    ASSERT(out_val.float_val > 2.49f && out_val.float_val < 2.51f);
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_peek(c, &out_val));
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(c));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(src));

    val.bool_val = UI_TRUE;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_signal_create(NULL, val, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &src));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_computed_create(NULL, compute_passthrough, src,
                                 UI_SIGNAL_TYPE_BOOL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &c));
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_get(c, &out_val));
    ASSERT_EQ(UI_TRUE, out_val.bool_val);
    val.bool_val = UI_FALSE;
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(src, val));
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_peek(c, &out_val));
    ASSERT_EQ(UI_FALSE, out_val.bool_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(c));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(src));

    val.ptr_val = (void *)0x4321;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_signal_create(NULL, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &src));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_computed_create(NULL, compute_passthrough, src,
                                 UI_SIGNAL_TYPE_POINTER,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &c));
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_get(c, &out_val));
    ASSERT_EQ((void *)0x4321, out_val.ptr_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(c));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(src));

    val.ptr_val = (void *)0x8765;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_signal_create(NULL, val, (enum ui_signal_type)99, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &src));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_computed_create(NULL, compute_passthrough, src,
                                 (enum ui_signal_type)99,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &c));
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_peek(c, &out_val));
    ASSERT_EQ((void *)0x8765, out_val.ptr_val);
    ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(c));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(src));
  }

  /* Dynamic branch re-tracking */
  memset(&bctx, 0, sizeof(bctx));
  val.bool_val = UI_TRUE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &bctx.cond));
  val.int_val = 100;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &bctx.branch_a));
  val.int_val = 200;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &bctx.branch_b));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_computed_create(NULL, compute_dynamic_branch, &bctx,
                               UI_SIGNAL_TYPE_INT32,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &bcomp));
  ASSERT_EQ(1, bctx.evals);
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_get(bcomp, &out_val));
  ASSERT_EQ(100, out_val.int_val);

  /* Inactive branch_b does not trigger recomputation */
  val.int_val = 250;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(bctx.branch_b, val));
  ASSERT_EQ(1, bctx.evals);

  /* Flip cond -> detaches branch_a and subscribes to branch_b */
  val.bool_val = UI_FALSE;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(bctx.cond, val));
  ASSERT_EQ(2, bctx.evals);
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_get(bcomp, &out_val));
  ASSERT_EQ(250, out_val.int_val);

  /* Now branch_a is detached and does NOT trigger recomputation */
  val.int_val = 999;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(bctx.branch_a, val));
  ASSERT_EQ(2, bctx.evals);

  ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(bcomp));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(bctx.branch_b));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(bctx.branch_a));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(bctx.cond));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_computed_cycle_errors_arena_and_oom(void) {
  struct cycle_ctx cctx;
  struct ui_arena *arena = NULL;
  ui_computed_t *comp = NULL;
  cfc_computed_t *raw_cfc = NULL;
  union ui_signal_payload val;
  union ui_signal_payload out_val;
  ui_error_t rc;
  int step;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_computed_create(NULL, NULL, NULL, UI_SIGNAL_TYPE_INT32,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &comp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_computed_create(NULL, compute_always_fail, NULL,
                               UI_SIGNAL_TYPE_INT32,
                               UI_SIGNAL_MODE_SINGLE_THREADED, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_computed_create(NULL, compute_always_fail, NULL,
                               UI_SIGNAL_TYPE_INT32, (enum ui_signal_mode)99,
                               &comp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_get(NULL, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_peek(NULL, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_get_cfc(NULL, &raw_cfc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_destroy(NULL));

  /* Graph lazy-init OOM inside ui_computed_create */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_computed_create(NULL, compute_passthrough, NULL,
                               UI_SIGNAL_TYPE_INT32,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &comp));
  g_malloc_fail_countdown = -1;

  /* Callback failure during initial compute percolates exact error */
  rc = ui_computed_create(NULL, compute_always_fail, NULL, UI_SIGNAL_TYPE_INT32,
                          UI_SIGNAL_MODE_SINGLE_THREADED, &comp);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);
  ASSERT_EQ(NULL, comp);

  /* Self-referential cycle returns UI_ERROR_CYCLE on both get and peek */
  memset(&cctx, 0, sizeof(cctx));
  val.int_val = 0;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &cctx.trigger));
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_create(NULL, compute_self_cycle, &cctx,
                                              UI_SIGNAL_TYPE_INT32,
                                              UI_SIGNAL_MODE_SINGLE_THREADED,
                                              &cctx.self_comp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_get(cctx.self_comp, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_peek(cctx.self_comp, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_computed_get_cfc(cctx.self_comp, NULL));

  val.int_val = 1;
  rc = ui_signal_set(cctx.trigger, val);
  ASSERT_EQ(UI_ERROR_CYCLE, rc);

  cctx.use_peek = 1;
  val.int_val = 2;
  rc = ui_signal_set(cctx.trigger, val);
  ASSERT_EQ(UI_ERROR_CYCLE, rc);

  ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(cctx.self_comp));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(cctx.trigger));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  /* Heap & arena OOM loops */
  for (step = 0; step <= 4; ++step) {
    memset(&cctx, 0, sizeof(cctx));
    val.int_val = 0;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &cctx.trigger));
    comp = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_computed_create(NULL, compute_self_cycle, &cctx,
                            UI_SIGNAL_TYPE_INT32,
                            UI_SIGNAL_MODE_SINGLE_THREADED, &comp);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(comp));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(cctx.trigger));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  for (step = 0; step <= 8; ++step) {
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &arena));
    comp = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_computed_create(arena, compute_passthrough, NULL,
                            UI_SIGNAL_TYPE_INT32,
                            UI_SIGNAL_MODE_SINGLE_THREADED, &comp);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  /* Arena callback failure + explicit destroy + post-destroy guards */
  rc = ui_arena_create(512, &arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_computed_create(arena, compute_always_fail, NULL,
                               UI_SIGNAL_TYPE_INT32,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &comp));
  memset(&cctx, 0, sizeof(cctx));
  val.int_val = 0;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &cctx.trigger));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_computed_create(arena, compute_self_cycle, &cctx,
                               UI_SIGNAL_TYPE_INT32,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &comp));
  ASSERT_EQ(UI_ERROR_NONE, ui_computed_destroy(comp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_get(comp, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_peek(comp, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_computed_get_cfc(comp, &raw_cfc));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());

  PASS();
}

SUITE(ui_computed_suite) {
  RUN_TEST(test_computed_diamond_dag_and_dynamic_branches);
  RUN_TEST(test_computed_cycle_errors_arena_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_computed_suite);
  GREATEST_MAIN_END();
}
