/**
 * @file test_ui_form_oom.c
 * @brief Exhaustive greatest.h OOM fault-sweep and heap-budget unit tests for
 * ui_arena + ui_form_control lifecycle and error unwind paths.
 */

/* clang-format off */
#include "ui_arena.h"
#include "ui_form_control.h"
#include "ui_signal.h"
#include "ui_test_greatest_oom.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief OOM sweep target creating, mutating, and destroying an arena-backed
 * ui_form_control while verifying zero leaked blocks on every failure step.
 * @param udata Optional unused closure pointer.
 * @return GREATEST_ERR_SUCCESS or GREATEST_ERR_OUT_OF_MEMORY.
 */
static greatest_err_t sweep_form_control_lifecycle(void *udata) {
  void *unused_udata = udata;
  struct ui_arena *arena = NULL;
  struct ui_form_control *control = NULL;
  union ui_signal_payload init_val;
  union ui_signal_payload next_val;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t clean_rc = UI_ERROR_NONE;

  udata = unused_udata;
  init_val.int_val = 7;
  next_val.int_val = 42;

  rc = ui_arena_create(1024U, &arena);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }

  rc = ui_form_control_create(arena, init_val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                              UI_SIGNAL_MODE_SINGLE_THREADED, &control);
  if (rc != UI_ERROR_NONE) {
    clean_rc = ui_arena_destroy(arena);
    if (clean_rc != UI_ERROR_NONE) {
      return GREATEST_ERR_FAILURE;
    }
    clean_rc = ui_signal_shutdown_default_graph();
    if (clean_rc != UI_ERROR_NONE) {
      return GREATEST_ERR_FAILURE;
    }
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }

  rc = ui_form_control_set_value(control, next_val);
  clean_rc = ui_form_control_destroy(control);
  if (clean_rc != UI_ERROR_NONE) {
    clean_rc = ui_arena_destroy(arena);
    clean_rc = ui_signal_shutdown_default_graph();
    return GREATEST_ERR_FAILURE;
  }
  clean_rc = ui_arena_destroy(arena);
  if (clean_rc != UI_ERROR_NONE) {
    clean_rc = ui_signal_shutdown_default_graph();
    return GREATEST_ERR_FAILURE;
  }
  clean_rc = ui_signal_shutdown_default_graph();
  if (clean_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return UI_GREATEST_OOM_MAP_ERR(rc);
}

/**
 * @brief Verify sticky and single-shot OOM sweeps plus live heap budget caps.
 * @return greatest_test_res status.
 */
TEST test_form_control_oom_sweeps_and_budget(void) {
  struct ui_arena *arena = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  UI_ASSERT_OOM_SWEEP(sweep_form_control_lifecycle, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_form_control_lifecycle, NULL, 0);

  UI_OOM_SCOPED();
  OOM_SET_BUDGET(64U);
  rc = ui_arena_create(1024U, &arena);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_NULL(arena);
  ASSERT_NO_LEAKS();

  OOM_RESET();
  OOM_FAIL_AFTER(1U, 0);
  rc = ui_arena_create(1024U, &arena);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_NULL(arena);
  ASSERT_NO_LEAKS();
  PASS();
}
#else
/**
 * @brief Fallback sanity test when UI_TEST_MOCK_ALLOC is disabled.
 * @return greatest_test_res status.
 */
TEST test_form_control_oom_fallback(void) {
  struct ui_arena *arena = NULL;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_create(0U, &arena));
  PASS();
}
#endif

/**
 * @brief Test suite for ui_form_control OOM resilience.
 */
SUITE(ui_form_oom_suite) {
#ifdef UI_TEST_MOCK_ALLOC
  RUN_TEST(test_form_control_oom_sweeps_and_budget);
#else
  RUN_TEST(test_form_control_oom_fallback);
#endif
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for ui_form_oom unit test binary.
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return EXIT_SUCCESS on pass, EXIT_FAILURE otherwise.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_oom_suite);
  GREATEST_MAIN_END();
}
