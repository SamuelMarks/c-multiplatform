/**
 * @file md3_coachmark.h
 * @brief Material 3 Coachmark Guided Tour component wrapping ui_coachmark_tour.
 */

#ifndef MATERIAL3_MD3_COACHMARK_H
#define MATERIAL3_MD3_COACHMARK_H

/* clang-format off */
#include "ui_coachmark_base.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_coachmark                                                             */
/* ========================================================================= */

/**
 * @struct md3_coachmark
 * @brief Material 3 Coachmark Guided Tour wrapping ui_coachmark_tour.
 */
struct md3_coachmark {
  struct ui_coachmark_tour *base;  /**< base field. */
  struct ui_dom_node *target_node; /**< target_node field. */
  char title[128];                 /**< title[128] field. */
  char description[256];           /**< description[256] field. */
  int current_step;                /**< current_step field. */
  int total_steps;                 /**< total_steps field. */
  int is_active;                   /**< is_active field. */
};

/**
 * @brief Creates a Material 3 Coachmark guided tour element.
 *
 * @param engine Pointer to ui_engine instance.
 * @param target_node Target DOM node element to spotlight.
 * @param out_coachmark Pointer to receive allocated coachmark.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_coachmark_create(struct ui_engine *engine, struct ui_dom_node *target_node,
                     struct md3_coachmark **out_coachmark);

/**
 * @brief Destroys a Coachmark tour element.
 *
 * @param coachmark Coachmark to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_coachmark_destroy(struct md3_coachmark *coachmark);

/**
 * @brief Sets headline, descriptive text, and step metadata.
 *
 * @param coachmark Coachmark instance.
 * @param title Step headline text.
 * @param description Detailed description text.
 * @param step_index Current 0-based step index.
 * @param total_steps Total steps in guided walkthrough.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_coachmark_set_content(
    struct md3_coachmark *coachmark, const char *title, const char *description,
    int step_index, int total_steps);

/**
 * @brief Activates the spotlight overlay and pulsing beacon ring.
 *
 * @param coachmark Coachmark instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_coachmark_start(struct md3_coachmark *coachmark);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_COACHMARK_H */
