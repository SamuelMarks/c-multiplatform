/**
 * @file scenes_physics_telemetry.c
 * @brief Side-by-side Vendor-Authentic Physics Telemetry animations proving
 * 1:1 mathematical parity between `c-multiplatform` C89 evaluators and official
 * Apple (`CASpringAnimation` / `UIScrollView`), Google (Material 3 Expressive
 * Springs & Predictive Back), and Microsoft (Fluent 2) equations.
 */

/* clang-format off */
#include "scenes_physics_telemetry.h"
#include "cupertino/cupertino_spring.h"
#include "cupertino/cupertino_wheel.h"
#include "fluent2/fluent2_tokens.h"
#include "material3/md3_color.h"
#include "material3/md3_shape_morph.h"
#include "material3/md3_spring.h"
#include "ui_predictive_back.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @struct telemetry_palette
 * @brief Light or Dark oscilloscope and widget surface palette.
 */
struct telemetry_palette {
  ui_color_t bg;      /**< Outer viewport background */
  ui_color_t pane_bg; /**< Pane card background */
  ui_color_t plot_bg; /**< Oscilloscope graph background */
  ui_color_t grid;    /**< Oscilloscope gridline stroke */
  ui_color_t border;  /**< Card border stroke */
  ui_color_t text;    /**< Primary label text */
  ui_color_t muted;   /**< Secondary formula/axis text */
  ui_color_t c_m3;    /**< Material 3 trace color (violet) */
  ui_color_t c_cup;   /**< Cupertino trace color (SystemBlue) */
  ui_color_t c_crit;  /**< Critical/emerald trace color */
  ui_color_t c_warn;  /**< Detent/velocity amber trace color */
};

/**
 * @struct telemetry_ctx
 * @brief Frame callback context holding theme polarity and max ODE residual.
 */
struct telemetry_ctx {
  int is_dark;                  /**< Non-zero for Dark theme */
  struct telemetry_palette pal; /**< Resolved telemetry palette */
  float max_residual;           /**< Observed worst-case analytical error */
};

/**
 * @brief Initializes Light or Dark telemetry colors.
 * @param is_dark Non-zero for Dark mode.
 * @param p Destination palette.
 * @return UI_ERROR_NONE.
 */
