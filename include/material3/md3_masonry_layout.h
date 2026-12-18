/**
 * @file md3_masonry_layout.h
 * @brief Material 3 Waterfall Masonry Layout component wrapping
 * ui_masonry_layout_base.
 */

#ifndef MATERIAL3_MD3_MASONRY_LAYOUT_H
#define MATERIAL3_MD3_MASONRY_LAYOUT_H

/* clang-format off */
#include "ui_error.h"
#include "ui_masonry_layout_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_masonry_layout                                                        */
/* ========================================================================= */

/**
 * @struct md3_masonry_layout
 * @brief Material 3 Multi-column dynamic Masonry card layout.
 */
struct md3_masonry_layout {
  struct ui_masonry_layout_base *base; /**< base field. */
  int columns;                         /**< columns field. */
  float gutter_dp;                     /**< gutter_dp field. */
};

/**
 * @brief Creates a Material 3 Masonry Layout component.
 *
 * @param engine The UI engine context.
 * @param columns Number of columns.
 * @param out_masonry Pointer to receive the allocated masonry layout.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_masonry_layout_create(struct ui_engine *engine, int columns,
                          struct md3_masonry_layout **out_masonry);

/**
 * @brief Destroys a Material 3 Masonry Layout component.
 *
 * @param masonry The masonry layout to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_masonry_layout_destroy(struct md3_masonry_layout *masonry);

/**
 * @brief Recalculates masonry column packing and reflows cards.
 *
 * @param masonry The masonry layout.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_masonry_layout_reflow(struct md3_masonry_layout *masonry);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_MASONRY_LAYOUT_H */
