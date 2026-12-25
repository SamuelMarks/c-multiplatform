/**
 * @file fluent2_motion.h
 * @brief Microsoft Fluent 2 cubic-Bezier motion ramps, spring physics, and
 * Reveal Highlight cursor-proximity illumination evaluator.
 */

#ifndef FLUENT2_FLUENT2_MOTION_H
#define FLUENT2_FLUENT2_MOTION_H

/* clang-format off */
#include "ui_error.h"
#include "ui_renderer.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @enum fluent2_motion_curve
 * @brief Official Microsoft Fluent 2 motion easing curves.
 */
enum fluent2_motion_curve {
  FLUENT2_CURVE_FAST_INVOKE = 0, /**< (0.33, 0.0, 0.0, 1.0) crisp enter */
  FLUENT2_CURVE_POINT_TO_POINT,  /**< (0.10, 0.90, 0.20, 1.0) spatial glide */
  FLUENT2_CURVE_GENTLE_DISMISS,  /**< (0.80, 0.0, 0.78, 1.0) exit ramp */
  FLUENT2_CURVE_LINEAR,          /**< (0.0, 0.0, 1.0, 1.0) linear progress */
  FLUENT2_CURVE_COUNT            /**< Sentinel curve count */
};

/**
 * @struct fluent2_spring_config
 * @brief Second-order spring configuration for Fluent 2 spatial animations.
 */
struct fluent2_spring_config {
  float mass;             /**< Mass m in kg (> 0) */
  float stiffness;        /**< Stiffness k in N/m (> 0) */
  float damping;          /**< Damping coefficient c (>= 0) */
  float initial_velocity; /**< Initial velocity v0 */
  float initial_position; /**< Start displacement x0 */
  float target_position;  /**< Rest target position */
};

/**
 * @brief Retrieves cubic-Bezier control points `(x1, y1, x2, y2)` for a Fluent
 * 2 motion curve.
 *
 * @param curve Fluent 2 curve identifier.
 * @param out_x1 First control point X.
 * @param out_y1 First control point Y.
 * @param out_x2 Second control point X.
 * @param out_y2 Second control point Y.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_motion_get_bezier(enum fluent2_motion_curve curve, float *out_x1,
                          float *out_y1, float *out_x2, float *out_y2);

/**
 * @brief Evaluates a Fluent 2 cubic-Bezier motion curve at normalized progress
 * `t` in `[0.0, 1.0]`.
 *
 * @param curve Fluent 2 curve identifier.
 * @param progress Normalized time in `[0.0, 1.0]`.
 * @param out_value Receives eased output progress.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_motion_evaluate(
    enum fluent2_motion_curve curve, float progress, float *out_value);

/**
 * @brief Solves the exact analytical 2nd-order damped harmonic oscillator for a
 * Fluent 2 spring at `elapsed_s`.
 *
 * @param cfg Spring configuration parameters.
 * @param elapsed_s Elapsed time in seconds (>= 0).
 * @param out_position Receives evaluated position.
 * @param out_velocity Receives evaluated velocity.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_spring_evaluate(
    const struct fluent2_spring_config *cfg, float elapsed_s,
    float *out_position, float *out_velocity);

/**
 * @brief Evaluates Microsoft Fluent Reveal Highlight border and surface
 * illumination intensity from pointer proximity to `bounds`.
 *
 * @param cursor_x Pointer X coordinate in viewport pixels.
 * @param cursor_y Pointer Y coordinate in viewport pixels.
 * @param bounds Target control bounding rectangle.
 * @param reveal_radius Illumination falloff radius in pixels (> 0).
 * @param out_border_alpha Receives border highlight intensity in `[0.0, 1.0]`.
 * @param out_fill_alpha Receives subtle surface glow intensity in `[0.0, 1.0]`.
 * @param out_hotspot_x Receives clamped nearest border X hotspot.
 * @param out_hotspot_y Receives clamped nearest border Y hotspot.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_reveal_evaluate(
    float cursor_x, float cursor_y, const struct ui_rect *bounds,
    float reveal_radius, float *out_border_alpha, float *out_fill_alpha,
    float *out_hotspot_x, float *out_hotspot_y);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FLUENT2_FLUENT2_MOTION_H */