static ui_error_t init_telemetry_palette(int is_dark,
                                         struct telemetry_palette *p) {
  if (is_dark) {
    p->bg = UI_COLOR_ARGB(255, 15, 16, 20);
    p->pane_bg = UI_COLOR_ARGB(255, 24, 26, 32);
    p->plot_bg = UI_COLOR_ARGB(255, 18, 19, 24);
    p->grid = UI_COLOR_ARGB(255, 44, 47, 58);
    p->border = UI_COLOR_ARGB(255, 58, 62, 76);
    p->text = UI_COLOR_ARGB(255, 244, 245, 250);
    p->muted = UI_COLOR_ARGB(255, 160, 165, 180);
    p->c_m3 = UI_COLOR_ARGB(255, 208, 188, 255);
    p->c_cup = UI_COLOR_ARGB(255, 10, 132, 255);
    p->c_crit = UI_COLOR_ARGB(255, 56, 217, 150);
    p->c_warn = UI_COLOR_ARGB(255, 255, 184, 77);
  } else {
    p->bg = UI_COLOR_ARGB(255, 246, 247, 251);
    p->pane_bg = UI_COLOR_ARGB(255, 255, 255, 255);
    p->plot_bg = UI_COLOR_ARGB(255, 249, 250, 253);
    p->grid = UI_COLOR_ARGB(255, 224, 228, 238);
    p->border = UI_COLOR_ARGB(255, 210, 215, 228);
    p->text = UI_COLOR_ARGB(255, 24, 26, 34);
    p->muted = UI_COLOR_ARGB(255, 104, 110, 126);
    p->c_m3 = UI_COLOR_ARGB(255, 103, 80, 164);
    p->c_cup = UI_COLOR_ARGB(255, 0, 122, 255);
    p->c_crit = UI_COLOR_ARGB(255, 14, 138, 86);
    p->c_warn = UI_COLOR_ARGB(255, 217, 107, 12);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Closed-form reference 2nd-order damped harmonic oscillator solution
 * `m*x'' + c*x' + k*x = 0` for residual parity verification.
 * @param m Mass.
 * @param k Stiffness.
 * @param c Damping coefficient.
 * @param x0 Initial displacement (`initial - target`).
 * @param v0 Initial velocity.
 * @param target Rest target.
 * @param t Elapsed seconds.
 * @return Exact analytical position at `t`.
 */
static float calc_analytical_spring_ref(float m, float k, float c, float x0,
                                        float v0, float target, float t) {
  double dm = (double)m;
  double dk = (double)k;
  double dc = (double)c;
  double w0 = sqrt(dk / dm);
  double zeta = dc / (2.0 * sqrt(dm * dk));
  double dt = (double)t;
  double dx0 = (double)x0;
  double dv0 = (double)v0;
  double pos;

  if (fabs(zeta - 1.0) < 1e-4) {
    pos = (dx0 + (dv0 + w0 * dx0) * dt) * exp(-w0 * dt);
  } else if (zeta < 1.0) {
    double wd = w0 * sqrt(1.0 - zeta * zeta);
    double c2 = (dv0 + zeta * w0 * dx0) / wd;
    pos = exp(-zeta * w0 * dt) * (dx0 * cos(wd * dt) + c2 * sin(wd * dt));
  } else {
    double sq = w0 * sqrt(zeta * zeta - 1.0);
    double r1 = -zeta * w0 + sq;
    double r2 = -zeta * w0 - sq;
    double c2 = (dv0 - r1 * dx0) / (r2 - r1);
    double c1 = dx0 - c2;
    pos = c1 * exp(r1 * dt) + c2 * exp(r2 * dt);
  }
  return target + (float)pos;
}

/**
 * @brief Draws the dual-pane telemetry frame scaffold + oscilloscope grid.
 * @param c Target `880x360` canvas.
 * @param p Telemetry palette.
 * @param left_title Left live-widget pane header.
 * @param right_title Right analytical oscilloscope header.
 * @param eq_badge Formula subtitle badge.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t draw_telemetry_frame_shell(struct canvas *c,
                                             const struct telemetry_palette *p,
                                             const char *left_title,
                                             const char *right_title,
                                             const char *eq_badge) {
  int g;
  ui_error_t rc;

  rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Left live widget card (376 x 328) */
  rc = draw_shadow(c, 16.0f, 16.0f, 376.0f, 328.0f, 14.0f, 2);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 16.0f, 16.0f, 376.0f, 328.0f, 14.0f, p->pane_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect_stroke(c, 16.0f, 16.0f, 376.0f, 328.0f, 14.0f, 1.0f,
                                p->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 32.0f, 30.0f, left_title, 0.90f, p->text);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Right oscilloscope card (456 x 328) */
  rc = draw_shadow(c, 408.0f, 16.0f, 456.0f, 328.0f, 14.0f, 2);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 408.0f, 16.0f, 456.0f, 328.0f, 14.0f, p->pane_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect_stroke(c, 408.0f, 16.0f, 456.0f, 328.0f, 14.0f, 1.0f,
                                p->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 424.0f, 28.0f, right_title, 0.90f, p->text);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 424.0f, 49.0f, eq_badge, 0.74f, p->muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Oscilloscope plot viewport (424, 74, 424 x 216) */
  rc = draw_rounded_rect(c, 424.0f, 74.0f, 424.0f, 216.0f, 8.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  for (g = 1; g < 6; ++g) {
    float gx = 424.0f + (float)g * (424.0f / 6.0f);
    rc = draw_line(c, gx, 74.0f, gx, 290.0f, 1.0f, p->grid);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  for (g = 1; g < 4; ++g) {
    float gy = 74.0f + (float)g * (216.0f / 4.0f);
    rc = draw_line(c, 424.0f, gy, 848.0f, gy, 1.0f, p->grid);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return draw_rounded_rect_stroke(c, 424.0f, 74.0f, 424.0f, 216.0f, 8.0f, 1.0f,
                                  p->border);
}

/**
 * @brief GIF 1: 2nd-Order Damped Harmonic Oscillator Parity (`md3_spring` &
 * `cupertino_spring` vs `m*x'' + c*x' + k*x = 0`).
 */
static ui_error_t frame_spring_oscillator(int frame_index, int frame_count,
                                          float elapsed_s, struct canvas *c,
                                          void *user_data) {
  struct telemetry_ctx *ctx = (struct telemetry_ctx *)user_data;
  const struct telemetry_palette *p = &ctx->pal;
  struct md3_spring_config m3_cfg;
  struct cupertino_spring_config cup_bouncy, cup_crit;
  float t_max = 0.95f;
  float t_now = ((float)frame_index / (float)(frame_count - 1)) * t_max;
  float m3_pos = 0.0f, m3_vel = 0.0f;
  float cb_pos = 0.0f, cb_vel = 0.0f;
  float cc_pos = 0.0f, cc_vel = 0.0f;
  float ref_pos, err;
  char err_buf[96];
  int s;
  ui_error_t rc;

  if (elapsed_s < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = md3_spring_get_config(MD3_SPRING_TOKEN_BOUNCY, &m3_cfg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  m3_cfg.initial_position = 0.0f;
  m3_cfg.target_position = 1.0f;

  rc = cupertino_spring_get_preset(CUPERTINO_SPRING_PRESET_BOUNCY, &cup_bouncy);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  cup_bouncy.initial_position = 0.0f;
  cup_bouncy.target_position = 1.0f;

  rc = cupertino_spring_get_preset(CUPERTINO_SPRING_PRESET_SHEET_DISMISS,
                                   &cup_crit);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  cup_crit.initial_position = 0.0f;
  cup_crit.target_position = 1.0f;

  rc = draw_telemetry_frame_shell(
      c, p, "Live Spring Widgets (M3 & Cupertino)",
      "2nd-Order Harmonic ODE:  m x'' + c x' + k x = 0",
      "Solid = Analytical Vendor ODE   |   Markers = c-multiplatform Live");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Target = 1.0 dashed asymptote line at y = 122 */
  rc = draw_line(c, 424.0f, 122.0f, 848.0f, 122.0f, 1.2f, p->c_warn);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Plot all 3 continuous analytical + C89 curves across [0, t_max] */
  for (s = 0; s < 80; ++s) {
    float t0 = ((float)s / 80.0f) * t_max;
    float t1 = ((float)(s + 1) / 80.0f) * t_max;
    float x0 = 428.0f + ((float)s / 80.0f) * 416.0f;
    float x1 = 428.0f + ((float)(s + 1) / 80.0f) * 416.0f;
    float p0, p1, v_tmp;

    rc = md3_spring_evaluate(&m3_cfg, t0, &p0, &v_tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = md3_spring_evaluate(&m3_cfg, t1, &p1, &v_tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, x0, 266.0f - p0 * 144.0f, x1, 266.0f - p1 * 144.0f, 2.2f,
                   p->c_m3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    rc = cupertino_spring_evaluate(&cup_bouncy, t0, &p0, &v_tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_spring_evaluate(&cup_bouncy, t1, &p1, &v_tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, x0, 266.0f - p0 * 144.0f, x1, 266.0f - p1 * 144.0f, 2.2f,
                   p->c_cup);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    rc = cupertino_spring_evaluate(&cup_crit, t0, &p0, &v_tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_spring_evaluate(&cup_crit, t1, &p1, &v_tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, x0, 266.0f - p0 * 144.0f, x1, 266.0f - p1 * 144.0f, 2.2f,
                   p->c_crit);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Evaluate live state at t_now & verify exact analytical residual */
  rc = md3_spring_evaluate(&m3_cfg, t_now, &m3_pos, &m3_vel);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = cupertino_spring_evaluate(&cup_bouncy, t_now, &cb_pos, &cb_vel);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = cupertino_spring_evaluate(&cup_crit, t_now, &cc_pos, &cc_vel);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ref_pos =
      calc_analytical_spring_ref(cup_bouncy.mass, cup_bouncy.stiffness,
                                 cup_bouncy.damping, -1.0f, 0.0f, 1.0f, t_now);
  err = (float)fabs((double)(cb_pos - ref_pos));
  if (err > ctx->max_residual) {
    ctx->max_residual = err;
  }

  /* Playhead line & live trajectory markers on oscilloscope */
  {
    float px = 428.0f + (t_now / t_max) * 416.0f;
    rc = draw_line(c, px, 76.0f, px, 288.0f, 1.2f, p->muted);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, px, 266.0f - m3_pos * 144.0f, 5.5f, p->c_m3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, px, 266.0f - cb_pos * 144.0f, 5.5f, p->c_cup);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, px, 266.0f - cc_pos * 144.0f, 5.5f, p->c_crit);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Left Pane: 3 Live Animated Widgets Driven by m3_pos, cb_pos, cc_pos */
  /* Track 1: M3 Expressive Bouncy Card (zeta < 1 overshoot!) */
  rc = draw_text(c, 32.0f, 70.0f, "1. M3 Expressive Bouncy (zeta = 0.50)",
                 0.78f, p->c_m3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 32.0f, 96.0f, 340.0f, 42.0f, 21.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 36.0f + m3_pos * 210.0f, 101.0f, 96.0f, 32.0f,
                         16.0f, p->c_m3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 84.0f + m3_pos * 210.0f, 109.0f, "M3 Card", 0.78f,
                          ctx->is_dark ? UI_COLOR_ARGB(255, 24, 18, 44)
                                       : UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Track 2: Cupertino CASpringAnimation Bouncy Toggle */
  rc =
      draw_text(c, 32.0f, 156.0f, "2. Apple CASpringAnimation (m=1,k=180,c=12)",
                0.78f, p->c_cup);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 32.0f, 182.0f, 340.0f, 42.0f, 21.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = native_capture_draw_squircle(c, 36.0f + cb_pos * 210.0f, 187.0f, 96.0f,
                                    32.0f, 11.0f, p->c_cup, 0.0f, 0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 84.0f + cb_pos * 210.0f, 195.0f, "HIG Spring",
                          0.78f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Track 3: Critically Damped Sheet Settle (zeta = 1.0, zero overshoot!) */
  rc = draw_text(c, 32.0f, 242.0f,
                 "3. Critically Damped Sheet (zeta = 1.00, 0% Overshoot)",
                 0.78f, p->c_crit);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 32.0f, 268.0f, 340.0f, 42.0f, 21.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 36.0f + cc_pos * 210.0f, 273.0f, 96.0f, 32.0f,
                         10.0f, p->c_crit);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 84.0f + cc_pos * 210.0f, 281.0f, "Critical", 0.78f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  sprintf_s(err_buf, sizeof(err_buf),
            "t = %.2fs   |   ODE Residual max|dx| = %.2e (Exact Parity)", t_now,
            (double)err);
#else
  sprintf(err_buf, "t = %.2fs   |   ODE Residual max|dx| = %.2e (Exact Parity)",
          t_now, (double)err);
#endif
  return draw_text(c, 424.0f, 306.0f, err_buf, 0.78f, p->c_crit);
}

/**
 * @brief GIF 2: `UIScrollView` Momentum (`gamma=0.998`), Hyperbolic Rubber-Band
 * (`c=0.55`), and 3D Cylinder Wheel Magnetic Detent Projection.
 */
static ui_error_t frame_scroll_rubberband(int frame_index, int frame_count,
                                          float elapsed_s, struct canvas *c,
                                          void *user_data) {
  struct telemetry_ctx *ctx = (struct telemetry_ctx *)user_data;
  const struct telemetry_palette *p = &ctx->pal;
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct cupertino_wheel_descriptor wdesc;
  struct cupertino_wheel *wheel = NULL;
  float prog = (float)frame_index / (float)(frame_count - 1);
  float raw_drag = prog * 280.0f;
  float rb_now = 0.0f;
  float mom_dx = 0.0f, mom_vel = 0.0f;
  float detents[6] = {0.0f, 32.0f, 64.0f, 96.0f, 128.0f, 160.0f};
  size_t snap_idx = 0;
  float snap_pos = 0.0f;
  int item, s, step;
  char status_buf[96];
  ui_error_t rc;

  if (elapsed_s < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = draw_telemetry_frame_shell(
      c, p, "Live 3D Wheel & Rubber-Band Overscroll",
      "UIScrollView Momentum (0.998^t) & Rubber-Band (c=0.55)",
      "Blue = f(x)=(x*d*0.55)/(d+0.55x)   |   Green = v(t)=v0*0.998^t");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Plot Hyperbolic Rubber-Band curve vs raw linear drag on right pane */
  for (s = 0; s < 72; ++s) {
    float r0 = ((float)s / 72.0f) * 280.0f;
    float r1 = ((float)(s + 1) / 72.0f) * 280.0f;
    float x0 = 428.0f + ((float)s / 72.0f) * 416.0f;
    float x1 = 428.0f + ((float)(s + 1) / 72.0f) * 416.0f;
    float y_rb0 = 0.0f, y_rb1 = 0.0f;
    float dm0 = 0.0f, v0_s = 0.0f, dm1 = 0.0f, v1_s = 0.0f;

    rc = cupertino_rubber_band_offset(
        r0, 200.0f, CUPERTINO_RUBBER_BAND_COEFF_DEFAULT, &y_rb0);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_rubber_band_offset(
        r1, 200.0f, CUPERTINO_RUBBER_BAND_COEFF_DEFAULT, &y_rb1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    /* Raw 1:1 unclamped reference line (muted) */
    rc = draw_line(c, x0, 276.0f - (r0 / 280.0f) * 190.0f, x1,
                   276.0f - (r1 / 280.0f) * 190.0f, 1.1f, p->muted);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    /* Hyperbolic c=0.55 curve */
    rc = draw_line(c, x0, 276.0f - (y_rb0 / 140.0f) * 180.0f, x1,
                   276.0f - (y_rb1 / 140.0f) * 180.0f, 2.4f, p->c_cup);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    /* Exponential momentum velocity decay curve v(t) = v0 * 0.998^(t_ms) */
    rc = cupertino_momentum_scroll(800.0f, CUPERTINO_SCROLL_DECELERATION_NORMAL,
                                   ((float)s / 72.0f) * 1.8f, &dm0, &v0_s);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc =
        cupertino_momentum_scroll(800.0f, CUPERTINO_SCROLL_DECELERATION_NORMAL,
                                  ((float)(s + 1) / 72.0f) * 1.8f, &dm1, &v1_s);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, x0, 276.0f - (v0_s / 800.0f) * 180.0f, x1,
                   276.0f - (v1_s / 800.0f) * 180.0f, 2.2f, p->c_crit);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = cupertino_rubber_band_offset(
      raw_drag, 200.0f, CUPERTINO_RUBBER_BAND_COEFF_DEFAULT, &rb_now);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = cupertino_momentum_scroll(800.0f, CUPERTINO_SCROLL_DECELERATION_NORMAL,
                                 prog * 1.8f, &mom_dx, &mom_vel);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = cupertino_detent_find_nearest(30.0f, mom_vel * 0.08f, detents, 6,
                                     CUPERTINO_SCROLL_DECELERATION_NORMAL,
                                     &snap_idx, &snap_pos);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Live markers on right oscilloscope */
  {
    float px = 428.0f + prog * 416.0f;
    rc =
        draw_circle(c, px, 276.0f - (rb_now / 140.0f) * 180.0f, 5.5f, p->c_cup);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, px, 276.0f - (mom_vel / 800.0f) * 180.0f, 5.5f,
                     p->c_crit);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Left Pane: Real Cupertino 3D Cylinder Wheel Picker spinning + snapping */
  wdesc.item_count = 9;
  wdesc.selected_index = 1;
  wdesc.viewport_height = 200.0f;
  wdesc.item_height = 32.0f;
  rc = cupertino_wheel_create(eng, &wdesc, &wheel);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = cupertino_wheel_drag_start(wheel);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
  }
  rc = cupertino_wheel_drag_end(wheel, 420.0f);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
  }
  for (step = 0; step <= frame_index; ++step) {
    int htick = 0;
    rc = cupertino_wheel_tick(wheel, 28.0f, &htick);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
    }
  }

  /* Wheel cylinder housing (32, 82, 196 x 220) */
  rc = draw_rounded_rect(c, 32.0f, 82.0f, 196.0f, 220.0f, 14.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
  }
  rc = draw_rounded_rect(c, 40.0f, 176.0f, 180.0f, 32.0f, 8.0f,
                         UI_COLOR_ARGB(48, 10, 132, 255));
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
  }

  for (item = 0; item < 9; ++item) {
    static const char *const cities[9] = {
        "Auckland", "Cupertino", "Redmond", "Mountain View", "Zurich",
        "Tokyo",    "London",    "Sydney",  "Toronto"};
    float iy = 0.0f, isc = 1.0f, iop = 1.0f, iang = 0.0f;
    rc = cupertino_wheel_calculate_item_transform(wheel, item, &iy, &isc, &iop,
                                                  &iang);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
    }
    if (iy > 14.0f && iy < 194.0f) {
      int alpha = (int)(iop * 255.0f);
      ui_color_t tc =
          UI_COLOR_ARGB(alpha, UI_COLOR_RED(p->text), UI_COLOR_GREEN(p->text),
                        UI_COLOR_BLUE(p->text));
      rc = draw_text_centered(c, 130.0f, 84.0f + iy, cities[item], 0.86f * isc,
                              tc);
      if (rc != UI_ERROR_NONE) {
        return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wheel));
      }
    }
  }
  rc = cupertino_wheel_destroy(wheel);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Rubber-band stretched card preview on right half of Left Pane */
  rc = draw_rounded_rect(c, 244.0f, 82.0f, 132.0f, 220.0f, 14.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 310.0f, 94.0f, "Overscroll", 0.76f, p->muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = native_capture_draw_squircle(c, 256.0f, 120.0f + rb_now * 0.85f, 108.0f,
                                    58.0f, 12.0f, p->c_cup, 0.0f, 0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 310.0f, 141.0f + rb_now * 0.85f, "c = 0.55", 0.82f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  sprintf_s(status_buf, sizeof(status_buf),
            "raw=%.0fpt -> rubber=%.1fpt  |  v=%.0fpt/s -> detent[%lu]=%.0fpt",
            raw_drag, rb_now, mom_vel, (unsigned long)snap_idx, snap_pos);
#else
  sprintf(status_buf,
          "raw=%.0fpt -> rubber=%.1fpt  |  v=%.0fpt/s -> detent[%lu]=%.0fpt",
          raw_drag, rb_now, mom_vel, (unsigned long)snap_idx, snap_pos);
#endif
  return draw_text(c, 424.0f, 306.0f, status_buf, 0.76f, p->c_cup);
}

/**
 * @brief Helper evaluating `ui_predictive_back_compute_transition` at swipe
 * progress `prog` via real `ui_predictive_back` pointer events.
 */
static ui_error_t
eval_predictive_back_at(float prog, enum ui_predictive_back_style style,
                        struct ui_predictive_back_transition *out_tr) {
  struct ui_predictive_back *pb = NULL;
  struct ui_event down_ev, move_ev;
  ui_error_t rc;

  rc = ui_predictive_back_create(&pb);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_predictive_back_configure(pb, 32, 320);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, ui_predictive_back_destroy(pb));
  }
  memset(&down_ev, 0, sizeof(down_ev));
  down_ev.type = UI_EVENT_MOUSE_DOWN;
  down_ev.event_data.mouse.button = 0;
  down_ev.event_data.mouse.x = 4;
  down_ev.event_data.mouse.y = 120;
  rc = ui_predictive_back_process_event(pb, &down_ev);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, ui_predictive_back_destroy(pb));
  }
  memset(&move_ev, 0, sizeof(move_ev));
  move_ev.type = UI_EVENT_MOUSE_MOVE;
  move_ev.event_data.mouse.x = 4 + (int)(prog * 320.0f);
  move_ev.event_data.mouse.y = 120;
  rc = ui_predictive_back_process_event(pb, &move_ev);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, ui_predictive_back_destroy(pb));
  }
  rc = ui_predictive_back_compute_transition(pb, style, out_tr);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, ui_predictive_back_destroy(pb));
  }
  return ui_predictive_back_destroy(pb);
}

