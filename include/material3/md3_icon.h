/**
 * @file md3_icon.h
 * @brief Material 3 Variable Material Symbols Icon component wrapping
 * ui_icon_base.
 */

#ifndef MATERIAL3_MD3_ICON_H
#define MATERIAL3_MD3_ICON_H

/* clang-format off */
#include "ui_error.h"
#include "ui_icon_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_icon                                                                  */
/* ========================================================================= */

/**
 * @enum md3_icon_style
 * @brief Visual style variants for Material Symbols.
 */
enum md3_icon_style {
  MD3_ICON_OUTLINED = 0,
  MD3_ICON_FILLED = 1,
  MD3_ICON_ROUNDED = 2,
  MD3_ICON_SHARP = 3
};

/**
 * @struct md3_icon
 * @brief Material 3 Icon component wrapping ui_icon_base.
 */
struct md3_icon {
  struct ui_icon_base *base; /**< base field. */
  enum md3_icon_style style; /**< style field. */
  float size_dp;             /**< size_dp field. */
  int font_weight;           /**< font_weight field. */
  int font_fill;             /**< font_fill field. */
  int font_grade;            /**< font_grade field. */
  float optical_size;        /**< optical_size field. */
  int rtl_mirroring;         /**< rtl_mirroring field. */
  int is_semantic;           /**< is_semantic field. */
  char aria_label[128];      /**< aria_label[128] field. */
  char current_glyph[64];    /**< current_glyph[64] field. */
  char morph_target[256];    /**< morph_target[256] field. */
  float morph_progress;      /**< morph_progress field. */
  int is_morphing;           /**< is_morphing field. */
};

/**
 * @brief Creates a Material 3 Icon.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_icon Pointer to receive allocated icon.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_create(struct ui_engine *engine, struct md3_icon **out_icon);

/**
 * @brief Destroys a Material 3 Icon.
 *
 * @param icon Icon instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_destroy(struct md3_icon *icon);

/**
 * @brief Sets the symbol font style (Outlined, Filled, Rounded, Sharp).
 *
 * @param icon Icon instance.
 * @param style Symbol style variant.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_set_style(struct md3_icon *icon, enum md3_icon_style style);

/**
 * @brief Sets the glyph identifier name (e.g. "home", "search").
 *
 * @param icon Icon instance.
 * @param glyph_name Glyph name string.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_set_glyph(struct md3_icon *icon, const char *glyph_name);

/**
 * @brief Sets raw SVG path vector data fallback.
 *
 * @param icon Icon instance.
 * @param svg_path SVG path data string.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_set_svg_path(struct md3_icon *icon, const char *svg_path);

/**
 * @brief Configures variable font axis values.
 *
 * @param icon Icon instance.
 * @param weight Font weight (100 to 700).
 * @param fill Fill value (0 or 1).
 * @param grade Font grade (-25 to 200).
 * @param optical_size Optical size (20.0 to 48.0dp).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_icon_set_font_axes(
    struct md3_icon *icon, int weight, int fill, int grade, float optical_size);

/**
 * @brief Configures icon display size in DP (16, 20, 24, 32, 40, 48).
 *
 * @param icon Icon instance.
 * @param size_dp Size in DP.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_set_size(struct md3_icon *icon, float size_dp);

/**
 * @brief Configures whether icon automatically mirrors in RTL layout.
 *
 * @param icon Icon instance.
 * @param auto_mirror 1 to mirror in RTL, 0 for invariant LTR.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_icon_set_rtl_mirroring(struct md3_icon *icon, int auto_mirror);

/**
 * @brief Configures semantic vs decorative accessibility for the icon.
 *
 * @param icon Icon instance.
 * @param is_semantic 1 if icon conveys semantic meaning, 0 for decorative.
 * @param aria_label Accessible label required when semantic is 1.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_icon_set_semantic(
    struct md3_icon *icon, int is_semantic, const char *aria_label);

/**
 * @brief Performs dynamic vector icon morphing toward target SVG path.
 *
 * @param icon Icon instance.
 * @param target_svg_path Destination SVG vector path.
 * @param progress Morph interpolation progress (0.0f to 1.0f).
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_icon_morph_to(
    struct md3_icon *icon, const char *target_svg_path, float progress);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_ICON_H */
