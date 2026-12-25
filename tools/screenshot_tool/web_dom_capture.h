/**
 * @file web_dom_capture.h
 * @brief Semantic HTML5 Inspectable DOM + ARIA + W3C CSS Custom Properties
 * exporter for WebAssembly / headless Chromium screenshot capture.
 */

#ifndef SCREENSHOT_TOOL_WEB_DOM_CAPTURE_H
#define SCREENSHOT_TOOL_WEB_DOM_CAPTURE_H

/* clang-format off */
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Emits standalone Light and Dark HTML5 Inspectable DOM documents
 * (`web_light.html` and `web_dark.html`) into `output_dir` mirroring the exact
 * `#app-root` semantic HTML5 elements (`<nav>`, `<button>`, `<input>`, `<table
 * role="grid">`, `<div role="dialog">`, SVG `<path>`) and CSS Custom Properties
 * produced by `ui_web_bridge` and `md3_shape_to_svg_path`.
 *
 * @param output_dir Target directory where `web_light.html` and `web_dark.html`
 * will be written.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_IO_FAILED.
 */
ui_error_t web_dom_capture_emit_html(const char *output_dir);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SCREENSHOT_TOOL_WEB_DOM_CAPTURE_H */
