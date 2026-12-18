/**
 * @file ds_cupertino_internal.h
 * @brief Internal palette and section renderer declarations for Cupertino HIG
 * screenshots.
 */

#ifndef DS_CUPERTINO_INTERNAL_H
#define DS_CUPERTINO_INTERNAL_H

/* clang-format off */
#include "design_system_renderer.h"
#include "rasterizer.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct cupertino_palette
 * @brief Color token palette for Apple Cupertino HIG light and dark themes.
 */
struct cupertino_palette {
  ui_color_t system_blue;    /**< Primary accent system blue */
  ui_color_t system_green;   /**< Positive / toggle active system green */
  ui_color_t system_red;     /**< Destructive action system red */
  ui_color_t system_orange;  /**< Warning / accent system orange */
  ui_color_t background;     /**< Grouped window background color */
  ui_color_t surface;        /**< Elevated card / sheet surface color */
  ui_color_t text_primary;   /**< Primary label text color */
  ui_color_t text_secondary; /**< Secondary label text color */
  ui_color_t separator;      /**< Hairline divider color */
  ui_color_t fill_tertiary;  /**< Tertiary control track fill color */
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
ui_error_t ds_cupertino_make_path(char *dest, size_t dest_sz, const char *dir,
                                  const char *filename);

/**
 * @brief Populates a Cupertino color palette for light or dark mode.
 *
 * @param is_dark Non-zero for dark mode, zero for light mode.
 * @param p Output palette structure.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if p is NULL.
 */
ui_error_t ds_cupertino_init_palette(int is_dark, struct cupertino_palette *p);

/**
 * @brief Renders Cupertino button, toggle, slider, stepper, and datepicker
 * screenshots.
 *
 * @param opts Design system rendering options.
 * @param p Initialized Cupertino palette.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t
ds_cupertino_render_controls(const struct design_system_options *opts,
                             const struct cupertino_palette *p);

/**
 * @brief Renders Cupertino dialog, sheet, navigation bar, tab bar, list,
 * search bar, and catalog overview screenshots.
 *
 * @param opts Design system rendering options.
 * @param p Initialized Cupertino palette.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t
ds_cupertino_render_nav_surfaces(const struct design_system_options *opts,
                                 const struct cupertino_palette *p);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* DS_CUPERTINO_INTERNAL_H */
