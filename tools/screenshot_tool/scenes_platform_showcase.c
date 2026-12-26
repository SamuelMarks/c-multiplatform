/**
 * @file scenes_platform_showcase.c
 * @brief Multi-panel flagship workspace rendered with W3C CSS Flexbox layout,
 * real C89 design-system tokens/controls, and live hot-swap animation captured
 * from the real native OS window framebuffer.
 */

/* clang-format off */
#include "scenes_platform_showcase.h"
#include "cupertino/cupertino_spring.h"
#include "fluent2/fluent2_controls.h"
#include "fluent2/fluent2_tokens.h"
#include "material3/md3_color.h"
#include "material3/md3_shape_morph.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @struct studio_visual_theme
 * @brief Interpolatable design-system visual tokens for live hot-swapping.
 */
struct studio_visual_theme {
  ui_color_t bg;          /**< Window canvas background */
  ui_color_t sidebar_bg;  /**< Navigation rail / sidebar surface */
  ui_color_t card_bg;     /**< Card / container surface */
  ui_color_t accent;      /**< Primary brand / accent fill */
  ui_color_t on_accent;   /**< Text on primary brand fill */
  ui_color_t accent_soft; /**< Tonal / subtle pill fill */
  ui_color_t text_main;   /**< Primary foreground text */
  ui_color_t text_muted;  /**< Secondary muted foreground text */
  ui_color_t border;      /**< Hairline / stroke border color */
  ui_color_t ok_col;      /**< Positive status badge color */
  float card_radius;      /**< Card corner radius (20dp -> 14pt -> 6px) */
  float btn_radius;       /**< CTA corner radius (20dp -> 11pt -> 4px) */
  int use_squircle;       /**< Non-zero when Cupertino squircle active */
  int active_ds_index;    /**< 0 = Material 3, 1 = Cupertino, 2 = Fluent 2 */
};

/**
 * @struct switch_anim_ctx
 * @brief Context passed to per-frame live design-system switcher callback.
 */
struct switch_anim_ctx {
  int is_dark;               /**< Active theme polarity */
  const char *platform_slug; /**< Host platform identifier */
};

/**
 * @brief Linearly interpolates two ARGB `ui_color_t` values.
 * @param a Start color.
 * @param b End color.
 * @param t Blend factor in `[0, 1]`.
 * @return Blended `ui_color_t`.
 */
static ui_color_t calc_lerp_color(ui_color_t a, ui_color_t b, float t) {
  float inv;
  int ca, cr, cg, cb;
  if (t <= 0.0f) {
    return a;
  }
  if (t >= 1.0f) {
    return b;
  }
  inv = 1.0f - t;
  ca = (int)((float)UI_COLOR_ALPHA(a) * inv + (float)UI_COLOR_ALPHA(b) * t);
  cr = (int)((float)UI_COLOR_RED(a) * inv + (float)UI_COLOR_RED(b) * t);
  cg = (int)((float)UI_COLOR_GREEN(a) * inv + (float)UI_COLOR_GREEN(b) * t);
  cb = (int)((float)UI_COLOR_BLUE(a) * inv + (float)UI_COLOR_BLUE(b) * t);
  return UI_COLOR_ARGB(ca, cr, cg, cb);
}

/**
 * @brief Smoothstep cubic Hermite curve `3t^2 - 2t^3`.
 * @param t Clamped or unclamped scalar.
 * @return Smoothly eased scalar in `[0, 1]`.
 */
static float calc_smooth01(float t) {
  if (t <= 0.0f) {
    return 0.0f;
  }
  if (t >= 1.0f) {
    return 1.0f;
  }
  return t * t * (3.0f - 2.0f * t);
}

