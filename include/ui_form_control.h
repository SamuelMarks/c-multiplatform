/**
 * @file ui_form_control.h
 * @brief Core reactive form control definitions backed by `c-frontend-core`
 * (`cfc/form_control.h`) with keystroke debounce, ticketed async validation,
 * rich validator error messages, and two-way `cfc_cva_t` binding.
 */

#ifndef UI_FORM_CONTROL_H
#define UI_FORM_CONTROL_H

/* clang-format off */
#include "cfc/form_control.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_arena.h"
#include "ui_signal.h"
#include "ui_form_validators.h"
#include "ui_control_value_accessor.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Represents the validation status of a form control, group, or array.
 */
enum ui_form_status {
  UI_FORM_STATUS_VALID = 0,   /**< Form control is valid */
  UI_FORM_STATUS_INVALID = 1, /**< Form control is invalid */
  UI_FORM_STATUS_PENDING = 2, /**< Form control validation is pending */
  UI_FORM_STATUS_DISABLED = 3 /**< Form control is disabled */
};

/**
 * @brief Opaque handle to a form control.
 */
typedef struct ui_form_control ui_form_control_t;

/**
 * @brief Creates a new form control backed by `cfc_form_control_t`.
 *
 * @param arena The arena to allocate from.
 * @param initial_value The initial value of the control.
 * @param type The type of the signal payload.
 * @param equality_fn Optional custom equality comparator.
 * @param destructor_fn Optional custom payload destructor.
 * @param mode The signal mode.
 * @param out_control The pointer to store the created form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_create(
    struct ui_arena *arena, union ui_signal_payload initial_value,
    enum ui_signal_type type, ui_equality_fn equality_fn,
    ui_destructor_fn destructor_fn, enum ui_signal_mode mode,
    ui_form_control_t **out_control);

/**
 * @brief Creates a deep-copied UTF-8 string form control
 * (`CFC_SIGNAL_TYPE_STRING`) compatible with `cfc_validator_*`,
 * `c_orm_validate` text columns, and `ui_input_base` CVA (`ptr_val` string
 * view).
 *
 * @param arena The arena to allocate from.
 * @param initial_str Initial NUL-terminated string (NULL defaults to `""`).
 * @param mode The signal mode.
 * @param out_control Output pointer receiving created string form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_create_string(
    struct ui_arena *arena, const char *initial_str, enum ui_signal_mode mode,
    ui_form_control_t **out_control);

/**
 * @brief Sets the value of the form control, updating its dirty/validation/CVA
 * state.
 *
 * @param control The form control.
 * @param new_value The new value to set.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_set_value(
    ui_form_control_t *control, union ui_signal_payload new_value);

/**
 * @brief Patches the value of the form control.
 *
 * @param control The form control.
 * @param new_value The new value to set.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_patch_value(
    ui_form_control_t *control, union ui_signal_payload new_value);

/**
 * @brief Resets the form control back to its initial value, clearing dirty,
 * touched, pending tickets, and errors, updating any bound CVA, and
 * re-validating.
 *
 * @param control The form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_reset(ui_form_control_t *control);

/**
 * @brief Marks the form control as touched.
 *
 * @param control The form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_mark_as_touched(ui_form_control_t *control);

/**
 * @brief Marks the form control as pristine (`dirty = UI_FALSE`).
 *
 * @param control The form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_mark_as_pristine(ui_form_control_t *control);

/**
 * @brief Disables the form control.
 *
 * @param control The form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_disable(ui_form_control_t *control);

/**
 * @brief Enables the form control.
 *
 * @param control The form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_enable(ui_form_control_t *control);

/**
 * @brief Gets the value signal of the form control.
 *
 * @param control The form control.
 * @param out_signal The pointer to store the signal.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_value_signal(
    ui_form_control_t *control, ui_signal_t **out_signal);

/**
 * @brief Gets the status signal of the form control (`enum ui_form_status`).
 *
 * @param control The form control.
 * @param out_signal The pointer to store the signal.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_status_signal(
    ui_form_control_t *control, ui_signal_t **out_signal);

/**
 * @brief Gets the touched signal of the form control.
 *
 * @param control The form control.
 * @param out_signal The pointer to store the signal.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_touched_signal(
    ui_form_control_t *control, ui_signal_t **out_signal);

/**
 * @brief Gets the dirty signal of the form control.
 *
 * @param control The form control.
 * @param out_signal The pointer to store the signal.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_dirty_signal(
    ui_form_control_t *control, ui_signal_t **out_signal);

/**
 * @brief Gets the errors signal of the form control (`ptr_val` to error string,
 * or NULL when valid).
 *
 * @param control The form control.
 * @param out_signal The pointer to store the signal.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_errors_signal(
    ui_form_control_t *control, ui_signal_t **out_signal);

/**
 * @brief Sets or clears the manual error string on the form control.
 *
 * @param control The form control.
 * @param error_msg The error message (or NULL to clear).
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_set_error(ui_form_control_t *control, const char *error_msg);

/**
 * @brief Retrieves the borrowed human-readable error string on the form control
 * (NULL when valid).
 *
 * @param control The form control.
 * @param out_error_msg Output pointer receiving `const char *` or NULL.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_error(
    const ui_form_control_t *control, const char **out_error_msg);

/**
 * @brief Destroys the form control.
 *
 * @param control The form control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_destroy(ui_form_control_t *control);

/**
 * @brief Adds a synchronous validator to the form control.
 *
 * @param control The form control.
 * @param validator The validator function.
 * @param user_data Opaque data for the validator.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_add_validator(
    ui_form_control_t *control, ui_validator_fn validator, void *user_data);

/**
 * @brief Adds a rich-message `cfc_validator_fn` (such as `cfc_validator_email`,
 * `cfc_validator_required`, or `cfc_validator_orm_column`) directly to the form
 * control.
 *
 * @param control The form control.
 * @param validator_fn The `cfc` synchronous validator callback.
 * @param userdata Opaque context forwarded to `validator_fn`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_add_cfc_validator(
    ui_form_control_t *control, cfc_validator_fn validator_fn, void *userdata);

/**
 * @brief Adds an asynchronous validator dispatched onto `thread_pool` and
 * marshaled back onto `reactor` with monotonic ticket staleness protection.
 *
 * @param control The form control.
 * @param validator The asynchronous validator function.
 * @param user_data Opaque data for the validator.
 * @param thread_pool The background thread pool to dispatch work to.
 * @param reactor Optional reactor to receive completion events.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_add_async_validator(
    ui_form_control_t *control, ui_async_validator_fn validator,
    void *user_data, struct ui_thread_pool *thread_pool,
    struct ui_reactor *reactor);

/**
 * @brief Configures a ticketed `cfc_async_validator_fn` on `control`.
 *
 * @param control The form control.
 * @param async_validator_fn Ticketed async initiation callback (or NULL).
 * @param userdata Opaque context forwarded to `async_validator_fn`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_set_ticketed_async_validator(
    ui_form_control_t *control, cfc_async_validator_fn async_validator_fn,
    void *userdata);

/**
 * @brief Delivers an asynchronous validation completion ticket (ignoring stale
 * tickets automatically).
 *
 * @param control The form control.
 * @param ticket_id Monotonic ticket identifier passed to `async_validator_fn`.
 * @param is_valid Non-zero if valid, 0 if invalid.
 * @param error_msg Optional error message when invalid.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_complete_async_validation(ui_form_control_t *control,
                                          ui_uint64 ticket_id,
                                          ui_bool_t is_valid,
                                          const char *error_msg);

/**
 * @brief Flushes any pending debounce timer and executes validators on
 * `control`.
 *
 * @param control The form control.
 * @param out_status Optional output receiving `enum ui_form_status`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_validate(
    ui_form_control_t *control, enum ui_form_status *out_status);

/**
 * @brief Configures keystroke validation debounce delay in milliseconds (`0`
 * validates immediately on every `set_value`).
 *
 * @param control The form control.
 * @param debounce_ms Debounce delay in milliseconds.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_set_debounce_ms(
    ui_form_control_t *control, ui_uint32 debounce_ms);

/**
 * @brief Gets the configured keystroke validation debounce delay in
 * milliseconds.
 *
 * @param control The form control.
 * @param out_debounce_ms Output receiving debounce delay in ms.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_debounce_ms(
    const ui_form_control_t *control, ui_uint32 *out_debounce_ms);

/**
 * @brief Advances `control`'s pending debounce timer by `elapsed_ms`, running
 * validation once the timer expires.
 *
 * @param control The form control.
 * @param elapsed_ms Elapsed milliseconds since previous tick.
 * @return UI_ERROR_NONE on success, or percolated validation error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_tick(ui_form_control_t *control, ui_uint32 elapsed_ms);

/**
 * @brief Binds a form control to a UI Control Value Accessor (`struct
 * ui_control_value_accessor`), bridging onto `cfc_form_control_bind_cva`.
 *
 * @param control The form control to bind.
 * @param cva The CVA interface containing callbacks and component reference.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_bind_cva(
    ui_form_control_t *control, const struct ui_control_value_accessor *cva);

/**
 * @brief Binds (or unbinds with NULL) a native `cfc_cva_t` directly to
 * `control`.
 *
 * @param control The form control to bind.
 * @param cva Native `cfc_cva_t` vtable (or NULL to unbind).
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_control_bind_cfc_cva(ui_form_control_t *control, const cfc_cva_t *cva);

/**
 * @brief Retrieves the underlying `cfc_form_control_t *` handle.
 *
 * @param control Non-NULL UI form control.
 * @param out_cfc Non-NULL output receiving `cfc_form_control_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_control_get_cfc(
    const ui_form_control_t *control, cfc_form_control_t **out_cfc);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* UI_FORM_CONTROL_H */
