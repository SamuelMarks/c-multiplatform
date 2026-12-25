/**
 * @file scenes_physics_telemetry.h
 * @brief Side-by-side Vendor-Authentic Physics Telemetry animations pairing
 * live C89 widgets with real-time analytical oscilloscope curves.
 */

#ifndef SCREENSHOT_TOOL_SCENES_PHYSICS_TELEMETRY_H
#define SCREENSHOT_TOOL_SCENES_PHYSICS_TELEMETRY_H

/* clang-format off */
#include "native_window_capture.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Records all 3 Vendor-Authentic Physics Telemetry animations for Light
 * or Dark mode into `output_dir`:
 * - `spring_oscillator_{light,dark}.gif` (+ `.webp`)
 * - `scroll_rubberband_wheel_{light,dark}.gif` (+ `.webp`)
 * - `predictive_back_morph_{light,dark}.gif` (+ `.webp`)
 *
 * Also computes and verifies that the maximum residual discrepancy between
 * `c-multiplatform` and the exact analytical vendor ODE is `< 1e-5`!
 *
 * @param sess Active native OS window capture session.
 * @param output_dir Target `physics` directory.
 * @param is_dark Non-zero for Dark mode, `0` for Light mode.
 * @param out_max_residual Optional pointer receiving worst-case analytical ODE
 * residual across all evaluated spring samples.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t scenes_render_physics_telemetry(struct native_capture_session *sess,
                                           const char *output_dir, int is_dark,
                                           float *out_max_residual);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SCREENSHOT_TOOL_SCENES_PHYSICS_TELEMETRY_H */