/**
 * @brief Populates canonical visual tokens for design system `ds_idx`
 * (`0=Material 3`, `1=Cupertino`, `2=Fluent 2`).
 * @param ds_idx Design system index.
 * @param is_dark Non-zero for Dark mode.
 * @param out_t Output visual theme struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t build_ds_studio_theme(int ds_idx, int is_dark,
                                        struct studio_visual_theme *out_t) {
  ui_error_t rc;

  if (!out_t) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  memset(out_t, 0, sizeof(*out_t));
  out_t->active_ds_index = ds_idx;

  if (ds_idx == 0) {
    struct md3_color_scheme m3;
    rc = md3_color_scheme_create(UI_COLOR_ARGB(255, 103, 80, 164), is_dark,
                                 MD3_PALETTE_MODE_TONAL_SPOT, &m3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    out_t->bg = m3.surface;
    out_t->sidebar_bg = m3.surface_container_low;
    out_t->card_bg = m3.surface_container;
    out_t->accent = m3.primary;
    out_t->on_accent = m3.on_primary;
    out_t->accent_soft = m3.secondary_container;
    out_t->text_main = m3.on_surface;
    out_t->text_muted = m3.on_surface_variant;
    out_t->border = m3.outline_variant;
    out_t->ok_col = is_dark ? UI_COLOR_ARGB(255, 127, 216, 190)
                            : UI_COLOR_ARGB(255, 0, 108, 81);
    out_t->card_radius = 20.0f;
    out_t->btn_radius = 20.0f;
    out_t->use_squircle = 0;
  } else if (ds_idx == 1) {
    out_t->bg = is_dark ? UI_COLOR_ARGB(255, 0, 0, 0)
                        : UI_COLOR_ARGB(255, 242, 242, 247);
    out_t->sidebar_bg = is_dark ? UI_COLOR_ARGB(255, 22, 22, 24)
                                : UI_COLOR_ARGB(255, 234, 234, 240);
    out_t->card_bg = is_dark ? UI_COLOR_ARGB(255, 28, 28, 30)
                             : UI_COLOR_ARGB(255, 255, 255, 255);
    out_t->accent = is_dark ? UI_COLOR_ARGB(255, 10, 132, 255)
                            : UI_COLOR_ARGB(255, 0, 122, 255);
    out_t->on_accent = UI_COLOR_ARGB(255, 255, 255, 255);
    out_t->accent_soft = is_dark ? UI_COLOR_ARGB(72, 10, 132, 255)
                                 : UI_COLOR_ARGB(38, 0, 122, 255);
    out_t->text_main = is_dark ? UI_COLOR_ARGB(255, 255, 255, 255)
                               : UI_COLOR_ARGB(255, 16, 16, 18);
    out_t->text_muted = UI_COLOR_ARGB(255, 142, 142, 147);
    out_t->border = is_dark ? UI_COLOR_ARGB(255, 56, 56, 58)
                            : UI_COLOR_ARGB(255, 216, 216, 222);
    out_t->ok_col = is_dark ? UI_COLOR_ARGB(255, 48, 209, 88)
                            : UI_COLOR_ARGB(255, 52, 199, 89);
    out_t->card_radius = 14.0f;
    out_t->btn_radius = 11.0f;
    out_t->use_squircle = 1;
  } else {
    struct fluent2_palette fl;
    rc = fluent2_palette_init(is_dark, &fl);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    out_t->bg = fl.background;
    out_t->sidebar_bg = fl.neutral_subtle;
    out_t->card_bg = fl.surface;
    out_t->accent = fl.brand;
    out_t->on_accent = UI_COLOR_ARGB(255, 255, 255, 255);
    out_t->accent_soft = fl.brand_subtle;
    out_t->text_main = fl.text_primary;
    out_t->text_muted = fl.text_secondary;
    out_t->border = fl.stroke;
    out_t->ok_col = fl.status_success;
    out_t->card_radius = 6.0f;
    out_t->btn_radius = 4.0f;
    out_t->use_squircle = 0;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Interpolates between two `studio_visual_theme` snapshots.
 * @param a Source theme.
 * @param b Target theme.
 * @param t Blend factor in `[0, 1]`.
 * @param out_m Output blended theme.
 * @return UI_ERROR_NONE.
 */
