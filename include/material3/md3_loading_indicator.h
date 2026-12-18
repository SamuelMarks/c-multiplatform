/**
 * @file md3_loading_indicator.h
 * @brief Material 3 Expressive Loading Indicator component wrapping
 * ui_progress_base.
 */

#ifndef MATERIAL3_MD3_LOADING_INDICATOR_H
#define MATERIAL3_MD3_LOADING_INDICATOR_H

/* clang-format off */
#include "ui_error.h"
#include "ui_progress_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_loading_indicator                                                     */
/* ========================================================================= */

/**
 * @enum md3_loading_indicator_style
 * @brief Container presentation style for Material 3 Loading Indicator.
 */
enum md3_loading_indicator_style {
  MD3_LOADING_INDICATOR_CONTAINED = 0,
  MD3_LOADING_INDICATOR_UNCONTAINED = 1
};

/**
 * @enum md3_loading_indicator_size
 * @brief Size dimensions for Material 3 Loading Indicator.
 */
enum md3_loading_indicator_size {
  MD3_LOADING_INDICATOR_SIZE_COMPACT = 0,  /**< 24dp */
  MD3_LOADING_INDICATOR_SIZE_STANDARD = 1, /**< 48dp */
  MD3_LOADING_INDICATOR_SIZE_LARGE = 2     /**< 72dp */
};

/**
 * @struct md3_loading_indicator
 * @brief Material 3 Expressive Loading Indicator wrapping ui_progress_base.
 */
struct md3_loading_indicator {
  struct ui_progress_base *base;          /**< base field. */
  enum md3_loading_indicator_style style; /**< style field. */
  enum md3_loading_indicator_size size;   /**< size field. */
  float progress;                         /**< progress field. */
  int shape_stage;                        /**< shape_stage field. */
  int is_reduced_motion;                  /**< is_reduced_motion field. */
  float pulse_opacity;                    /**< pulse_opacity field. */
};

/**
 * @brief Creates a Material 3 Expressive Loading Indicator.
 *
 * @param engine Pointer to ui_engine instance.
 * @param style Contained or uncontained visual style.
 * @param out_indicator Pointer to receive allocated indicator.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_loading_indicator_create(
    struct ui_engine *engine, enum md3_loading_indicator_style style,
    struct md3_loading_indicator **out_indicator);

/**
 * @brief Destroys a Material 3 Loading Indicator.
 *
 * @param indicator Loading indicator to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_loading_indicator_destroy(struct md3_loading_indicator *indicator);

/**
 * @brief Sets indicator size (Compact, Standard, Large).
 *
 * @param indicator Loading indicator instance.
 * @param size Target size enum.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_loading_indicator_set_size(struct md3_loading_indicator *indicator,
                               enum md3_loading_indicator_size size);

/**
 * @brief Sets reduced motion mode for loading indicator.
 *
 * @param indicator Loading indicator instance.
 * @param enabled 1 for reduced motion (opacity pulsing), 0 for shape morphing.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_loading_indicator_set_reduced_motion(
    struct md3_loading_indicator *indicator, int enabled);

/**
 * @brief Advances loading indicator animation state by elapsed time.
 *
 * @param indicator Loading indicator instance.
 * @param elapsed_s Elapsed time in seconds.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_loading_indicator_update(
    struct md3_loading_indicator *indicator, float elapsed_s);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_LOADING_INDICATOR_H */
