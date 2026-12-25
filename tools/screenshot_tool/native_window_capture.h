/**
 * @file native_window_capture.h
 * @brief Real native OS window (`NSWindow`, `HWND`, X11/Wayland `Window`)
 * OpenGL framebuffer capture, W3C CSS layout solver helper, anti-aliased
 * polygon/squircle tessellation, and GIF/WebP animation recorder.
 */

#ifndef SCREENSHOT_TOOL_NATIVE_WINDOW_CAPTURE_H
#define SCREENSHOT_TOOL_NATIVE_WINDOW_CAPTURE_H

/* clang-format off */
#include "gif_encoder.h"
#include "rasterizer.h"
#include "ui_cssom_view.h"
#include "ui_error.h"
#include "ui_font_manager.h"
#include "ui_renderer.h"
#include "ui_window_backend.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Opaque active native OS window + OpenGL capture session. */
struct native_capture_session;

/**
 * @brief Callback invoked per animation frame to render at normalized/elapsed
 * time into `frame_canvas` prior to native OS window GPU presentation and
 * `glReadPixels` capture.
 *
 * @param frame_index Zero-based frame index (`0 .. frame_count - 1`).
 * @param frame_count Total frame count (`> 0`).
 * @param elapsed_s Elapsed animation time in seconds (`frame_index * dt_s`).
 * @param frame_canvas Pre-allocated RGBA canvas sized `(width x height)`.
 * @param user_data Opaque scene state pointer.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*native_capture_frame_fn)(int frame_index, int frame_count,
                                              float elapsed_s,
                                              struct canvas *frame_canvas,
                                              void *user_data);

/**
 * @brief Probes system font directories across macOS, Windows, and Linux and
 * loads a crisp scalable TrueType UI font into both `rasterizer_load_font` and
 * optional `font_mgr`.
 *
 * @param font_mgr Optional `ui_font_manager` instance (may be NULL).
 * @param out_font Optional output receiving loaded `ui_font` when `font_mgr` is
 * non-NULL.
 * @return UI_ERROR_NONE on success, or UI_ERROR_NOT_FOUND if no TTF was found.
 */
ui_error_t native_capture_load_system_font(struct ui_font_manager *font_mgr,
                                           struct ui_font **out_font);