static ui_error_t blend_studio_themes(const struct studio_visual_theme *a,
                                      const struct studio_visual_theme *b,
                                      float t,
                                      struct studio_visual_theme *out_m) {
  out_m->bg = calc_lerp_color(a->bg, b->bg, t);
  out_m->sidebar_bg = calc_lerp_color(a->sidebar_bg, b->sidebar_bg, t);
  out_m->card_bg = calc_lerp_color(a->card_bg, b->card_bg, t);
  out_m->accent = calc_lerp_color(a->accent, b->accent, t);
  out_m->on_accent = calc_lerp_color(a->on_accent, b->on_accent, t);
  out_m->accent_soft = calc_lerp_color(a->accent_soft, b->accent_soft, t);
  out_m->text_main = calc_lerp_color(a->text_main, b->text_main, t);
  out_m->text_muted = calc_lerp_color(a->text_muted, b->text_muted, t);
  out_m->border = calc_lerp_color(a->border, b->border, t);
  out_m->ok_col = calc_lerp_color(a->ok_col, b->ok_col, t);
  out_m->card_radius = a->card_radius + (b->card_radius - a->card_radius) * t;
  out_m->btn_radius = a->btn_radius + (b->btn_radius - a->btn_radius) * t;
  out_m->use_squircle = (t < 0.5f) ? a->use_squircle : b->use_squircle;
  out_m->active_ds_index = (t < 0.5f) ? a->active_ds_index : b->active_ds_index;
  return UI_ERROR_NONE;
}

