/**
 * @file components_render_internal.h
 * @brief Shared path construction, error propagation macros, and Material 3
 * button drawing primitives for modular Material 3 screenshot renderers.
 */

#ifndef MD3_COMPONENTS_RENDER_INTERNAL_H
#define MD3_COMPONENTS_RENDER_INTERNAL_H

/* clang-format off */
#include "components_render.h"
#include "rasterizer.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Evaluates an expression returning ui_error_t and jumps to cleanup on
 * failure.
 */
#define CHECK_RC(expr)                                                         \
  do {                                                                         \
    rc = (expr);                                                               \
    if (rc != UI_ERROR_NONE) {                                                 \
      goto cleanup;                                                            \
    }                                                                          \
  } while (0)

/**
 * @brief Destroys the active canvas, immediately nulls the pointer to prevent
 * double-free, and jumps to cleanup on failure.
 */
#define DESTROY_CANVAS(canvas_ptr)                                             \
  do {                                                                         \
    rc = canvas_destroy(canvas_ptr);                                           \
    (canvas_ptr) = NULL;                                                       \
    if (rc != UI_ERROR_NONE) {                                                 \
      goto cleanup;                                                            \
    }                                                                          \
  } while (0)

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
ui_error_t md3_render_make_path(char *dest, size_t dest_sz, const char *dir,
                                const char *filename);

/**
 * @brief Draws a Material 3 elevated button onto the canvas.
 * @param c Target canvas.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param w Button width.
 * @param h Button height.
 * @param text Label string.
 * @param s Active Material 3 color scheme.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t md3_draw_btn_elevated(struct canvas *c, float x, float y, float w,
                                 float h, const char *text,
                                 const struct md3_color_scheme *s);

/**
 * @brief Draws a Material 3 filled button onto the canvas.
 * @param c Target canvas.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param w Button width.
 * @param h Button height.
 * @param text Label string.
 * @param s Active Material 3 color scheme.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t md3_draw_btn_filled(struct canvas *c, float x, float y, float w,
                               float h, const char *text,
                               const struct md3_color_scheme *s);

/**
 * @brief Draws a Material 3 filled tonal button onto the canvas.
 * @param c Target canvas.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param w Button width.
 * @param h Button height.
 * @param text Label string.
 * @param s Active Material 3 color scheme.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t md3_draw_btn_filled_tonal(struct canvas *c, float x, float y,
                                     float w, float h, const char *text,
                                     const struct md3_color_scheme *s);

/**
 * @brief Draws a Material 3 outlined button onto the canvas.
 * @param c Target canvas.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param w Button width.
 * @param h Button height.
 * @param text Label string.
 * @param s Active Material 3 color scheme.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t md3_draw_btn_outlined(struct canvas *c, float x, float y, float w,
                                 float h, const char *text,
                                 const struct md3_color_scheme *s);

/**
 * @brief Draws a Material 3 text button onto the canvas.
 * @param c Target canvas.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param w Button width.
 * @param h Button height.
 * @param text Label string.
 * @param s Active Material 3 color scheme.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t md3_draw_btn_text(struct canvas *c, float x, float y, float w,
                             float h, const char *text,
                             const struct md3_color_scheme *s);

/** @cond */
#define make_path md3_render_make_path
#define draw_btn_elevated md3_draw_btn_elevated
#define draw_btn_filled md3_draw_btn_filled
#define draw_btn_filled_tonal md3_draw_btn_filled_tonal
#define draw_btn_outlined md3_draw_btn_outlined
#define draw_btn_text md3_draw_btn_text
/** @endcond */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MD3_COMPONENTS_RENDER_INTERNAL_H */
