/**
 * @file ui_stepper_base.h
 * @brief Stepper base component declarations with multi-step validated form
 * wizard (`cfc_wizard_t`) integration.
 *
 * @defgroup StepperBase Stepper Base
 * @brief Base implementation for multi-step workflow and form wizard
 * components.
 * @{
 */

#ifndef UI_STEPPER_BASE_H
#define UI_STEPPER_BASE_H

/* clang-format off */
#include "cfc/form_wizard.h"
#include "ui_error.h"
#include "ui_component.h"
#include "ui_form_group.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque structure for a signal.
 */
struct ui_signal;

/**
 * @brief Opaque structure representing the stepper base.
 */
struct ui_stepper_base;

/**
 * @brief Mode of the stepper progression.
 */
enum ui_stepper_mode {
  UI_STEPPER_MODE_LINEAR,    /**< Must complete steps sequentially. */
  UI_STEPPER_MODE_NON_LINEAR /**< Can navigate freely to any step. */
};

/**
 * @brief Individual state of a step.
 */
enum ui_stepper_step_state {
  UI_STEPPER_STEP_STATE_DEFAULT,   /**< Default step state. */
  UI_STEPPER_STEP_STATE_ACTIVE,    /**< Currently active step. */
  UI_STEPPER_STEP_STATE_COMPLETED, /**< Successfully completed step. */
  UI_STEPPER_STEP_STATE_ERROR      /**< Step containing an error. */
};

/**
 * @brief Callback to validate if a step can be navigated away from
 * successfully.
 *
 * @param stepper The stepper instance.
 * @param step_index The index of the step being validated.
 * @param user_data Opaque user data.
 * @return 1 if valid (can proceed), 0 if invalid (block progression).
 */
typedef int (*ui_stepper_validate_t)(struct ui_stepper_base *stepper,
                                     int step_index, void *user_data);

/**
 * @brief Creates a new unstyled stepper base component.
 *
 * @param out_stepper Pointer to receive the allocated stepper base.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_create(struct ui_stepper_base **out_stepper);

/**
 * @brief Destroys a stepper base component.
 *
 * @param stepper The stepper component to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_destroy(struct ui_stepper_base *stepper);

/**
 * @brief Sets the progression mode (linear or non-linear).
 * Default is UI_STEPPER_MODE_LINEAR.
 *
 * @param stepper The stepper.
 * @param mode The progression mode.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_set_mode(
    struct ui_stepper_base *stepper, enum ui_stepper_mode mode);

/**
 * @brief Sets the validation callback for linear progression.
 *
 * @param stepper The stepper.
 * @param hook The validation function.
 * @param user_data Opaque user data.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_set_validate_hook(struct ui_stepper_base *stepper,
                                  ui_stepper_validate_t hook, void *user_data);

/**
 * @brief Adds a new step to the stepper.
 * The component takes ownership of header_node and content_node.
 *
 * @param stepper The stepper component.
 * @param step_id A unique string identifier for the step.
 * @param header_node The DOM node representing the step's header/label.
 * @param content_node The DOM node representing the step's content panel.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_add_step(
    struct ui_stepper_base *stepper, const char *step_id,
    struct ui_dom_node *header_node, struct ui_dom_node *content_node);

/**
 * @brief Adds a validated form-wizard step backed by `cfc_wizard_t`
 * (`cfc_wizard_add_page`). Forward progression in `UI_STEPPER_MODE_LINEAR`
 * automatically validates `form_group`, marks all fields touched and sets the
 * step state to `UI_STEPPER_STEP_STATE_ERROR` with `UI_ERROR_VALIDATION_FAILED`
 * when invalid!
 *
 * @param stepper The stepper component.
 * @param step_id Non-empty unique step identifier string.
 * @param header_node DOM node representing the step's header/label.
 * @param content_node DOM node representing the step's content panel.
 * @param form_group Non-NULL reactive `ui_form_group_t *` validating this step.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_add_wizard_step(
    struct ui_stepper_base *stepper, const char *step_id,
    struct ui_dom_node *header_node, struct ui_dom_node *content_node,
    ui_form_group_t *form_group);

/**
 * @brief Checks whether a wizard-backed stepper has completed its final step.
 *
 * @param stepper Non-NULL stepper component.
 * @param out_complete Non-NULL output receiving `UI_TRUE` after `next_step`
 * validates and completes the final wizard page.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_is_wizard_complete(
    const struct ui_stepper_base *stepper, ui_bool_t *out_complete);

/**
 * @brief Resets all registered wizard form groups, rewinds `active_index` to
 * `0`, clears completion state, and refreshes step DOM attributes.
 *
 * @param stepper Non-NULL wizard-backed stepper component.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_reset_wizard(struct ui_stepper_base *stepper);

/**
 * @brief Retrieves the underlying `cfc_wizard_t *` instance when wizard steps
 * have been added (NULL if no wizard steps were added).
 *
 * @param stepper Non-NULL stepper component.
 * @param out_wizard Non-NULL output receiving `cfc_wizard_t *` or NULL.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_get_wizard(
    const struct ui_stepper_base *stepper, cfc_wizard_t **out_wizard);

/**
 * @brief Attempts to set the active step by index.
 *
 * @param stepper The stepper.
 * @param index The target step index.
 * @return UI_ERROR_NONE on success, UI_ERROR_VALIDATION_FAILED if wizard form
 * validation blocks, or UI_ERROR_UNKNOWN if `validate_hook` blocks.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_set_active_index(struct ui_stepper_base *stepper, int index);

/**
 * @brief Gets the currently active step index.
 *
 * @param stepper The stepper.
 * @param out_index Pointer to receive the active index.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_get_active_index(
    const struct ui_stepper_base *stepper, int *out_index);

/**
 * @brief Sets the explicit state of a step.
 *
 * @param stepper The stepper.
 * @param index The step index.
 * @param state The target state.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_set_step_state(struct ui_stepper_base *stepper, int index,
                               enum ui_stepper_step_state state);

/**
 * @brief Gets the state of a specific step.
 *
 * @param stepper The stepper.
 * @param index The step index.
 * @param out_state Pointer to receive the state.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_get_step_state(const struct ui_stepper_base *stepper, int index,
                               enum ui_stepper_step_state *out_state);

/**
 * @brief Advances to the next step (or completes the final wizard step when
 * wizard-backed), evaluating validation hooks and `cfc_wizard_t` rules.
 *
 * @param stepper The stepper.
 * @return UI_ERROR_NONE on success, UI_ERROR_VALIDATION_FAILED if wizard
 * validation blocks, UI_ERROR_UNKNOWN if `validate_hook` blocks, or
 * UI_ERROR_OUT_OF_BOUNDS.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_next_step(struct ui_stepper_base *stepper);

/**
 * @brief Goes back to the previous step.
 *
 * @param stepper The stepper.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_BOUNDS.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_stepper_base_prev_step(struct ui_stepper_base *stepper);

/**
 * @brief Gets the underlying UI component.
 *
 * @param stepper The stepper component.
 * @param out_component Pointer to receive the underlying component.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_get_component(
    struct ui_stepper_base *stepper, struct ui_component **out_component);

/**
 * @brief Binds the active state/index to a signal.
 *
 * @param widget The stepper widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_stepper_base_bind_active_index(
    struct ui_stepper_base *widget, struct ui_signal *signal);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_STEPPER_BASE_H */

/** @} */
