/**
 * @file md3_swipe_action.h
 * @brief Material 3 Swipe-to-Action container wrapping ui_swipe_action_base.
 */

#ifndef MATERIAL3_MD3_SWIPE_ACTION_H
#define MATERIAL3_MD3_SWIPE_ACTION_H

/* clang-format off */
#include "ui_error.h"
#include "ui_swipe_action_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_swipe_action                                                          */
/* ========================================================================= */

/**
 * @struct md3_swipe_action
 * @brief Material 3 Swipe Action container for list items and cards.
 */
struct md3_swipe_action {
  struct ui_swipe_action_base base; /**< base field. */
  float threshold_ratio;            /**< threshold_ratio field. */
  int is_dismissed;                 /**< is_dismissed field. */
};

/**
 * @brief Creates a Material 3 Swipe Action component.
 *
 * @param engine The UI engine context.
 * @param out_action Pointer to receive the allocated swipe action.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_swipe_action_create(
    struct ui_engine *engine, struct md3_swipe_action **out_action);

/**
 * @brief Destroys a Material 3 Swipe Action component.
 *
 * @param action The swipe action to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_swipe_action_destroy(struct md3_swipe_action *action);

/**
 * @brief Updates the swipe drag gesture delta.
 *
 * @param action The swipe action.
 * @param delta_x Pointer horizontal displacement.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_swipe_action_update(struct md3_swipe_action *action, float delta_x);

/**
 * @brief Commits the swipe gesture on release.
 *
 * @param action The swipe action.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_swipe_action_commit(struct md3_swipe_action *action);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SWIPE_ACTION_H */
