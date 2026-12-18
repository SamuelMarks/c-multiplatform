/**
 * @file rasterizer_internal.h
 * @brief Internal pixel-blending helpers shared across software rasterizer
 * translation units.
 */

#ifndef MD3_RASTERIZER_INTERNAL_H
#define MD3_RASTERIZER_INTERNAL_H

/* clang-format off */
#include "rasterizer.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Alpha-blends a source pixel into the target canvas buffer.
 *
 * @param c Target canvas.
 * @param x Destination X coordinate.
 * @param y Destination Y coordinate.
 * @param sr Source red component.
 * @param sg Source green component.
 * @param sb Source blue component.
 * @param cov Coverage factor in [0, 1].
 * @param alpha_mult Source alpha multiplier in [0, 1].
 * @return UI_ERROR_NONE on success.
 */
ui_error_t rasterizer_blend_pixel(struct canvas *c, int x, int y,
                                  unsigned char sr, unsigned char sg,
                                  unsigned char sb, float cov,
                                  float alpha_mult);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MD3_RASTERIZER_INTERNAL_H */
