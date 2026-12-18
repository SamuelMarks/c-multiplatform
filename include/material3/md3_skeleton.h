/**
 * @file md3_skeleton.h
 * @brief Material 3 Shimmer Skeleton placeholder wrapping ui_skeleton_base.
 */

#ifndef MATERIAL3_MD3_SKELETON_H
#define MATERIAL3_MD3_SKELETON_H

/* clang-format off */
#include "ui_error.h"
#include "ui_skeleton_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_skeleton                                                              */
/* ========================================================================= */

/**
 * @enum md3_skeleton_variant
 * @brief Wireframe skeleton geometry presets.
 */
enum md3_skeleton_variant {
  MD3_SKELETON_TEXT,
  MD3_SKELETON_CIRCULAR,
  MD3_SKELETON_RECTANGULAR,
  MD3_SKELETON_BUTTON_PILL
};

/**
 * @struct md3_skeleton
 * @brief Material 3 Shimmer Skeleton Placeholder component.
 */
struct md3_skeleton {
  struct ui_skeleton_base *base;     /**< base field. */
  enum md3_skeleton_variant variant; /**< variant field. */
  float width;                       /**< width field. */
  float height;                      /**< height field. */
  float shimmer_duration_ms;         /**< shimmer_duration_ms field. */
  int is_reduced_motion;             /**< is_reduced_motion field. */
};

/**
 * @brief Creates a Material 3 Skeleton component.
 *
 * @param engine The UI engine context.
 * @param variant The wireframe skeleton shape variant.
 * @param out_skeleton Pointer to receive the allocated skeleton.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_skeleton_create(struct ui_engine *engine, enum md3_skeleton_variant variant,
                    struct md3_skeleton **out_skeleton);

/**
 * @brief Destroys a Material 3 Skeleton component.
 *
 * @param skeleton The skeleton to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_skeleton_destroy(struct md3_skeleton *skeleton);

/**
 * @brief Sets skeleton dimensions.
 *
 * @param skeleton The skeleton.
 * @param width Width in dp.
 * @param height Height in dp.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_skeleton_set_size(struct md3_skeleton *skeleton, float width, float height);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SKELETON_H */
