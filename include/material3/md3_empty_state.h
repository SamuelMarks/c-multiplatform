/**
 * @file md3_empty_state.h
 * @brief Material 3 Empty State presentation component wrapping
 * ui_empty_state_base.
 */

#ifndef MATERIAL3_MD3_EMPTY_STATE_H
#define MATERIAL3_MD3_EMPTY_STATE_H

/* clang-format off */
#include "ui_empty_state_base.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_empty_state                                                           */
/* ========================================================================= */

/**
 * @struct md3_empty_state
 * @brief Material 3 Empty State layout container.
 */
struct md3_empty_state {
  struct ui_empty_state_base *base; /**< base field. */
  char title[128];                  /**< title[128] field. */
  char description[256];            /**< description[256] field. */
  char primary_action_label[64];    /**< primary_action_label[64] field. */
};

/**
 * @brief Creates a Material 3 Empty State component.
 *
 * @param engine The UI engine context.
 * @param out_empty_state Pointer to receive the allocated empty state.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_empty_state_create(
    struct ui_engine *engine, struct md3_empty_state **out_empty_state);

/**
 * @brief Destroys a Material 3 Empty State component.
 *
 * @param empty_state The empty state to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_empty_state_destroy(struct md3_empty_state *empty_state);

/**
 * @brief Sets headline title and supporting description on empty state.
 *
 * @param empty_state The empty state.
 * @param title Headline title.
 * @param description Supporting text description.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_empty_state_set_content(struct md3_empty_state *empty_state,
                            const char *title, const char *description);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_EMPTY_STATE_H */