/**
 * @brief Opens a real native OS window (`NSWindow`, `HWND`, X11/Wayland
 * `Window`, or Web canvas), initializes `ui_renderer_gles2`, and loads the
 * system TrueType font.
 *
 * @param title Native OS window title string.
 * @param max_width Window framebuffer width (`>=` largest scene width).
 * @param max_height Window framebuffer height (`>=` largest scene height).
 * @param allow_headless_fallback Non-zero ONLY in headless CI unit tests when
 * no display server is attached; pass `0` for real screenshot generation.
 * @param out_session Receives the initialized capture session.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t native_capture_open(const char *title, int max_width, int max_height,
                               int allow_headless_fallback,
                               struct native_capture_session **out_session);

/**
 * @brief Destroys the native OS window, GLES2 renderer, and loaded font state.
 *
 * @param sess Capture session to close.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t native_capture_close(struct native_capture_session *sess);

/**
 * @brief Uploads `c` into the live native OS window's OpenGL context, renders
 * and flushes the hardware backbuffer, reads back the real window pixels via
 * `glReadPixels`, flips scanlines top-down into `out_rgba`, pumps OS events,
 * and swaps window buffers.
 *
 * @param sess Active native window capture session.
 * @param c Source scene canvas (`width <= max_width`, `height <= max_height`).
 * @param out_rgba Pre-allocated top-down RGBA8888 output (`w * h * 4` bytes).
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t
native_capture_present_and_read_rgba(struct native_capture_session *sess,
                                     const struct canvas *c,
                                     unsigned char *out_rgba);

/**
 * @brief Presents `c` inside the real native OS window, captures its live
 * framebuffer via `glReadPixels`, and writes the captured PNG to `png_path`.
 *
 * @param sess Active native window capture session.
 * @param c Scene canvas to present and capture.
 * @param png_path Destination `.png` path.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t native_capture_save_png(struct native_capture_session *sess,
                                   const struct canvas *c,
                                   const char *png_path);

/**
 * @brief Steps an animated scene across `frame_count` frames inside the real
 * native OS window, capturing every frame via `glReadPixels` into a looping
 * GIF89a file (`gif_path`) and, when `img2webp` is installed on the host, an
 * accompanying lossless 32-bit animated `.webp` sibling file.
 *
 * @param sess Active native window capture session.
 * @param width Scene width in pixels.
 * @param height Scene height in pixels.
 * @param frame_count Number of frames (`> 0`).
 * @param delay_cs Per-frame delay in centiseconds (e.g. `3` = 30ms / ~33 FPS,
 * `2` = 20ms / 50 FPS).
 * @param frame_cb Per-frame scene render callback.
 * @param user_data Opaque context forwarded to `frame_cb`.
 * @param gif_path Destination `.gif` file path.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t native_capture_record_animation(struct native_capture_session *sess,
                                           int width, int height,
                                           int frame_count, int delay_cs,
                                           native_capture_frame_fn frame_cb,
                                           void *user_data,
                                           const char *gif_path);

/**
 * @brief Constructs a W3C DOM tree (`#root` + `#child_ids[0..n-1]`), parses
 * `css_text` via `ui_css_parse_stylesheet`, solves Flexbox/Grid/Block layout
 * via `ui_layout_tree_generate` + `ui_layout_solve_viewport`, and queries each
 * child's `ui_dom_rect` via `ui_cssom_view_get_bounding_client_rect`.
 *
 * @param css_text Valid CSS stylesheet text defining `#root` and child rules.
 * @param child_ids Array of `child_count` element ID strings.
 * @param child_count Number of child elements (`> 0`).
 * @param viewport_w Viewport width in pixels.
 * @param viewport_h Viewport height in pixels.
 * @param out_rects Output array receiving `child_count` solved rects.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t native_capture_solve_css_boxes(const char *css_text,
                                          const char *const *child_ids,
                                          size_t child_count, float viewport_w,
                                          float viewport_h,
                                          struct ui_dom_rect *out_rects);

/**
 * @brief Rasterizes an anti-aliased closed polygon (`pts_xy` of `pt_count`
 * `(x, y)` pairs) with optional outline stroke (used for 64-vertex Material 3
 * Expressive shape morphs and continuous Lamé squircles).
 *
 * @param c Destination canvas.
 * @param pts_xy Interleaved `[x0, y0, x1, y1, ...]` coordinates.
 * @param pt_count Number of vertices (`>= 3`).
 * @param fill_color ARGB fill color (`alpha == 0` skips fill).
 * @param stroke_width Outline stroke thickness in pixels (`<= 0` skips stroke).
 * @param stroke_color ARGB stroke color.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t native_capture_draw_polygon_aa(struct canvas *c, const float *pts_xy,
                                          size_t pt_count,
                                          ui_color_t fill_color,
                                          float stroke_width,
                                          ui_color_t stroke_color);

/**
 * @brief Evaluates `cupertino_squircle_point_at` around 64 polar angles to draw
 * a genuine Apple continuous-curvature Lamé superellipse (`|x/a|^n + |y/b|^n =
 * 1`) or G2 squircle box on `c`.
 *
 * @param c Destination canvas.
 * @param x Top-left X coordinate.
 * @param y Top-left Y coordinate.
 * @param w Width in pixels.
 * @param h Height in pixels.
 * @param corner_radius Nominal corner radius in pixels.
 * @param fill_color ARGB fill color.
 * @param stroke_width Optional border width (`0` for none).
 * @param stroke_color Optional border ARGB color.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t native_capture_draw_squircle(struct canvas *c, float x, float y,
                                        float w, float h, float corner_radius,
                                        ui_color_t fill_color,
                                        float stroke_width,
                                        ui_color_t stroke_color);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SCREENSHOT_TOOL_NATIVE_WINDOW_CAPTURE_H */
