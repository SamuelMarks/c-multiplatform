/**
 * @file ui_form_validators.h
 * @brief Form validation callback signatures, built-in validators, pattern/RFC
 * email matchers, range validators, and `c-orm` column validators backed by
 * `c-frontend-core` (`cfc/form_validators.h`).
 */

#ifndef UI_FORM_VALIDATORS_H
#define UI_FORM_VALIDATORS_H

/* clang-format off */
#include "cfc/form_validators.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_signal.h"
#include "ui_thread_pool.h"
#include "ui_reactor.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Forward declaration for a form control.
 */
struct ui_form_control;

/**
 * @brief Synchronous validator function signature.
 *
 * @param control Pointer to the form control being validated.
 * @param value The current value of the control.
 * @param user_data Opaque pointer for validator state.
 * @param out_is_valid Pointer to store the validation result (1 for valid, 0
 * for invalid).
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_validator_fn)(struct ui_form_control *control,
                                      union ui_signal_payload value,
                                      void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Asynchronous validator function signature executed on a background
 * thread pool.
 *
 * @param control Pointer to the form control being validated.
 * @param value The current value of the control.
 * @param user_data Opaque pointer for validator state.
 * @param out_is_valid Pointer to store the validation result (1 for valid, 0
 * for invalid).
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_async_validator_fn)(struct ui_form_control *control,
                                            union ui_signal_payload value,
                                            void *user_data,
                                            ui_bool_t *out_is_valid);

/**
 * @brief Represents a registered synchronous validator.
 */
typedef struct ui_validator {
  ui_validator_fn fn; /**< The synchronous validator callback function. */
  void *user_data;    /**< Opaque user data for the validator. */
} ui_validator_t;

/**
 * @brief Represents a registered asynchronous validator.
 */
typedef struct ui_async_validator {
  ui_async_validator_fn
      fn;          /**< The asynchronous validator callback function. */
  void *user_data; /**< Opaque user data for the async validator. */
} ui_async_validator_t;

/**
 * @brief Standard built-in required field validator.
 *
 * @param control The form control (optional).
 * @param value The value payload.
 * @param user_data Optional custom error message override (or NULL).
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_required(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Retrieves the standard required validator function.
 *
 * @param out_fn Pointer to receive validator function.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_validators_required(ui_validator_fn *out_fn);

/**
 * @brief Standard built-in regex-subset pattern validator backed by
 * `cfc_pattern_match`.
 *
 * @param control The form control (optional).
 * @param value The value payload (`ptr_val` NUL-terminated string).
 * @param user_data String pattern to match against.
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success, or UI_ERROR_PARSE_FAILED on malformed
 * pattern syntax.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_pattern(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Retrieves the standard pattern validator function.
 *
 * @param out_fn Pointer to receive validator function.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_validators_pattern(ui_validator_fn *out_fn);

/**
 * @brief Standard built-in min length validator.
 *
 * @param control The form control (optional).
 * @param value The value payload (`ptr_val` string).
 * @param user_data Pointer to `int` representing minimum length.
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_min_length(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Retrieves the standard min length validator function.
 *
 * @param out_fn Pointer to receive validator function.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_validators_min_length(ui_validator_fn *out_fn);

/**
 * @brief Standard built-in max length validator.
 *
 * @param control The form control (optional).
 * @param value The value payload (`ptr_val` string).
 * @param user_data Pointer to `int` representing maximum length.
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_max_length(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Retrieves the standard max length validator function.
 *
 * @param out_fn Pointer to receive validator function.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_validators_max_length(ui_validator_fn *out_fn);

/**
 * @brief Built-in RFC-style email address validator backed by
 * `cfc_validator_email`.
 *
 * @param control The form control (optional).
 * @param value The value payload (`ptr_val` string).
 * @param user_data Optional custom error message override (or NULL).
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_email(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Retrieves the built-in RFC email validator function.
 *
 * @param out_fn Pointer to receive validator function.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_validators_email(ui_validator_fn *out_fn);

/**
 * @brief Built-in inclusive `int32_t` range validator backed by
 * `cfc_validator_range_int32`.
 *
 * @param control The form control (optional; `INT32` or decimal `POINTER`
 * string when `control == NULL`).
 * @param value Candidate integer payload.
 * @param user_data Non-NULL `const cfc_validator_range_int32_args_t *`.
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_range_int32(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

/**
 * @brief Built-in inclusive floating-point range validator backed by
 * `cfc_validator_range_float64`.
 *
 * @param control The form control (optional; `FLOAT32`, `INT32`, or numeric
 * string).
 * @param value Candidate numeric payload.
 * @param user_data Non-NULL `const cfc_validator_range_float64_args_t *`.
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_range_float64(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);

#ifndef CFC_NO_ROOM
/**
 * @brief Built-in `c-orm` column schema validator backed by
 * `cfc_validator_orm_column` (`c_orm_validate`).
 *
 * @param control Non-NULL form control handle.
 * @param value Candidate value payload.
 * @param user_data Non-NULL `const cfc_validator_orm_column_args_t *`.
 * @param out_is_valid Pointer to store validity result.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_validator_orm_column(
    struct ui_form_control *control, union ui_signal_payload value,
    void *user_data, ui_bool_t *out_is_valid);
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_FORM_VALIDATORS_H */
