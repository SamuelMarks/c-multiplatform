/**
 * @file ds_fluent2_internal.h
 * @brief Internal palette and section renderer declarations for Microsoft
 * Fluent 2 screenshots.
 */

#ifndef DS_FLUENT2_INTERNAL_H
#define DS_FLUENT2_INTERNAL_H

/* clang-format off */
#include "design_system_renderer.h"
#include "rasterizer.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct fluent2_palette
 * @brief Color token palette for Microsoft Fluent 2 light and dark themes.
 */
struct fluent2_palette {
  ui_color_t brand;          /**< Primary brand accent color */
  ui_color_t brand_hover;    /**< Hover brand accent color */
  ui_color_t background;     /**< Canvas background color */
  ui_color_t surface;        /**< Card / dialog surface color */
  ui_color_t stroke;         /**< Control border stroke color */
  ui_color_t text_primary;   /**< Primary foreground text color */
  ui_color_t text_secondary; /**< Secondary foreground text color */
  ui_color_t neutral_subtle; /**< Subtle neutral fill color */
  ui_color_t status_success; /**< Positive / success indicator color */
  ui_color_t status_error;   /**< Error / danger indicator color */
};

/**
 * @brief Joins a directory and filename into a destination path buffer.
 *
 * @param dest Destination path buffer.
 * @param dest_sz Capacity of dest in bytes.
 * @param dir Directory path string.
 * @param filename File name string.
 * @return UI_ERROR_NONE on success, or an error code on invalid arguments or
 * overflow.
 */
ui_error_t ds_fluent2_make_path(char *dest, size_t dest_sz, const char *dir,
                                const char *filename);

/**
 * @brief Populates a Fluent 2 color palette for light or dark mode.
 *
 * @param is_dark Non-zero for dark mode, zero for light mode.
 * @param p Output palette structure.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if p is NULL.
 */
ui_error_t ds_fluent2_init_palette(int is_dark, struct fluent2_palette *p);

/**
 * @brief Renders Fluent 2 button, checkbox, switch, and slider control
 * screenshots.
 *
 * @param opts Design system rendering options.
 * @param p Initialized Fluent 2 palette.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t ds_fluent2_render_controls(const struct design_system_options *opts,
                                      const struct fluent2_palette *p);

/**
 * @brief Renders Fluent 2 acrylic card, flyout dialog, info bar, datagrid,
 * tab list, progress ring, and catalog overview screenshots.
 *
 * @param opts Design system rendering options.
 * @param p Initialized Fluent 2 palette.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t
ds_fluent2_render_nav_surfaces(const struct design_system_options *opts,
                               const struct fluent2_palette *p);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* DS_FLUENT2_INTERNAL_H */