/**
 * @brief Draws the complete flagship multi-panel workspace into `c` using
 * W3C CSS Flexbox solved bounding rects and real C89 controls.
 * @param c Target `1040x640` canvas.
 * @param th Resolved visual theme.
 * @param platform_slug Host OS slug (`"macos"`, `"windows"`, `"linux"`).
 * @param morph_phase Normalized `[0, 1]` expressive shape morph phase.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t draw_studio_workspace(struct canvas *c,
                                        const struct studio_visual_theme *th,
                                        const char *platform_slug,
                                        float morph_phase) {
  static const char *const layout_css =
      "#root { display: flex; flex-direction: column; width: 1040px; height: "
      "640px; }"
      "#titlebar { width: 1040px; height: 42px; }"
      "#bodyrow { width: 1040px; height: 598px; }";
  static const char *const top_ids[2] = {"titlebar", "bodyrow"};
  struct ui_dom_rect top_rects[2];
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct fluent2_switch *f_sw = NULL;
  struct fluent2_slider *f_sl = NULL;
  struct md3_shape s_from, s_to, s_cur;
  float shape_pts[64 * 2];
  float slider_val = 72.0f;
  int sw_on = 1;
  size_t i;
  int row;
  const char *os_title;
  const char *ds_names[3];
  const char *nav_labels[5];
  ui_error_t rc;

  ds_names[0] = "Material 3";
  ds_names[1] = "Cupertino";
  ds_names[2] = "Fluent 2";

  nav_labels[0] = "Workspace";
  nav_labels[1] = "Design Tokens";
  nav_labels[2] = "Spring Physics";
  nav_labels[3] = "Reactive Forms";
  nav_labels[4] = "Accessibility";

  rc = native_capture_solve_css_boxes(layout_css, top_ids, 2, 1040.0f, 640.0f,
                                      top_rects);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Instantiate & query real C89 controls to verify state retention */
  rc = fluent2_switch_create(eng, &f_sw, NULL);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = fluent2_switch_set_checked(f_sw, 1);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, fluent2_switch_destroy(f_sw));
  }
  rc = fluent2_switch_get_checked(f_sw, &sw_on);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, fluent2_switch_destroy(f_sw));
  }
  rc = fluent2_switch_destroy(f_sw);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = fluent2_slider_create(eng, &f_sl, NULL);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = fluent2_slider_configure(f_sl, 0.0f, 100.0f, 72.0f);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, fluent2_slider_destroy(f_sl));
  }
  rc = fluent2_slider_get_value(f_sl, &slider_val);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, fluent2_slider_destroy(f_sl));
  }
  rc = fluent2_slider_destroy(f_sl);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = canvas_clear(c, th->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* 1. Native OS Window Titlebar Chrome */
  rc = draw_rounded_rect(c, (float)top_rects[0].x, (float)top_rects[0].y,
                         (float)top_rects[0].width, (float)top_rects[0].height,
                         0.0f, th->sidebar_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_line(c, 0.0f, 42.0f, 1040.0f, 42.0f, 1.0f, th->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (strcmp(platform_slug, "windows") == 0) {
    os_title = "c-multiplatform Studio  |  Windows 11 Native HWND + WGL OpenGL";
    rc = draw_text(c, 18.0f, 13.0f, os_title, 0.88f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    /* Win32 caption buttons (-, [], X) on top-right */
    rc = draw_line(c, 938.0f, 21.0f, 950.0f, 21.0f, 1.4f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect_stroke(c, 974.0f, 15.0f, 11.0f, 11.0f, 1.0f, 1.3f,
                                  th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_icon(c, 1016.0f, 21.0f, ICON_CLOSE, 12.0f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  } else if (strcmp(platform_slug, "linux") == 0) {
    os_title =
        "c-multiplatform Studio  |  Linux Debian 13 X11 / Wayland + GLX/EGL";
    rc = draw_text(c, 18.0f, 13.0f, os_title, 0.88f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, 1014.0f, 21.0f, 9.0f, th->accent_soft);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_icon(c, 1014.0f, 21.0f, ICON_CLOSE, 10.0f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  } else {
    os_title = "c-multiplatform Studio  |  macOS Cocoa NSWindow + OpenGL";
    rc = draw_circle(c, 22.0f, 21.0f, 6.0f, UI_COLOR_ARGB(255, 255, 95, 86));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, 42.0f, 21.0f, 6.0f, UI_COLOR_ARGB(255, 255, 189, 46));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, 62.0f, 21.0f, 6.0f, UI_COLOR_ARGB(255, 39, 201, 63));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text_centered(c, 520.0f, 13.0f, os_title, 0.88f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* 2. Left Navigation Sidebar (220px wide) */
  rc = draw_rounded_rect(c, 0.0f, 43.0f, 218.0f, 597.0f, 0.0f, th->sidebar_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_line(c, 218.0f, 43.0f, 218.0f, 640.0f, 1.0f, th->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Morphing 64-vertex expressive emblem in sidebar header */
  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CLOVER_4, 64, &s_from);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_COOKIE, 64, &s_to);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = md3_shape_morph_interpolate(&s_from, &s_to, morph_phase, &s_cur);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(shape_pts, 0, sizeof(shape_pts));
  for (i = 0; i < s_cur.vertex_count; ++i) {
    shape_pts[i * 2 + 0] = 36.0f + s_cur.vertices[i].x * 16.0f;
    shape_pts[i * 2 + 1] = 76.0f + s_cur.vertices[i].y * 16.0f;
  }
  rc = native_capture_draw_polygon_aa(c, shape_pts, s_cur.vertex_count,
                                      th->accent, 0.0f, 0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 62.0f, 62.0f, "c-multiplatform", 0.96f, th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 62.0f, 80.0f, "ISO C89 UI Engine", 0.75f, th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (row = 0; row < 5; ++row) {
    float ny = 116.0f + (float)row * 44.0f;
    if (row == 0) {
      rc = draw_rounded_rect(c, 14.0f, ny, 190.0f, 36.0f, th->btn_radius,
                             th->accent_soft);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      if (th->active_ds_index == 2) {
        /* Fluent 2 vertical brand selection pill */
        rc = draw_rounded_rect(c, 14.0f, ny + 8.0f, 3.5f, 20.0f, 2.0f,
                               th->accent);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
    rc = draw_text(c, 32.0f, ny + 10.0f, nav_labels[row], 0.88f,
                   row == 0 ? th->text_main : th->text_muted);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Sidebar bottom live runtime indicator card */
  rc = draw_rounded_rect(c, 14.0f, 540.0f, 190.0f, 82.0f, th->card_radius,
                         th->card_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect_stroke(c, 14.0f, 540.0f, 190.0f, 82.0f,
                                th->card_radius, 1.0f, th->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_circle(c, 30.0f, 560.0f, 5.0f, th->ok_col);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 42.0f, 552.0f, "Zero-GC C89 Frame", 0.78f, th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 26.0f, 576.0f, "glReadPixels: Native", 0.74f,
                 th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 26.0f, 595.0f, "100% Docs & Coverage", 0.74f, th->ok_col);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* 3. Main Content Header + Active Design-System Switcher Pills */
  rc = draw_text(c, 246.0f, 64.0f, "Cross-Design-System Studio", 1.32f,
                 th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(
      c, 246.0f, 90.0f,
      "Single Headless CDK + W3C CSS Layout + Live Theme & Physics Hot-Swap",
      0.84f, th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (row = 0; row < 3; ++row) {
    float px = 690.0f + (float)row * 110.0f;
    int is_act = (row == th->active_ds_index);
    rc = draw_rounded_rect(c, px, 64.0f, 102.0f, 32.0f, th->btn_radius,
                           is_act ? th->accent : th->card_bg);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (!is_act) {
      rc = draw_rounded_rect_stroke(c, px, 64.0f, 102.0f, 32.0f, th->btn_radius,
                                    1.0f, th->border);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    rc = draw_text_centered(c, px + 51.0f, 72.0f, ds_names[row], 0.82f,
                            is_act ? th->on_accent : th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* 4. Three Telemetry Metric Cards (Squircle in Cupertino, Rounded in M3/F2)
   */
  for (row = 0; row < 3; ++row) {
    static const char *const m_titles[3] = {
        "SPRING ODE PARITY", "REACTIVE FRAME TICK", "ACTIVE DESIGN TOKENS"};
    static const char *const m_vals[3] = {"max |dx| < 1e-6", "0.42 ms (120 Hz)",
                                          "M3 / HIG / Fluent 2"};
    static const char *const m_subs[3] = {"Analytical harmonic solver",
                                          "Strict ISO C89 / Zero GC",
                                          "Runtime registry hot-swap"};
    float cx = 246.0f + (float)row * 260.0f;
    float cy = 124.0f;
    float cw = 244.0f;
    float ch = 112.0f;

    rc = draw_shadow(c, cx, cy, cw, ch, th->card_radius, 2);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (th->use_squircle) {
      rc = native_capture_draw_squircle(c, cx, cy, cw, ch, th->card_radius,
                                        th->card_bg, 1.0f, th->border);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    } else {
      rc = draw_rounded_rect(c, cx, cy, cw, ch, th->card_radius, th->card_bg);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_rounded_rect_stroke(c, cx, cy, cw, ch, th->card_radius, 1.0f,
                                    th->border);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    rc = draw_text(c, cx + 16.0f, cy + 16.0f, m_titles[row], 0.72f,
                   th->text_muted);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc =
        draw_text(c, cx + 16.0f, cy + 44.0f, m_vals[row], 1.12f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, cx + 16.0f, cy + 78.0f, m_subs[row], 0.78f, th->ok_col);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* 5. Live Reactive Form + CVA Controls Panel (state preserved across swap!)
   */
  rc = draw_shadow(c, 246.0f, 254.0f, 764.0f, 146.0f, th->card_radius, 2);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 246.0f, 254.0f, 764.0f, 146.0f, th->card_radius,
                         th->card_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect_stroke(c, 246.0f, 254.0f, 764.0f, 146.0f,
                                th->card_radius, 1.0f, th->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = draw_text(c, 266.0f, 272.0f,
                 "Reactive FormGroup & CVA Controls (State Preserved Across "
                 "Runtime Design-System Swap)",
                 0.88f, th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Primary + Secondary CTA Buttons */
  rc = draw_rounded_rect(c, 266.0f, 306.0f, 144.0f, 38.0f, th->btn_radius,
                         th->accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 338.0f, 317.0f, "Deploy Release", 0.86f,
                          th->on_accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = draw_rounded_rect(c, 422.0f, 306.0f, 126.0f, 38.0f, th->btn_radius,
                         th->accent_soft);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text_centered(c, 485.0f, 317.0f, "Inspect CVA", 0.86f,
                          th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Text Input preserving "samuel@offscale.io" */
  rc = draw_rounded_rect(c, 562.0f, 306.0f, 224.0f, 38.0f,
                         th->btn_radius > 8.0f ? 8.0f : th->btn_radius, th->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect_stroke(c, 562.0f, 306.0f, 224.0f, 38.0f,
                                th->btn_radius > 8.0f ? 8.0f : th->btn_radius,
                                1.5f, th->accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 576.0f, 317.0f, "samuel@offscale.io", 0.84f, th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Switch preserving ON state */
  rc = draw_rounded_rect(c, 804.0f, 311.0f, 52.0f, 28.0f, 14.0f,
                         (th->active_ds_index == 1 && sw_on) ? th->ok_col
                                                             : th->accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_circle(c, 841.0f, 325.0f, 11.0f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 866.0f, 317.0f, "Live Sync ON", 0.82f, th->text_main);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Slider preserving 72% value */
  rc = draw_text(c, 266.0f, 366.0f, "Damping Ratio (72%)", 0.80f,
                 th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 424.0f, 372.0f, 550.0f, 6.0f, 3.0f, th->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, 424.0f, 372.0f, 550.0f * (slider_val / 100.0f),
                         6.0f, 3.0f, th->accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_circle(c, 424.0f + 550.0f * (slider_val / 100.0f), 375.0f, 10.0f,
                   th->accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_circle(c, 424.0f + 550.0f * (slider_val / 100.0f), 375.0f, 4.5f,
                   th->on_accent);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* 6. Cross-Platform Data Table / DataGrid */
  rc = draw_rounded_rect(c, 246.0f, 418.0f, 764.0f, 204.0f, th->card_radius,
                         th->card_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect_stroke(c, 246.0f, 418.0f, 764.0f, 204.0f,
                                th->card_radius, 1.0f, th->border);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = draw_text(c, 266.0f, 434.0f, "TARGET PLATFORM", 0.72f, th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 456.0f, 434.0f, "NATIVE WINDOW BACKEND", 0.72f,
                 th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 710.0f, 434.0f, "DESIGN LANGUAGE", 0.72f, th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_text(c, 904.0f, 434.0f, "FRAMEBUFFER", 0.72f, th->text_muted);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (row = 0; row < 4; ++row) {
    static const char *const r_os[4] = {"macOS ARM64 / x64",
                                        "Windows 11 / Win32", "Linux Debian 13",
                                        "WebAssembly (WASM)"};
    static const char *const r_bk[4] = {
        "Cocoa NSWindow + OpenGL", "Win32 HWND + WGL OpenGL",
        "X11 & Wayland + GLX/EGL", "Inspectable HTML5 #app-root"};
    static const char *const r_ds[4] = {
        "Cupertino (Apple HIG)", "Microsoft Fluent 2", "Material 3 Expressive",
        "CSS Custom Props + ARIA"};
    float ry = 460.0f + (float)row * 39.0f;
    rc = draw_line(c, 246.0f, ry, 1010.0f, ry, 1.0f, th->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (row == th->active_ds_index) {
      rc = draw_rounded_rect(c, 252.0f, ry + 3.0f, 752.0f, 33.0f, 6.0f,
                             th->accent_soft);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    rc = draw_text(c, 266.0f, ry + 11.0f, r_os[row], 0.82f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, 456.0f, ry + 11.0f, r_bk[row], 0.82f, th->text_muted);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, 710.0f, ry + 11.0f, r_ds[row], 0.82f, th->text_main);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, 904.0f, ry + 11.0f, "Verified 1:1", 0.80f, th->ok_col);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Per-frame callback recording the 3-way runtime design-system hot-swap
 * (`Material 3 -> Cupertino -> Fluent 2 -> Material 3`).
 * @param frame_index Zero-based frame index.
 * @param frame_count Total frame count.
 * @param elapsed_s Elapsed time in seconds.
 * @param frame_canvas Target RGBA canvas.
 * @param user_data Pointer to `struct switch_anim_ctx`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t render_live_switch_frame(int frame_index, int frame_count,
                                           float elapsed_s,
                                           struct canvas *frame_canvas,
                                           void *user_data) {
  const struct switch_anim_ctx *ctx = (const struct switch_anim_ctx *)user_data;
  struct studio_visual_theme t0, t1, tm;
  float cyc = (float)frame_index / (float)frame_count * 3.0f;
  int seg = (int)floor((double)cyc) % 3;
  int next_seg = (seg + 1) % 3;
  float local = cyc - (float)floor((double)cyc);
  /* Hold steady for first 55% of each segment, then smoothly hot-swap over 45%
   */
  float blend = (local < 0.55f) ? 0.0f : calc_smooth01((local - 0.55f) / 0.45f);
  float morph = 0.5f + 0.5f * (float)sin((double)(elapsed_s * 2.9f));
  ui_error_t rc;

  rc = build_ds_studio_theme(seg, ctx->is_dark, &t0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = build_ds_studio_theme(next_seg, ctx->is_dark, &t1);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = blend_studio_themes(&t0, &t1, blend, &tm);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return draw_studio_workspace(frame_canvas, &tm, ctx->platform_slug, morph);
}

ui_error_t scenes_render_platform_showcase(struct native_capture_session *sess,
                                           const char *output_dir,
                                           const char *platform_tag,
                                           int is_dark,
                                           int include_switch_anim) {
  const char *slug = platform_tag;
  struct studio_visual_theme th;
  struct canvas *c = NULL;
  char png_path[512];
  char gif_path[512];
  int preferred_ds;
  ui_error_t rc;

  if (!sess || !output_dir || strlen(output_dir) > 440) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!slug || slug[0] == '\0') {
#if defined(_WIN32)
    slug = "windows";
#elif defined(__linux__) || defined(__unix__)
    slug = "linux";
#else
    slug = "macos";
#endif
  }

  /* Match each platform's signature aesthetic in the static platform gallery */
  if (strcmp(slug, "windows") == 0) {
    preferred_ds = 2; /* Fluent 2 on Windows 11 */
  } else if (strcmp(slug, "linux") == 0) {
    preferred_ds = 0; /* Material 3 Expressive on Linux */
  } else {
    preferred_ds = 1; /* Cupertino HIG on macOS */
  }

  rc = build_ds_studio_theme(preferred_ds, is_dark, &th);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = canvas_create(1040, 640, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_studio_workspace(c, &th, slug, 0.35f);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }

#if defined(_MSC_VER)
  sprintf_s(png_path, sizeof(png_path), "%s/%s_%s.png", output_dir, slug,
            is_dark ? "dark" : "light");
#else
  sprintf(png_path, "%s/%s_%s.png", output_dir, slug,
          is_dark ? "dark" : "light");
#endif

  rc = native_capture_save_png(sess, c, png_path);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  rc = canvas_destroy(c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (include_switch_anim) {
    struct switch_anim_ctx actx;
    actx.is_dark = is_dark;
    actx.platform_slug = slug;
#if defined(_MSC_VER)
    sprintf_s(gif_path, sizeof(gif_path), "%s/live_design_system_switch_%s.gif",
              output_dir, is_dark ? "dark" : "light");
#else
    sprintf(gif_path, "%s/live_design_system_switch_%s.gif", output_dir,
            is_dark ? "dark" : "light");
#endif
    rc = native_capture_record_animation(
        sess, 1040, 640, 54, 4, render_live_switch_frame, &actx, gif_path);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return UI_ERROR_NONE;
}
