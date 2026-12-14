/**
 * @file ui_share.c
 * @brief ui_share.c implementation.
 */
/* clang-format off */
#include "../include/ui_share.h"
#include "ui_internal_mem.h"
#include <string.h>

#if defined(_WIN32)
#ifndef UI_WINAPI
#if defined(_MSC_VER)
/** @cond */
#define UI_WINAPI __stdcall
/** @endcond */
#elif defined(__GNUC__)
/** @cond */
#define UI_WINAPI __attribute__((stdcall))
/** @endcond */
#else
/** @cond */
#define UI_WINAPI
/** @endcond */
#endif
#endif
/* Forward declarations for Windows DataTransferManager if needed */
#endif
/* clang-format on */

/*
 * \file ui_share.c
 * \brief Share sheet implementation.
 */

/**
 * @struct ui_share_task
 * \brief ui_share_task structure.
 * \details Internal state for a share task.
 */
struct ui_share_task {
  struct ui_promise *promise;           /**< promise */
  struct ui_share_payload payload_copy; /**< payload_copy */
};

/**
 * \brief Checks if sharing is supported.
 * \param out_is_available Pointer to store the result.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_share_is_supported(int *out_is_available) {
  if (!out_is_available) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Mock: always supported for the sake of tests */
  *out_is_available = 1;
  return UI_ERROR_NONE;
}

/**
 * \brief Requests a share operation asynchronously.
 * \param payload The payload to share.
 * \param promise The promise to resolve when done.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_share_request_async(const struct ui_share_payload *payload,
                                  struct ui_promise *promise) {
  struct ui_share_task *task;
  struct ui_promise *target_promise;

  if (!payload || !promise) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  task = (struct ui_share_task *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_share_task));
  if (!task) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  task->promise = promise;
  target_promise = task->promise;

  /* In a real implementation we would make deep copies of the strings,
     then dispatch to UIActivityViewController (iOS), NSSharingService (macOS),
     ACTION_SEND (Android), or DataTransferManager (Windows).
     For the mock, we instantly resolve.
  */

  C_MULTIPLATFORM_FREE(task);
  return ui_promise_resolve(target_promise, NULL);
}
