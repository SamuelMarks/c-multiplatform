/**
 * @file sampler_error.h
 * @brief Error codes and status reporting for Compose Material Catalog.
 */

#ifndef SAMPLER_ERROR_H
#define SAMPLER_ERROR_H

/* clang-format off */
#include "ui_error.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @enum sampler_error
 * @brief Status and error return codes for sampler operations.
 */
enum sampler_error {
  /** @brief Operation completed successfully without error. */
  SAMPLER_SUCCESS = 0,
  /** @brief A null pointer was passed for a mandatory argument. */
  SAMPLER_ERROR_NULL_POINTER = 1,
  /** @brief Memory allocation failed due to insufficient memory. */
  SAMPLER_ERROR_OUT_OF_MEMORY = 2,
  /** @brief An invalid or out-of-range argument was supplied. */
  SAMPLER_ERROR_INVALID_ARGUMENT = 3,
  /** @brief An index or offset was out of allowable bounds. */
  SAMPLER_ERROR_OUT_OF_BOUNDS = 4,
  /** @brief The requested route was not recognized or found in nav graph. */
  SAMPLER_ERROR_ROUTE_NOT_FOUND = 5,
  /** @brief Storage read, write, or persistence operation failed. */
  SAMPLER_ERROR_STORAGE_FAILURE = 6,
  /** @brief Parsing or deserialization of structured data failed. */
  SAMPLER_ERROR_PARSE_FAILURE = 7,
  /** @brief Failed to attach or mount component to DOM tree. */
  SAMPLER_ERROR_DOM_ATTACH_FAILED = 8,
  /** @brief Application of CSS style property failed. */
  SAMPLER_ERROR_STYLE_PROP_FAILED = 9,
  /** @brief Component or screen layout calculation failed. */
  SAMPLER_ERROR_LAYOUT_FAILED = 10,
  /** @brief Failed to dispatch or propagate UI event. */
  SAMPLER_ERROR_EVENT_DISPATCH_FAILED = 11,
  /** @brief Animation or physics step execution failed. */
  SAMPLER_ERROR_ANIMATION_FAILED = 12
};

/**
 * @brief Typedef for sampler_error status codes.
 */
typedef enum sampler_error sampler_error_t;

/**
 * @brief Convert a sampler error code into a human-readable description string.
 * @param error Error code to translate.
 * @param out_str Pointer to const char* receiving the static string
 * description.
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER if out_str
 * is NULL.
 */
sampler_error_t sampler_error_to_string(sampler_error_t error,
                                        const char **out_str);

/**
 * @brief Coalesces a primary sampler_error_t with a cleanup sampler_error_t,
 * preserving the first non-zero error without enum arithmetic.
 *
 * @param primary Primary sampler error code accumulated so far.
 * @param cleanup_rc Cleanup sampler error code.
 * @return primary if non-zero, otherwise cleanup_rc.
 */
sampler_error_t sampler_error_coalesce_destroy(sampler_error_t primary,
                                               sampler_error_t cleanup_rc);

/**
 * @brief Coalesces a primary sampler_error_t with a UI engine cleanup
 * ui_error_t, preserving the first non-zero error without enum arithmetic.
 *
 * @param primary Primary sampler error code accumulated so far.
 * @param cleanup_ui_rc UI engine destructor error code.
 * @param fallback Fallback sampler error code if cleanup_ui_rc is non-zero and
 * not UI_ERROR_OUT_OF_MEMORY.
 * @return primary if non-zero, SAMPLER_SUCCESS if cleanup_ui_rc is
 * UI_ERROR_NONE, otherwise mapped sampler error code.
 */
sampler_error_t sampler_error_coalesce_ui_destroy(sampler_error_t primary,
                                                  ui_error_t cleanup_ui_rc,
                                                  sampler_error_t fallback);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SAMPLER_ERROR_H */
