/**
 * @file test_ui_app_state_registry.c
 * @brief Exhaustive greatest.h unit tests for ui_app_state_registry backed by
 * cfc_state_registry_t.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_app_state_registry.h"
#include "../include/ui_arena.h"
#include "../include/ui_effect.h"
#include "../include/ui_signal.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

/**
 * @struct reg_fail_eff_ctx
 * @brief Context for testing error percolation from `ui_signal_set` inside
 * `ui_app_state_registry_set_value`.
 */
struct reg_fail_eff_ctx {
  struct ui_signal *sig; /**< Observed signal handle. */
  int fail_now;          /**< Non-zero to trigger effect callback failure. */
};

/**
 * @brief Effect callback returning `UI_ERROR_IO_FAILED` when `fail_now != 0`.
 *
 * @param user_data Pointer to `struct reg_fail_eff_ctx`.
 * @return `UI_ERROR_NONE` or `UI_ERROR_IO_FAILED`.
 */
static ui_error_t reg_fail_eff_cb(void *user_data) {
  struct reg_fail_eff_ctx *ctx = (struct reg_fail_eff_ctx *)user_data;
  union ui_signal_payload p;
  ui_error_t rc = ui_signal_get(ctx->sig, &p);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (ctx->fail_now) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

TEST test_registry_crud_and_global_singleton(void) {
  struct ui_arena *arena = NULL;
  struct ui_app_state_registry *registry = NULL;
  cfc_state_registry_t *raw_cfc = NULL;
  cfc_signal_t *direct_cfc_sig = NULL;
  cfc_signal_payload_u cfc_pay;
  struct ui_signal *sig = NULL;
  struct ui_signal *sig2 = NULL;
  struct ui_signal *dead_sig = NULL;
  struct ui_signal *ret_sig = NULL;
  union ui_signal_payload val;
  union ui_signal_payload out_val;
  char key_buf[32];
  ui_error_t rc;
  int i;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_create(NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_register_signal(NULL, "k", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_unregister_signal(NULL, "k"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_cfc(NULL, &raw_cfc));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(65536, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_create(arena, &registry));
  ASSERT(registry != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_cfc(registry, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_get_cfc(registry, &raw_cfc));
  ASSERT(raw_cfc != NULL);

  val.int_val = 42;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &sig));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &sig2));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &dead_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(dead_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_register_signal(registry, "dead", dead_sig));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_register_signal(registry, NULL, sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_register_signal(registry, "", sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_register_signal(registry, "k", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_unregister_signal(registry, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_unregister_signal(registry, ""));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_register_signal(registry, "cart_count", sig));
  /* Overwrite existing key */
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_register_signal(
                               registry, "cart_count", sig2));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_register_signal(registry, "cart_count", sig));

  /* Raw cfc signal registered directly on raw_cfc without UI map entry */
  memset(&cfc_pay, 0, sizeof(cfc_pay));
  cfc_pay.i32_val = 7;
  ASSERT_EQ(CFC_OK, cfc_signal_int32_create(7, &direct_cfc_sig));
  ASSERT_EQ(CFC_OK, cfc_state_registry_register_signal(raw_cfc, "cfc_only",
                                                       direct_cfc_sig));
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_app_state_registry_get_signal(registry, "cfc_only", &ret_sig));
  ASSERT_EQ(CFC_OK, cfc_state_registry_unregister_signal(raw_cfc, "cfc_only"));
  ASSERT_EQ(CFC_OK, cfc_signal_destroy(&direct_cfc_sig));
  ASSERT_EQ(CFC_OK, cfc_signal_graph_shutdown_default());

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_signal(NULL, "cart_count", &ret_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_signal(registry, NULL, &ret_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_signal(registry, "", &ret_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_signal(registry, "cart_count", NULL));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_get_signal(registry, "cart_count", &ret_sig));
  ASSERT_EQ(sig, ret_sig);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_value(NULL, "cart_count", &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_value(registry, NULL, &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_value(registry, "", &out_val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_value(registry, "cart_count", NULL));
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_app_state_registry_get_value(registry, "missing", &out_val));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_get_value(registry, "cart_count", &out_val));
  ASSERT_EQ(42, out_val.int_val);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_set_value(NULL, "cart_count", val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_set_value(registry, NULL, val));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_set_value(registry, "", val));

  val.int_val = 100;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_set_value(registry, "cart_count", val));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_get_value(registry, "cart_count", &out_val));
  ASSERT_EQ(100, out_val.int_val);

  /* Auto-create > 10 keys to exercise dynamic capacity growth */
  for (i = 0; i < 12; ++i) {
    val.int_val = 500 + i;
#if defined(_MSC_VER)
    sprintf_s(key_buf, sizeof(key_buf), "auto_k_%d", i);
#else
    sprintf(key_buf, "auto_k_%d", i);
#endif
    rc = ui_app_state_registry_set_value(registry, key_buf, val);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_app_state_registry_get_value(registry, key_buf, &out_val);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(500 + i, out_val.int_val);
  }

  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_unregister_signal(registry, "cart_count"));
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_app_state_registry_unregister_signal(registry, "cart_count"));

  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_destroy(registry));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_app_state_registry_get_cfc(registry, &raw_cfc));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));

  /* Global singleton */
  {
    struct ui_app_state_registry *g1 = NULL;
    struct ui_app_state_registry *g2 = NULL;

    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
              ui_app_state_registry_get_global(NULL));
    ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_get_global(&g1));
    ASSERT(g1 != NULL);
    ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_get_global(&g2));
    ASSERT_EQ(g1, g2);

    val.int_val = 888;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_app_state_registry_set_value(g1, "global_auto", val));
    ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_shutdown_global());
    ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_shutdown_global());
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_registry_oom_paths(void) {
  struct ui_arena *arena = NULL;
  struct ui_app_state_registry *reg = NULL;
  struct ui_signal *sig = NULL;
  struct ui_signal *sig2 = NULL;
  union ui_signal_payload val;
  ui_error_t rc;
  int step;

  val.int_val = 1;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &sig));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &sig2));

  /* Heap create OOM sweep */
  for (step = 0; step <= 3; ++step) {
    reg = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_app_state_registry_create(NULL, &reg);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_destroy(reg));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  /* Arena create OOM sweep */
  for (step = 0; step <= 4; ++step) {
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &arena));
    reg = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_app_state_registry_create(arena, &reg);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  }

  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_app_state_registry_get_global(&reg));
  g_malloc_fail_countdown = -1;

  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_create(NULL, &reg));
  for (step = 0; step <= 3; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_app_state_registry_register_signal(reg, "oom_key", sig);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE,
                ui_app_state_registry_unregister_signal(reg, "oom_key"));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  /* Conflict replacement re-register OOM */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_app_state_registry_register_signal(reg, "dup_oom", sig));
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_app_state_registry_register_signal(reg, "dup_oom", sig2));
  g_malloc_fail_countdown = -1;

  for (step = 0; step <= 5; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_app_state_registry_set_value(reg, "auto_oom", val);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      break;
    }
  }

  /* Percolate downstream signal_set error on existing registered key */
  {
    struct reg_fail_eff_ctx fctx;
    ui_effect_t *feff = NULL;
    fctx.sig = sig;
    fctx.fail_now = 0;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_app_state_registry_register_signal(reg, "eff_err_key", sig));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_effect_create(NULL, reg_fail_eff_cb, &fctx, NULL, &feff));
    fctx.fail_now = 1;
    val.int_val = 777;
    ASSERT_EQ(UI_ERROR_IO_FAILED,
              ui_app_state_registry_set_value(reg, "eff_err_key", val));
    ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(feff));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_destroy(reg));

  /* Arena set_value OOM sweep (exercises arena rollback branch in set_value) */
  for (step = 0; step <= 6; ++step) {
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_create(arena, &reg));
    g_malloc_fail_countdown = step;
    rc = ui_app_state_registry_set_value(reg, "arena_auto_oom", val);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sig2));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

SUITE(ui_app_state_registry_suite) {
  RUN_TEST(test_registry_crud_and_global_singleton);
  RUN_TEST(test_registry_oom_paths);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_app_state_registry_suite);
  GREATEST_MAIN_END();
}
