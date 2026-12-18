/**
 * @file md3_stepper.h
 * @brief Material 3 Stepper and Step workflow component wrapping
 * ui_stepper_base.
 */

#ifndef MATERIAL3_MD3_STEPPER_H
#define MATERIAL3_MD3_STEPPER_H

/* clang-format off */
#include "ui_error.h"
#include "ui_stepper_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_stepper & md3_step                                                    */
/* ========================================================================= */

/**
 * @enum md3_stepper_orientation
 * @brief Direction layout for stepper workflow.
 */
enum md3_stepper_orientation {
  MD3_STEPPER_HORIZONTAL = 0,
  MD3_STEPPER_VERTICAL = 1
};

/**
 * @struct md3_step
 * @brief Step configuration item inside a Material 3 stepper.
 */
struct md3_step {
  char step_id[64];                 /**< step_id[64] field. */
  char title[128];                  /**< title[128] field. */
  char subtitle[128];               /**< subtitle[128] field. */
  enum ui_stepper_step_state state; /**< state field. */
  int is_editable;                  /**< is_editable field. */
};

/**
 * @struct md3_stepper
 * @brief Material 3 Stepper wrapping ui_stepper_base.
 */
struct md3_stepper {
  struct ui_stepper_base *base;             /**< base field. */
  enum ui_stepper_mode mode;                /**< mode field. */
  enum md3_stepper_orientation orientation; /**< orientation field. */
  struct md3_step steps[32];                /**< steps[32] field. */
  size_t step_count;                        /**< step_count field. */
  int active_index;                         /**< active_index field. */
  ui_stepper_validate_t validate_hook;      /**< validate_hook field. */
  void *validate_user_data;                 /**< validate_user_data field. */
};

/**
 * @brief Creates a Material 3 Stepper.
 *
 * @param engine Pointer to ui_engine instance.
 * @param mode Progression mode (linear or non-linear).
 * @param orientation Horizontal or vertical layout orientation.
 * @param out_stepper Pointer to receive allocated stepper.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_stepper_create(
    struct ui_engine *engine, enum ui_stepper_mode mode,
    enum md3_stepper_orientation orientation, struct md3_stepper **out_stepper);

/**
 * @brief Destroys a Material 3 Stepper.
 *
 * @param stepper Stepper instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_destroy(struct md3_stepper *stepper);

/**
 * @brief Adds a step to the stepper workflow.
 *
 * @param stepper Stepper instance.
 * @param step_id Unique step identifier string.
 * @param title Step title headline text.
 * @param subtitle Optional step subtitle supporting text.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_add_step(struct md3_stepper *stepper, const char *step_id,
                     const char *title, const char *subtitle);

/**
 * @brief Sets step state (Default, Active, Completed, Error).
 *
 * @param stepper Stepper instance.
 * @param step_index Step 0-based index.
 * @param state State enum to set.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_set_step_state(struct md3_stepper *stepper, int step_index,
                           enum ui_stepper_step_state state);

/**
 * @brief Gets step state.
 *
 * @param stepper Stepper instance.
 * @param step_index Step 0-based index.
 * @param out_state Pointer to receive step state.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_get_step_state(const struct md3_stepper *stepper, int step_index,
                           enum ui_stepper_step_state *out_state);

/**
 * @brief Sets currently active step index.
 *
 * @param stepper Stepper instance.
 * @param index Target active index.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_set_active_index(struct md3_stepper *stepper, int index);

/**
 * @brief Gets currently active step index.
 *
 * @param stepper Stepper instance.
 * @param out_index Pointer to receive active index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_get_active_index(const struct md3_stepper *stepper, int *out_index);

/**
 * @brief Advances to next step adhering to validation constraints.
 *
 * @param stepper Stepper instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_next_step(struct md3_stepper *stepper);

/**
 * @brief Navigates back to previous step.
 *
 * @param stepper Stepper instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_stepper_prev_step(struct md3_stepper *stepper);

/**
 * @brief Sets step validation hook.
 *
 * @param stepper Stepper instance.
 * @param hook Validation function pointer.
 * @param user_data User data passed to hook.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_stepper_set_validate_hook(
    struct md3_stepper *stepper, ui_stepper_validate_t hook, void *user_data);

/**
 * @brief Sets whether a specific step is editable when revisited.
 *
 * @param stepper Stepper instance.
 * @param step_index Step 0-based index.
 * @param editable 1 if editable, 0 if locked.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_stepper_set_editable(
    struct md3_stepper *stepper, int step_index, int editable);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_STEPPER_H */