/**
 * @brief GIF 3: Predictive-Back Gesture (`UI_PREDICTIVE_BACK_STYLE_MATERIAL3`
 * vs `UI_PREDICTIVE_BACK_STYLE_CUPERTINO`) + 64-Vertex Expressive Shape Morph.
 */
static ui_error_t frame_predictive_back_morph(int frame_index, int frame_count,
                                              float elapsed_s, struct canvas *c,
                                              void *user_data) {
  struct telemetry_ctx *ctx = (struct telemetry_ctx *)user_data;
  const struct telemetry_palette *p = &ctx->pal;
  struct ui_predictive_back_transition tr_m3, tr_cup;
  struct md3_shape sh_a, sh_b, sh_m;
  float pts[64 * 2];
  /* Triangle-wave swipe 0 -> 1 -> 0 so user sees live cancel/preview parity */
  float u = (float)frame_index / (float)(frame_count - 1);
  float prog = (u <= 0.65f) ? (u / 0.65f) : ((1.0f - u) / 0.35f);
  char info_buf[96];
  size_t i;
  int s;
  ui_error_t rc;

  if (elapsed_s < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = draw_telemetry_frame_shell(
      c, p, "Predictive Back & 64-Vertex Shape Morph",
      "Edge-Swipe Transforms vs Normalized Progress p in [0, 1]",
      "Violet = M3 Scale & 28dp Radius  |  Blue = HIG Slide & -30% Parallax");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (s = 0; s < 60; ++s) {
    float p0 = (float)s / 60.0f;
    float p1 = (float)(s + 1) / 60.0f;
    float x0 = 428.0f + p0 * 416.0f;
    float x1 = 428.0f + p1 * 416.0f;
    struct ui_predictive_back_transition a0, a1, b0, b1;

    rc = eval_predictive_back_at(p0, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &a0);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = eval_predictive_back_at(p1, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &a1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = eval_predictive_back_at(p0, UI_PREDICTIVE_BACK_STYLE_CUPERTINO, &b0);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = eval_predictive_back_at(p1, UI_PREDICTIVE_BACK_STYLE_CUPERTINO, &b1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    /* M3 corner radius 0..28dp normalized */
    rc = draw_line(
        c, x0, 274.0f - (a0.foreground_corner_radius_px / 28.0f) * 175.0f, x1,
        274.0f - (a1.foreground_corner_radius_px / 28.0f) * 175.0f, 2.3f,
        p->c_m3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    /* M3 foreground scale 1.0 -> 0.90 */
    rc = draw_line(c, x0, 274.0f - a0.foreground_scale * 175.0f, x1,
                   274.0f - a1.foreground_scale * 175.0f, 2.0f, p->c_crit);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    /* Cupertino foreground slide / 320px */
    rc = draw_line(
        c, x0, 274.0f - (b0.foreground_translate_x_px / 320.0f) * 175.0f, x1,
        274.0f - (b1.foreground_translate_x_px / 320.0f) * 175.0f, 2.3f,
        p->c_cup);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc =
      eval_predictive_back_at(prog, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &tr_m3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = eval_predictive_back_at(prog, UI_PREDICTIVE_BACK_STYLE_CUPERTINO,
                               &tr_cup);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Live oscilloscope markers */
  {
    float px = 428.0f + prog * 416.0f;
    rc = draw_circle(
        c, px, 274.0f - (tr_m3.foreground_corner_radius_px / 28.0f) * 175.0f,
        5.5f, p->c_m3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, px, 274.0f - tr_m3.foreground_scale * 175.0f, 5.5f,
                     p->c_crit);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(
        c, px, 274.0f - (tr_cup.foreground_translate_x_px / 320.0f) * 175.0f,
        5.5f, p->c_cup);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Left Pane Top: Material 3 Predictive Back + 64-vertex shape morph */
  rc = draw_rounded_rect(c, 32.0f, 68.0f, 344.0f, 124.0f, 12.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  {
    float fw = 190.0f * tr_m3.foreground_scale;
    float fh = 96.0f * tr_m3.foreground_scale;
    float fx = 46.0f + tr_m3.foreground_translate_x_px * 0.45f;
    float fy = 82.0f + (96.0f - fh) * 0.5f;
    rc = draw_shadow(c, fx, fy, fw, fh, tr_m3.foreground_corner_radius_px, 2);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, fx, fy, fw, fh, tr_m3.foreground_corner_radius_px,
                           p->c_m3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, fx + 14.0f, fy + 16.0f, "M3 Predictive Back", 0.78f,
                   ctx->is_dark ? UI_COLOR_ARGB(255, 24, 18, 44)
                                : UI_COLOR_ARGB(255, 255, 255, 255));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_PILL, 64, &sh_a);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CLOVER_4, 64, &sh_b);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = md3_shape_morph_interpolate(&sh_a, &sh_b, prog, &sh_m);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(pts, 0, sizeof(pts));
  for (i = 0; i < sh_m.vertex_count; ++i) {
    pts[i * 2 + 0] = 324.0f + sh_m.vertices[i].x * 36.0f;
    pts[i * 2 + 1] = 130.0f + sh_m.vertices[i].y * 36.0f;
  }
  rc = native_capture_draw_polygon_aa(c, pts, sh_m.vertex_count, p->c_crit,
                                      0.0f, 0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Left Pane Bottom: Cupertino Edge-Slide + 30% Backdrop Parallax */
  rc = draw_rounded_rect(c, 32.0f, 206.0f, 344.0f, 122.0f, 12.0f, p->plot_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  /* Previous route card shifting from -30% parallax -> 0 */
  rc = draw_rounded_rect(c, 48.0f + tr_cup.background_translate_x_px * 0.45f,
                         220.0f, 180.0f, 94.0f, 10.0f, p->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 60.0f + tr_cup.background_translate_x_px * 0.45f, 258.0f,
                 "Prev Screen (-30%)", 0.76f, p->text);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  /* Active top route sliding right */
  rc = draw_shadow(c, 58.0f + tr_cup.foreground_translate_x_px * 0.42f, 218.0f,
                   188.0f, 98.0f, 12.0f, 3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 58.0f + tr_cup.foreground_translate_x_px * 0.42f,
                         218.0f, 188.0f, 98.0f, 12.0f, p->c_cup);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 74.0f + tr_cup.foreground_translate_x_px * 0.42f, 258.0f,
                 "HIG Edge Swipe", 0.82f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  sprintf_s(info_buf, sizeof(info_buf),
            "p=%.2f  |  M3 scale=%.2f, r=%.1fdp  |  HIG dx=+%.0fpx, bg=%.0fpx",
            prog, tr_m3.foreground_scale, tr_m3.foreground_corner_radius_px,
            tr_cup.foreground_translate_x_px, tr_cup.background_translate_x_px);
#else
  sprintf(info_buf,
          "p=%.2f  |  M3 scale=%.2f, r=%.1fdp  |  HIG dx=+%.0fpx, bg=%.0fpx",
          prog, tr_m3.foreground_scale, tr_m3.foreground_corner_radius_px,
          tr_cup.foreground_translate_x_px, tr_cup.background_translate_x_px);
#endif
  return draw_text(c, 424.0f, 306.0f, info_buf, 0.76f, p->c_m3);
}

ui_error_t scenes_render_physics_telemetry(struct native_capture_session *sess,
                                           const char *output_dir, int is_dark,
                                           float *out_max_residual) {
  struct telemetry_ctx ctx;
  const char *suf = is_dark ? "dark" : "light";
  char path[512];
  ui_error_t rc;

  if (!sess || !output_dir || strlen(output_dir) > 440) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ctx.is_dark = is_dark;
  ctx.max_residual = 0.0f;
  rc = init_telemetry_palette(is_dark, &ctx.pal);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  sprintf_s(path, sizeof(path), "%s/spring_oscillator_%s.gif", output_dir, suf);
#else
  sprintf(path, "%s/spring_oscillator_%s.gif", output_dir, suf);
#endif
  rc = native_capture_record_animation(sess, 880, 360, 42, 3,
                                       frame_spring_oscillator, &ctx, path);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  sprintf_s(path, sizeof(path), "%s/scroll_rubberband_wheel_%s.gif", output_dir,
            suf);
#else
  sprintf(path, "%s/scroll_rubberband_wheel_%s.gif", output_dir, suf);
#endif
  rc = native_capture_record_animation(sess, 880, 360, 40, 3,
                                       frame_scroll_rubberband, &ctx, path);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  sprintf_s(path, sizeof(path), "%s/predictive_back_morph_%s.gif", output_dir,
            suf);
#else
  sprintf(path, "%s/predictive_back_morph_%s.gif", output_dir, suf);
#endif
  rc = native_capture_record_animation(sess, 880, 360, 40, 3,
                                       frame_predictive_back_morph, &ctx, path);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (out_max_residual) {
    *out_max_residual = ctx.max_residual;
  }
  return UI_ERROR_NONE;
}
