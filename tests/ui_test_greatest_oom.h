/**
 * @file ui_test_greatest_oom.h
 * @brief Pattern-B bridge connecting ui_test_mock_mem (C_MULTIPLATFORM_MALLOC,
 * C_MULTIPLATFORM_REALLOC, C_MULTIPLATFORM_FREE, and g_ui_cfc_allocator) to
 * greatest.h tracked OOM fault injection, leak detection, and OOM sweeps.
 */

#ifndef UI_TEST_GREATEST_OOM_H
#define UI_TEST_GREATEST_OOM_H

/* clang-format off */
#include "greatest.h"
#include "ui_test_mock_mem.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Translate a ui_error_t return code into greatest_err_t for OOM sweeps.
 * @param ui_rc Result returned by a c-multiplatform API under OOM sweep.
 */
#define UI_GREATEST_OOM_MAP_ERR(ui_rc)                                         \
  ((ui_rc) == UI_ERROR_NONE                                                    \
       ? GREATEST_ERR_SUCCESS                                                  \
       : ((ui_rc) == UI_ERROR_OUT_OF_MEMORY ? GREATEST_ERR_OUT_OF_MEMORY       \
                                            : GREATEST_ERR_FAILURE))

/**
 * @brief Bridge callback routing ui_mock_malloc through greatest TRACK_ALLOC.
 * @param sz Number of bytes requested.
 * @return Allocated tracked pointer, or NULL on injected/actual OOM.
 */
static void *ui_greatest_oom_bridge_malloc(size_t sz) {
  void *p = NULL;
  greatest_err_t rc = TRACK_ALLOC(sz, &p);
  return rc == GREATEST_ERR_SUCCESS ? p : NULL;
}

/**
 * @brief Bridge callback routing ui_mock_realloc through greatest
 * TRACK_REALLOC.
 * @param ptr Existing tracked pointer (or NULL).
 * @param sz New byte capacity requested.
 * @return Resized tracked pointer, or NULL on injected/actual OOM.
 */
static void *ui_greatest_oom_bridge_realloc(void *ptr, size_t sz) {
  void *p = NULL;
  greatest_err_t rc = TRACK_REALLOC(ptr, sz, &p);
  return rc == GREATEST_ERR_SUCCESS ? p : NULL;
}

/**
 * @brief Bridge callback routing ui_mock_free through greatest TRACK_FREE.
 * @param ptr Pointer to free (double/untracked frees record into
 * invalid_frees).
 */
static void ui_greatest_oom_bridge_free(void *ptr) {
  greatest_err_t rc = TRACK_FREE(ptr);
  if (rc != GREATEST_ERR_SUCCESS) {
    return;
  }
}

/**
 * @brief Activate greatest.h OOM tracking hooks on ui_test_mock_mem.
 * Compatible with greatest_setup_cb for SET_SETUP() registration.
 * @param udata Optional unused callback closure.
 * @return GREATEST_ERR_SUCCESS on success, or GREATEST_ERR_FAILURE.
 */
NO_DISCARD static greatest_err_t ui_greatest_oom_begin(void *udata) {
  void *unused_udata = udata;
  greatest_err_t rc = GREATEST_ERR_SUCCESS;
  ui_error_t u_rc = UI_ERROR_NONE;

  udata = unused_udata;
  g_malloc_fail_countdown = -1;
  rc = greatest_oom_reset();
  if (rc != GREATEST_ERR_SUCCESS) {
    return rc;
  }
  u_rc = ui_mock_set_alloc_hooks(ui_greatest_oom_bridge_malloc,
                                 ui_greatest_oom_bridge_realloc,
                                 ui_greatest_oom_bridge_free);
  return u_rc == UI_ERROR_NONE ? GREATEST_ERR_SUCCESS : GREATEST_ERR_FAILURE;
}

/**
 * @brief Deactivate greatest.h OOM tracking hooks and reset OOM rules.
 * Compatible with greatest_defer_cb (DEFER) and greatest_teardown_cb.
 * @param udata Optional unused callback closure.
 * @return GREATEST_ERR_SUCCESS on success, or percolated error code.
 */
NO_DISCARD static greatest_err_t ui_greatest_oom_end(void *udata) {
  void *unused_udata = udata;
  ui_error_t u_rc = UI_ERROR_NONE;
  greatest_err_t rc = GREATEST_ERR_SUCCESS;

  udata = unused_udata;
  u_rc = ui_mock_clear_alloc_hooks();
  rc = greatest_oom_reset();
  if (u_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return rc;
}

/**
 * @brief Run an exhaustive greatest.h OOM fault sweep with ui_test_mock_mem
 * bridged to TRACK_ALLOC/TRACK_REALLOC/TRACK_FREE, verifying zero leaks and
 * zero double-frees across every 1..N failure point.
 * @param cb Sweep target callback of type greatest_oom_target_cb.
 * @param udata Optional closure pointer passed to cb.
 * @param sticky 1 for sticky OOM fault mode, 0 for single-shot fault mode.
 * @return GREATEST_ERR_SUCCESS if all steps unwind cleanly without leaks.
 */
NO_DISCARD static greatest_err_t
ui_greatest_oom_run_sweep(greatest_oom_target_cb *cb, void *udata, int sticky) {
  unsigned long steps_run = 0UL;
  greatest_err_t rc = GREATEST_ERR_SUCCESS;
  greatest_err_t end_rc = GREATEST_ERR_SUCCESS;

  rc = ui_greatest_oom_begin(NULL);
  if (rc != GREATEST_ERR_SUCCESS) {
    return rc;
  }
  rc = greatest_run_oom_sweep(cb, udata, sticky, &steps_run);
  end_rc = ui_greatest_oom_end(NULL);
  if (rc != GREATEST_ERR_SUCCESS) {
    return rc;
  }
  return end_rc;
}

/**
 * @brief Activate greatest.h OOM tracking hooks in one line inside a TEST.
 */
#define UI_OOM_BEGIN() TRY(ui_greatest_oom_begin(NULL))

/**
 * @brief Activate greatest.h OOM tracking hooks for the remainder of the
 * active TEST and automatically unhook/reset via LIFO DEFER on test exit.
 */
#define UI_OOM_SCOPED()                                                        \
  do {                                                                         \
    TRY(ui_greatest_oom_begin(NULL));                                          \
    DEFER(ui_greatest_oom_end, NULL);                                          \
  } while (GREATEST_WHILE_0)

/**
 * @brief Assert inside a TEST that CB survives both sticky or single-shot OOM
 * sweeps with zero memory leaks and zero invalid/double frees.
 * @param CB Sweep target callback of type greatest_oom_target_cb.
 * @param UDATA Optional user closure passed to CB.
 * @param STICKY 1 for sticky OOM mode, 0 for single-shot OOM mode.
 */
#define UI_ASSERT_OOM_SWEEP(CB, UDATA, STICKY)                                 \
  ASSERT_OK(ui_greatest_oom_run_sweep((CB), (UDATA), (STICKY)))

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_TEST_GREATEST_OOM_H */
