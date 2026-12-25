/**
 * @file fluent2_motion.c
 * @brief Microsoft Fluent 2 cubic-Bezier, spring, and Reveal Highlight physics
 * implementation.
 */

/* clang-format off */
#include "fluent2/fluent2_motion.h"
#include <math.h>
/* clang-format on */

ui_error_t fluent2_motion_get_bezier(enum fluent2_motion_curve curve,
                                     float *out_x1, float *out_y1,
                                     float *out_x2, float *out_y2) {
  if (!out_x1 || !out_y1 || !out_x2 || !out_y2) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  switch (curve) {
  case FLUENT2_CURVE_FAST_INVOKE:
    *out_x1 = 0.33f;
    *out_y1 = 0.0f;
    *out_x2 = 0.0f;
    *out_y2 = 1.0f;
    break;
  case FLUENT2_CURVE_POINT_TO_POINT:
    *out_x1 = 0.10f;
    *out_y1 = 0.90f;
    *out_x2 = 0.20f;
    *out_y2 = 1.0f;
    break;
  case FLUENT2_CURVE_GENTLE_DISMISS:
    *out_x1 = 0.80f;
    *out_y1 = 0.0f;
    *out_x2 = 0.78f;
    *out_y2 = 1.0f;
    break;
  case FLUENT2_CURVE_LINEAR:
    *out_x1 = 0.0f;
    *out_y1 = 0.0f;
    *out_x2 = 1.0f;
    *out_y2 = 1.0f;
    break;
  case FLUENT2_CURVE_COUNT:
  default:
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Evaluates a 1D cubic Bezier polynomial at parameter `u`.
 * @param p1 First control coordinate.
 * @param p2 Second control coordinate.
 * @param u Parametric value in `[0, 1]`.
 * @return Interpolated scalar coordinate.
 */
static float calc_bezier_sample(float p1, float p2, float u) {
  float inv = 1.0f - u;
  return 3.0f * inv * inv * u * p1 + 3.0f * inv * u * u * p2 + u * u * u;
}

ui_error_t fluent2_motion_evaluate(enum fluent2_motion_curve curve,
                                   float progress, float *out_value) {
  float x1, y1, x2, y2;
  float lo, hi, u;
  int iter;
  ui_error_t rc;

  if (!out_value || progress < 0.0f || progress > 1.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = fluent2_motion_get_bezier(curve, &x1, &y1, &x2, &y2);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (progress <= 0.0f) {
    *out_value = 0.0f;
    return UI_ERROR_NONE;
  }
  if (progress >= 1.0f) {
    *out_value = 1.0f;
    return UI_ERROR_NONE;
  }

  lo = 0.0f;
  hi = 1.0f;
  u = progress;
  for (iter = 0; iter < 16; ++iter) {
    u = 0.5f * (lo + hi);
    if (calc_bezier_sample(x1, x2, u) < progress) {
      lo = u;
    } else {
      hi = u;
    }
  }
  u = 0.5f * (lo + hi);

  *out_value = calc_bezier_sample(y1, y2, u);
  return UI_ERROR_NONE;
}

ui_error_t fluent2_spring_evaluate(const struct fluent2_spring_config *cfg,
                                   float elapsed_s, float *out_position,
                                   float *out_velocity) {
  float k, m, c, zeta, omega_0, x0, v0, pos, vel;

  if (!cfg || !out_position || !out_velocity || cfg->mass <= 0.0f ||
      cfg->stiffness <= 0.0f || cfg->damping < 0.0f || elapsed_s < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  k = cfg->stiffness;
  m = cfg->mass;
  c = cfg->damping;
  zeta = c / (2.0f * (float)sqrt((double)(m * k)));
  omega_0 = (float)sqrt((double)(k / m));
  x0 = cfg->initial_position - cfg->target_position;
  v0 = cfg->initial_velocity;

  if (fabs((double)(zeta - 1.0f)) < 1e-4) {
    float c1 = x0;
    float c2 = v0 + omega_0 * x0;
    float decay = (float)exp((double)(-omega_0 * elapsed_s));
    pos = (c1 + c2 * elapsed_s) * decay;
    vel = (c2 - omega_0 * (c1 + c2 * elapsed_s)) * decay;
  } else if (zeta < 1.0f) {
    float omega_d = omega_0 * (float)sqrt((double)(1.0f - zeta * zeta));
    float decay = (float)exp((double)(-zeta * omega_0 * elapsed_s));
    float c1 = x0;
    float c2 = (v0 + zeta * omega_0 * x0) / omega_d;
    float s = (float)sin((double)(omega_d * elapsed_s));
    float cs = (float)cos((double)(omega_d * elapsed_s));
    pos = decay * (c1 * cs + c2 * s);
    vel =
        -zeta * omega_0 * pos + decay * (-c1 * omega_d * s + c2 * omega_d * cs);
  } else {
    float sq = omega_0 * (float)sqrt((double)(zeta * zeta - 1.0f));
    float r1 = -zeta * omega_0 + sq;
    float r2 = -zeta * omega_0 - sq;
    float c2 = (v0 - r1 * x0) / (r2 - r1);
    float c1 = x0 - c2;
    float e1 = (float)exp((double)(r1 * elapsed_s));
    float e2 = (float)exp((double)(r2 * elapsed_s));
    pos = c1 * e1 + c2 * e2;
    vel = c1 * r1 * e1 + c2 * r2 * e2;
  }

  *out_position = cfg->target_position + pos;
  *out_velocity = vel;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_reveal_evaluate(float cursor_x, float cursor_y,
                                   const struct ui_rect *bounds,
                                   float reveal_radius, float *out_border_alpha,
                                   float *out_fill_alpha, float *out_hotspot_x,
                                   float *out_hotspot_y) {
  float clamped_x, clamped_y, dx, dy, dist, norm;

  if (!bounds || reveal_radius <= 0.0f || bounds->width <= 0.0f ||
      bounds->height <= 0.0f || !out_border_alpha || !out_fill_alpha ||
      !out_hotspot_x || !out_hotspot_y) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  clamped_x = cursor_x;
  if (clamped_x < bounds->x) {
    clamped_x = bounds->x;
  } else if (clamped_x > bounds->x + bounds->width) {
    clamped_x = bounds->x + bounds->width;
  }

  clamped_y = cursor_y;
  if (clamped_y < bounds->y) {
    clamped_y = bounds->y;
  } else if (clamped_y > bounds->y + bounds->height) {
    clamped_y = bounds->y + bounds->height;
  }

  *out_hotspot_x = clamped_x;
  *out_hotspot_y = clamped_y;

  dx = cursor_x - clamped_x;
  dy = cursor_y - clamped_y;
  dist = (float)sqrt((double)(dx * dx + dy * dy));

  if (dist >= reveal_radius) {
    *out_border_alpha = 0.0f;
    *out_fill_alpha = 0.0f;
    return UI_ERROR_NONE;
  }

  norm = 1.0f - (dist / reveal_radius);
  *out_border_alpha = norm * norm;
  *out_fill_alpha = (dist == 0.0f) ? 0.16f : (0.12f * norm * norm);
  return UI_ERROR_NONE;
}
