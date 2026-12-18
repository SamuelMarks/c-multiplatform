/**
 * @file md3_aspect_ratio.h
 * @brief Material 3 Aspect Ratio containment box wrapping ui_aspect_ratio_base.
 */

#ifndef MATERIAL3_MD3_ASPECT_RATIO_H
#define MATERIAL3_MD3_ASPECT_RATIO_H

/* clang-format off */
#include "ui_aspect_ratio_base.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_aspect_ratio                                                          */
/* ========================================================================= */

/**
 * @struct md3_aspect_ratio
 * @brief Material 3 Strict Aspect Ratio container.
 */
struct md3_aspect_ratio {
  struct ui_aspect_ratio_base *base; /**< base field. */
  float ratio;                       /**< ratio field. */
};

/**
 * @brief Creates a Material 3 Aspect Ratio component.
 *
 * @param engine The UI engine context.
 * @param ratio Target aspect ratio (width / height, e.g. 16.0f / 9.0f).
 * @param out_aspect_ratio Pointer to receive the allocated aspect ratio handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_aspect_ratio_create(struct ui_engine *engine, float ratio,
                        struct md3_aspect_ratio **out_aspect_ratio);

/**
 * @brief Destroys a Material 3 Aspect Ratio component.
 *
 * @param aspect_ratio The aspect ratio component to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_aspect_ratio_destroy(struct md3_aspect_ratio *aspect_ratio);

/**
 * @brief Sets the aspect ratio.
 *
 * @param aspect_ratio The aspect ratio component.
 * @param ratio New ratio (width / height).
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_aspect_ratio_set_ratio(struct md3_aspect_ratio *aspect_ratio, float ratio);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_ASPECT_RATIO_H */
