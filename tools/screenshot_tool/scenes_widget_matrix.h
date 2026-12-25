/**
 * @file scenes_widget_matrix.h
 * @brief Multi-design-system Light & Dark widget comparison matrix scenes (8
 * interactive animations + 10 structural PNGs across Material 3 & Expressive,
 * Cupertino, and Fluent 2) captured from the real native OS window framebuffer.
 */

#ifndef SCREENSHOT_TOOL_SCENES_WIDGET_MATRIX_H
#define SCREENSHOT_TOOL_SCENES_WIDGET_MATRIX_H

/* clang-format off */
#include "native_window_capture.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @enum widget_ds_kind
 * @brief Design system selector for unified 7-column comparison matrix capture.
 */
enum widget_ds_kind {
  WIDGET_DS_MATERIAL3 = 0, /**< Google Material 3 & Material 3 Expressive */
  WIDGET_DS_CUPERTINO = 1, /**< Apple Cupertino (iOS / macOS HIG) */
  WIDGET_DS_FLUENT2 = 2    /**< Microsoft Fluent 2 */
};

/**
 * @struct widget_matrix_palette
 * @brief Unified resolved tokens for a single `(design_system, is_dark)` pair.
 */
struct widget_matrix_palette {
  enum widget_ds_kind ds;  /**< Design system identifier */
  int is_dark;             /**< Non-zero for Dark mode */
  ui_color_t bg;           /**< Scene canvas background */
  ui_color_t surface;      /**< Primary card/control surface */
  ui_color_t surface_high; /**< Elevated / modal / active pill surface */
  ui_color_t primary;      /**< Brand / primary accent fill */
  ui_color_t on_primary;   /**< Foreground on primary fill */
  ui_color_t tonal;        /**< Secondary / tonal / subtle accent fill */
  ui_color_t on_tonal;     /**< Foreground on tonal container */
  ui_color_t text;         /**< Primary foreground text */
  ui_color_t subtext;      /**< Secondary / supporting text */
  ui_color_t border;       /**< Outline / hairline stroke */
  ui_color_t success;      /**< Positive / SystemGreen / Success color */
  ui_color_t warning;      /**< Warning / amber color */
  ui_color_t danger;       /**< Error / SystemRed / Danger color */
};

/**
 * @brief Resolves `widget_matrix_palette` from the real C89 token generators
 * (`md3_color_scheme_create`, Cupertino HIG tokens, `fluent2_palette_init`).
 *
 * @param ds Target design system.
 * @param is_dark Non-zero for Dark mode.
 * @param out_pal Destination palette.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t widget_matrix_init_palette(enum widget_ds_kind ds, int is_dark,
                                      struct widget_matrix_palette *out_pal);

/**
 * @brief Records all 8 clean interactive widget animations (`.gif` + lossless
 * `.webp`) for `(ds, is_dark)` into `theme_dir` (`<base>/<system>/<theme>`).
 *
 * @param sess Active native OS window capture session.
 * @param ds Target design system.
 * @param is_dark Non-zero for Dark mode.
 * @param theme_dir Output directory (e.g. `.../material3/light`).
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t scenes_render_widget_animations(struct native_capture_session *sess,
                                           enum widget_ds_kind ds, int is_dark,
                                           const char *theme_dir);

/**
 * @brief Captures all 10 crisp structural widget `.png`s (including
 * `catalog_overview.png`) for `(ds, is_dark)` from the real native OS window
 * framebuffer into `theme_dir` (`<base>/<system>/<theme>`).
 *
 * @param sess Active native OS window capture session.
 * @param ds Target design system.
 * @param is_dark Non-zero for Dark mode.
 * @param theme_dir Output directory (e.g. `.../material3/light`).
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t scenes_render_widget_statics(struct native_capture_session *sess,
                                        enum widget_ds_kind ds, int is_dark,
                                        const char *theme_dir);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SCREENSHOT_TOOL_SCENES_WIDGET_MATRIX_H */
