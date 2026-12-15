/**
 * @file ui_error.h
 * @brief Standard error return values, c-frontend-core error translators, and
 * allocator bindings for the UI engine.
 */

#ifndef UI_ERROR_H
#define UI_ERROR_H

/* clang-format off */
#include "cfc/error.h"
#include "cfc/memory.h"
#include "no_discard.h"
#include "ui_export.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Represents standard return discriminants for all engine APIs.
 */
enum ui_error {
  UI_ERROR_NONE = 0,               /**< Success */
  UI_ERROR_OUT_OF_MEMORY = 1,      /**< Allocation failed */
  UI_ERROR_INVALID_ARGUMENT = 2,   /**< Null pointer or invalid parameter */
  UI_ERROR_QUEUE_FULL = 3,         /**< Ring buffer is full */
  UI_ERROR_QUEUE_EMPTY = 4,        /**< Ring buffer is empty */
  UI_ERROR_NOT_FOUND = 5,          /**< Item not found */
  UI_ERROR_PARSE_FAILED = 6,       /**< Parsing error */
  UI_ERROR_LAYOUT_VIOLATION = 7,   /**< Layout constraints were violated */
  UI_ERROR_EOF = 8,                /**< End of file or stream */
  UI_ERROR_UNKNOWN = 9,            /**< Unspecified or platform error */
  UI_ERROR_IO_FAILED = 10,         /**< Input/Output error */
  UI_ERROR_UNSUPPORTED = 11,       /**< Operation is not supported */
  UI_ERROR_OUT_OF_BOUNDS = 12,     /**< Index out of bounds */
  UI_ERROR_DB_FAILED = 13,         /**< Database driver or SQL failure */
  UI_ERROR_NETWORK_FAILED = 14,    /**< Network transport or timeout failure */
  UI_ERROR_HTTP_STATUS = 15,       /**< Unexpected HTTP response status code */
  UI_ERROR_AUTH_FAILED = 16,       /**< Authentication or authorization error */
  UI_ERROR_CONFLICT = 17,          /**< Concurrency or remote sync conflict */
  UI_ERROR_VALIDATION_FAILED = 18, /**< Form or schema validation failure */
  UI_ERROR_OVERFLOW = 19,          /**< Arithmetic or buffer overflow */
  UI_ERROR_EMPTY_STACK = 20,       /**< Navigation or savepoint stack empty */
  UI_ERROR_CYCLE = 21,             /**< Cyclic dependency in reactive DAG */
  UI_ERROR_GUARD_BLOCKED = 22,     /**< Navigation blocked by route guard */
  UI_ERROR_REDIRECT_LOOP = 23,     /**< Route guard redirect hop limit hit */
  UI_ERROR_CANCELLED = 24,         /**< Cooperative or async task cancelled */
  UI_ERROR_SYNC_FAILED = 25,       /**< Thread mutex or UI dispatch failure */
  UI_ERROR_CRYPTO_FAILED = 26      /**< Encryption or MAC verification error */
};

/**
 * @brief Typedef for ui_error with NO_DISCARD automatically applied to
 * variables and returns.
 */
typedef enum ui_error ui_error_t;

/**
 * @brief Static cfc_allocator_t vtable bound to C_MULTIPLATFORM_MALLOC,
 * C_MULTIPLATFORM_REALLOC, and C_MULTIPLATFORM_FREE.
 */
extern C_MULTIPLATFORM_EXPORT const cfc_allocator_t g_ui_cfc_allocator;

/**
 * @brief Translates a cfc_error_e enumerator to its exact ui_error_t
 * counterpart via an output pointer.
 *
 * @param cfc_err Error status returned by c-frontend-core.
 * @param out_err Non-NULL output pointer receiving the mapped ui_error_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if out_err is
 * NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_error_from_cfc(cfc_error_e cfc_err,
                                                           ui_error_t *out_err);

/**
 * @brief Directly maps and returns the ui_error_t counterpart for a
 * cfc_error_e enumerator.
 *
 * @param cfc_err Error status returned by c-frontend-core.
 * @return Exact corresponding ui_error_t enumerator.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_error_map_cfc(cfc_error_e cfc_err);

/**
 * @brief Directly maps and returns the cfc_error_e counterpart for a
 * ui_error_t enumerator.
 *
 * @param ui_err Error status returned by a UI engine callback.
 * @return Corresponding cfc_error_e enumerator.
 */
extern C_MULTIPLATFORM_EXPORT CFC_NO_DISCARD cfc_error_e
ui_error_to_cfc(ui_error_t ui_err);

/**
 * @brief Coalesces a primary `ui_error_t` with a secondary `ui_error_t`
 * cleanup/destructor status, preserving `primary_err` when non-zero and
 * otherwise returning `cleanup_err`.
 *
 * @param primary_err Primary UI operation error status.
 * @param cleanup_err Secondary UI cleanup or destructor error status.
 * @return `primary_err` if non-`UI_ERROR_NONE`, else `cleanup_err`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_error_coalesce_destroy(ui_error_t primary_err, ui_error_t cleanup_err);

/**
 * @brief Coalesces a primary `ui_error_t` with a `cfc_error_e` cleanup status,
 * preserving `primary_err` when non-zero and otherwise mapping `cleanup_err`.
 *
 * @param primary_err Primary UI operation error status.
 * @param cleanup_err Secondary c-frontend-core cleanup status.
 * @return `primary_err` if non-`UI_ERROR_NONE`, else mapped `cleanup_err`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_error_coalesce_cfc(ui_error_t primary_err, cfc_error_e cleanup_err);

/**
 * @brief Coalesces a primary `ui_error_t` with a `cfc_error_e` destructor or
 * cleanup status, preserving `primary_err` when non-zero and otherwise mapping
 * `cleanup_err`.
 *
 * @param primary_err Primary UI operation error status.
 * @param cleanup_err Secondary c-frontend-core cleanup status.
 * @return `primary_err` if non-`UI_ERROR_NONE`, else mapped `cleanup_err`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_error_coalesce_cfc_destroy(ui_error_t primary_err, cfc_error_e cleanup_err);

/**
 * @brief Binds C_MULTIPLATFORM_MALLOC, C_MULTIPLATFORM_REALLOC, and
 * C_MULTIPLATFORM_FREE (including test OOM fault-injection hooks) as the
 * process-wide default cfc_allocator_t via cfc_allocator_set_default.
 *
 * @return UI_ERROR_NONE on success, or a mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_memory_bind_cfc_allocator(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_ERROR_H */
