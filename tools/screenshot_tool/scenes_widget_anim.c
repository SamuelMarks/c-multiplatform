/**
 * @file scenes_widget_anim.c
 * @brief Clean interactive widget animations (8 widget families x 3 design
 * systems x Light/Dark) driven by real C89 physics & widget state machines and
 * captured via real OS window `glReadPixels`.
 */

/* clang-format off */
#include "scenes_widget_matrix.h"
#include "cupertino/cupertino_button.h"
#include "cupertino/cupertino_dynamic_island.h"
#include "cupertino/cupertino_refresh.h"
#include "cupertino/cupertino_sheet.h"
#include "cupertino/cupertino_spring.h"
#include "cupertino/cupertino_wheel.h"
#include "fluent2/fluent2_motion.h"
#include "fluent2/fluent2_surfaces.h"
#include "fluent2/fluent2_tokens.h"
#include "material3/md3_color.h"
#include "material3/md3_shape_morph.h"
#include "material3/md3_spring.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
/* clang-format on */

ui_error_t widget_matrix_init_palette(enum widget_ds_kind ds, int is_dark,
                                      struct widget_matrix_palette *out_pal) {
  ui_error_t rc;
  if (!out_pal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  memset(out_pal, 0, sizeof(*out_pal));
  out_pal->ds = ds;
  out_pal->is_dark = is_dark;

  if (ds == WIDGET_DS_MATERIAL3) {
    struct md3_color_scheme s;
    rc = md3_color_scheme_create(UI_COLOR_ARGB(255, 103, 80, 164), is_dark,
                                 MD3_PALETTE_MODE_TONAL_SPOT, &s);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    out_pal->bg = s.surface;
    out_pal->surface = s.surface_container;
    out_pal->surface_high = s.surface_container_high;
    out_pal->primary = s.primary;
    out_pal->on_primary = s.on_primary;
    out_pal->tonal = s.secondary_container;
    out_pal->on_tonal = s.on_secondary_container;
    out_pal->text = s.on_surface;
    out_pal->subtext = s.on_surface_variant;
    out_pal->border = s.outline_variant;
    out_pal->success = is_dark ? UI_COLOR_ARGB(255, 127, 216, 190)
                               : UI_COLOR_ARGB(255, 0, 108, 81);
    out_pal->warning = is_dark ? UI_COLOR_ARGB(255, 255, 185, 92)
                               : UI_COLOR_ARGB(255, 178, 94, 0);
    out_pal->danger = s.error;
  } else if (ds == WIDGET_DS_CUPERTINO) {
    out_pal->bg = is_dark ? UI_COLOR_ARGB(255, 0, 0, 0)
                          : UI_COLOR_ARGB(255, 242, 242, 247);
    out_pal->surface = is_dark ? UI_COLOR_ARGB(255, 28, 28, 30)
                               : UI_COLOR_ARGB(255, 255, 255, 255);
    out_pal->surface_high = is_dark ? UI_COLOR_ARGB(255, 44, 44, 46)
                                    : UI_COLOR_ARGB(255, 255, 255, 255);
    out_pal->primary = is_dark ? UI_COLOR_ARGB(255, 10, 132, 255)
                               : UI_COLOR_ARGB(255, 0, 122, 255);
    out_pal->on_primary = UI_COLOR_ARGB(255, 255, 255, 255);
    out_pal->tonal = is_dark ? UI_COLOR_ARGB(64, 10, 132, 255)
                             : UI_COLOR_ARGB(36, 0, 122, 255);
    out_pal->on_tonal = out_pal->primary;
    out_pal->text = is_dark ? UI_COLOR_ARGB(255, 255, 255, 255)
                            : UI_COLOR_ARGB(255, 12, 12, 14);
    out_pal->subtext = UI_COLOR_ARGB(255, 142, 142, 147);
    out_pal->border = is_dark ? UI_COLOR_ARGB(255, 58, 58, 60)
                              : UI_COLOR_ARGB(255, 214, 214, 220);
    out_pal->success = is_dark ? UI_COLOR_ARGB(255, 48, 209, 88)
                               : UI_COLOR_ARGB(255, 52, 199, 89);
    out_pal->warning = is_dark ? UI_COLOR_ARGB(255, 255, 159, 10)
                               : UI_COLOR_ARGB(255, 255, 149, 0);
    out_pal->danger = is_dark ? UI_COLOR_ARGB(255, 255, 69, 58)
                              : UI_COLOR_ARGB(255, 255, 59, 48);
  } else {
    struct fluent2_palette fl;
    rc = fluent2_palette_init(is_dark, &fl);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    out_pal->bg = fl.background;
    out_pal->surface = fl.surface;
    out_pal->surface_high = fl.surface_acrylic;
    out_pal->primary = fl.brand;
    out_pal->on_primary = UI_COLOR_ARGB(255, 255, 255, 255);
    out_pal->tonal = fl.brand_subtle;
    out_pal->on_tonal = is_dark ? UI_COLOR_ARGB(255, 118, 185, 255) : fl.brand;
    out_pal->text = fl.text_primary;
    out_pal->subtext = fl.text_secondary;
    out_pal->border = fl.stroke;
    out_pal->success = fl.status_success;
    out_pal->warning = fl.status_warning;
    out_pal->danger = fl.status_error;
  }
  return UI_ERROR_NONE;
}

/** @brief Symmetric `[0->1->0]` cycle helper for loopable micro-interactions.
 */
static float calc_pingpong(int idx, int count) {
  float u = (float)idx / (float)count;
  return (u < 0.5f) ? (u * 2.0f) : ((1.0f - u) * 2.0f);
}

/* 1. button_interaction.gif (280 x 116) */
static ui_error_t anim_button_cb(int f, int n, float t, struct canvas *c,
                                 void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  float u = (float)f / (float)n;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (p->ds == WIDGET_DS_MATERIAL3) {
    /* M3 Filled pill + radial touch ripple expansion + spring scale recoil */
    struct md3_spring_config cfg;
    float sc = 1.0f, vel = 0.0f;
    float rip_r = u * 96.0f;
    int rip_a = (int)((1.0f - u) * 86.0f);
    rc = md3_spring_get_config(MD3_SPRING_TOKEN_FAST_EFFECTS, &cfg);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    cfg.initial_position = 0.95f;
    cfg.target_position = 1.0f;
    rc = md3_spring_evaluate(&cfg, u * 0.45f, &sc, &vel);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    {
      float bw = 176.0f * sc, bh = 44.0f * sc;
      float bx = 140.0f - bw * 0.5f, by = 58.0f - bh * 0.5f;
      rc = draw_shadow(c, bx, by, bw, bh, bh * 0.5f, 2);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_rounded_rect(c, bx, by, bw, bh, bh * 0.5f, p->primary);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_circle(c, 128.0f, 58.0f, rip_r > 22.0f ? 22.0f : rip_r,
                       UI_COLOR_ARGB(rip_a, 255, 255, 255));
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      return draw_text_centered(c, 140.0f, 49.0f, "Confirm Order", 0.90f,
                                p->on_primary);
    }
  } else if (p->ds == WIDGET_DS_CUPERTINO) {
    /* Real cupertino_button press scale (0.96x) & opacity (0.60) spring */
    struct ui_engine *eng = (struct ui_engine *)0x1000;
    struct cupertino_button_descriptor desc;
    struct cupertino_button *btn = NULL;
    float press_w = (u > 0.22f && u < 0.58f) ? 1.0f : 0.0f;
    float sc = 1.0f, op = 1.0f;
    memset(&desc, 0, sizeof(desc));
    desc.style = CUPERTINO_BUTTON_FILLED;
    desc.text = "Continue";
    rc = cupertino_button_create(eng, &desc, &btn);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_button_set_pressed(btn, press_w > 0.5f ? 1 : 0);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_button_destroy(btn));
    }
    sc = btn->press_scale;
    op = btn->press_opacity;
    rc = cupertino_button_destroy(btn);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    {
      float bw = 174.0f * sc, bh = 44.0f * sc;
      ui_color_t col =
          UI_COLOR_ARGB((int)(op * 255.0f), UI_COLOR_RED(p->primary),
                        UI_COLOR_GREEN(p->primary), UI_COLOR_BLUE(p->primary));
      rc =
          native_capture_draw_squircle(c, 140.0f - bw * 0.5f, 58.0f - bh * 0.5f,
                                       bw, bh, 12.0f, col, 0.0f, 0);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      return draw_text_centered(c, 140.0f, 49.0f, "Continue", 0.94f,
                                p->on_primary);
    }
  } else {
    /* Fluent 2 Reveal Highlight cursor sweep + FastInvoke press */
    struct ui_rect bounds;
    float cx = 30.0f + u * 220.0f, cy = 58.0f;
    float ba = 0.0f, fa = 0.0f, hx = 0.0f, hy = 0.0f;
    bounds.x = 52.0f;
    bounds.y = 38.0f;
    bounds.width = 176.0f;
    bounds.height = 40.0f;
    rc = fluent2_reveal_evaluate(cx, cy, &bounds, 90.0f, &ba, &fa, &hx, &hy);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 52.0f, 38.0f, 176.0f, 40.0f, 4.0f, p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, hx, hy, 34.0f,
                     UI_COLOR_ARGB((int)(fa * 360.0f), UI_COLOR_RED(p->primary),
                                   UI_COLOR_GREEN(p->primary),
                                   UI_COLOR_BLUE(p->primary)));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect_stroke(c, 52.0f, 38.0f, 176.0f, 40.0f, 4.0f, 1.5f,
                                  ba > 0.25f ? p->primary : p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text_centered(c, 140.0f, 49.0f, "Fluent Reveal", 0.88f, p->text);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, cx, cy, 4.5f, p->primary);
  }
}

/* 2. switch_interaction.gif (280 x 116) */
static ui_error_t anim_switch_cb(int f, int n, float t, struct canvas *c,
                                 void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  float raw = calc_pingpong(f, n);
  float pos = raw, vel = 0.0f;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (p->ds == WIDGET_DS_MATERIAL3) {
    struct md3_spring_config cfg;
    rc = md3_spring_get_config(MD3_SPRING_TOKEN_FAST_SPATIAL, &cfg);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    cfg.initial_position = (f < n / 2) ? 0.0f : 1.0f;
    cfg.target_position = (f < n / 2) ? 1.0f : 0.0f;
    rc = md3_spring_evaluate(
        &cfg, ((float)(f % (n / 2)) / (float)(n / 2)) * 0.42f, &pos, &vel);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 108.0f, 40.0f, 64.0f, 36.0f, 18.0f,
                           pos > 0.5f ? p->primary : p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (pos <= 0.5f) {
      rc = draw_rounded_rect_stroke(c, 108.0f, 40.0f, 64.0f, 36.0f, 18.0f, 2.0f,
                                    p->subtext);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    rc = draw_circle(c, 126.0f + pos * 28.0f, 58.0f, 9.0f + pos * 4.0f,
                     pos > 0.5f ? p->on_primary : p->subtext);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (pos > 0.65f) {
      return draw_icon(c, 126.0f + pos * 28.0f, 58.0f, ICON_CHECK, 12.0f,
                       p->primary);
    }
    return UI_ERROR_NONE;
  } else if (p->ds == WIDGET_DS_CUPERTINO) {
    /* Apple thumb drag-stretch pill + SystemGreen track */
    float stretch = (float)sin((double)(raw * 3.14159265f)) * 7.0f;
    float tx = 115.0f + raw * (24.0f - stretch * 0.5f);
    rc = draw_rounded_rect(c, 111.0f, 42.0f, 58.0f, 32.0f, 16.0f,
                           raw > 0.45f ? p->success : p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_shadow(c, tx, 45.0f, 26.0f + stretch, 26.0f, 13.0f, 1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_rounded_rect(c, tx, 45.0f, 26.0f + stretch, 26.0f, 13.0f,
                             UI_COLOR_ARGB(255, 255, 255, 255));
  } else {
    rc = fluent2_motion_evaluate(FLUENT2_CURVE_POINT_TO_POINT, raw, &pos);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 114.0f, 46.0f, 52.0f, 24.0f, 12.0f,
                           pos > 0.5f ? p->primary : p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (pos <= 0.5f) {
      rc = draw_rounded_rect_stroke(c, 114.0f, 46.0f, 52.0f, 24.0f, 12.0f, 1.5f,
                                    p->subtext);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    return draw_circle(c, 126.0f + pos * 28.0f, 58.0f, 7.5f,
                       pos > 0.5f ? UI_COLOR_ARGB(255, 255, 255, 255)
                                  : p->subtext);
  }
}

/* 3. segmented_interaction.gif (280 x 116) */
static ui_error_t anim_segmented_cb(int f, int n, float t, struct canvas *c,
                                    void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  static const char *const items[3] = {"Day", "Week", "Month"};
  float cyc = ((float)f / (float)n) * 3.0f;
  int seg = (int)floor((double)cyc) % 3;
  int nxt = (seg + 1) % 3;
  float loc = cyc - (float)floor((double)cyc);
  float eased = (loc < 0.5f) ? 0.0f : ((loc - 0.5f) * 2.0f);
  float pill_idx;
  int i;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = fluent2_motion_evaluate(FLUENT2_CURVE_POINT_TO_POINT, eased, &eased);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  pill_idx = (nxt == 0 && seg == 2)
                 ? ((1.0f - eased) * 2.0f)
                 : ((float)seg + ((float)nxt - (float)seg) * eased);

  if (p->ds == WIDGET_DS_CUPERTINO) {
    rc = draw_rounded_rect(c, 22.0f, 38.0f, 236.0f, 38.0f, 10.0f, p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_shadow(c, 25.0f + pill_idx * 77.0f, 41.0f, 76.0f, 32.0f, 8.0f, 1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = native_capture_draw_squircle(c, 25.0f + pill_idx * 77.0f, 41.0f, 76.0f,
                                      32.0f, 8.0f, p->surface_high, 1.0f,
                                      p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  } else if (p->ds == WIDGET_DS_MATERIAL3) {
    rc = draw_rounded_rect_stroke(c, 22.0f, 38.0f, 236.0f, 38.0f, 19.0f, 1.2f,
                                  p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 23.0f + pill_idx * 78.0f, 39.0f, 78.0f, 36.0f,
                           18.0f, p->tonal);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  } else {
    rc = draw_rounded_rect(c, 22.0f, 38.0f, 236.0f, 38.0f, 6.0f, p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 34.0f + pill_idx * 78.0f, 72.0f, 54.0f, 3.0f,
                           1.5f, p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  for (i = 0; i < 3; ++i) {
    rc = draw_text_centered(c, 61.0f + (float)i * 78.0f, 49.0f, items[i], 0.84f,
                            p->text);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_ERROR_NONE;
}

/* 4. slider_interaction.gif (280 x 116) */
static ui_error_t anim_slider_cb(int f, int n, float t, struct canvas *c,
                                 void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  float v = 0.18f + 0.68f * calc_pingpong(f, n);
  float tx = 36.0f + v * 208.0f;
  char lbl[16];
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  sprintf_s(lbl, sizeof(lbl), "%d%%", (int)(v * 100.0f));
#else
  sprintf(lbl, "%d%%", (int)(v * 100.0f));
#endif

  if (p->ds == WIDGET_DS_MATERIAL3) {
    /* M3 2024 expressive thick track + gap + vertical handle + value bubble */
    rc =
        draw_rounded_rect(c, 36.0f, 62.0f, tx - 42.0f, 12.0f, 6.0f, p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, tx + 6.0f, 62.0f, 244.0f - (tx + 6.0f), 12.0f,
                           6.0f, p->tonal);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, tx - 2.5f, 52.0f, 5.0f, 32.0f, 2.5f, p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, tx - 22.0f, 20.0f, 44.0f, 24.0f, 12.0f,
                           p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_text_centered(c, tx, 24.0f, lbl, 0.76f, p->on_primary);
  } else if (p->ds == WIDGET_DS_CUPERTINO) {
    rc = draw_rounded_rect(c, 36.0f, 60.0f, 208.0f, 4.0f, 2.0f, p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 36.0f, 60.0f, tx - 36.0f, 4.0f, 2.0f, p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_shadow(c, tx - 13.0f, 49.0f, 26.0f, 26.0f, 13.0f, 2);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, tx, 62.0f, 13.0f, UI_COLOR_ARGB(255, 255, 255, 255));
  } else {
    rc = draw_rounded_rect(c, 36.0f, 60.0f, 208.0f, 4.0f, 2.0f, p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 36.0f, 60.0f, tx - 36.0f, 4.0f, 2.0f, p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, tx, 62.0f, 10.5f, p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle_stroke(c, tx, 62.0f, 10.5f, 1.5f, p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, tx, 62.0f, 5.5f, p->primary);
  }
}

/* 5. signature_morph.gif (280 x 176) */
static ui_error_t anim_signature_cb(int f, int n, float t, struct canvas *c,
                                    void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (p->ds == WIDGET_DS_MATERIAL3) {
    /* 64-vertex Expressive FAB morph: PILL -> CLOVER_4 -> COOKIE -> CIRCLE */
    static const enum md3_expressive_shape_type seq[4] = {
        MD3_EXPRESSIVE_SHAPE_PILL, MD3_EXPRESSIVE_SHAPE_CLOVER_4,
        MD3_EXPRESSIVE_SHAPE_COOKIE, MD3_EXPRESSIVE_SHAPE_CIRCLE};
    struct md3_shape sa, sb, sm;
    float pts[64 * 2];
    float cyc = ((float)f / (float)n) * 4.0f;
    int idx = (int)floor((double)cyc) % 4;
    float frac = cyc - (float)floor((double)cyc);
    size_t i;
    rc = md3_shape_create_expressive(seq[idx], 64, &sa);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = md3_shape_create_expressive(seq[(idx + 1) % 4], 64, &sb);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = md3_shape_morph_interpolate(&sa, &sb, frac, &sm);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    memset(pts, 0, sizeof(pts));
    for (i = 0; i < sm.vertex_count; ++i) {
      pts[i * 2 + 0] = 140.0f + sm.vertices[i].x * 54.0f;
      pts[i * 2 + 1] = 88.0f + sm.vertices[i].y * 54.0f;
    }
    rc = native_capture_draw_polygon_aa(c, pts, sm.vertex_count, p->primary,
                                        0.0f, 0);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_icon(c, 140.0f, 88.0f, ICON_EDIT, 22.0f, p->on_primary);
  } else if (p->ds == WIDGET_DS_CUPERTINO) {
    /* Real cupertino_dynamic_island COMPACT -> EXPANDED Now Playing card */
    struct ui_engine *eng = (struct ui_engine *)0x1000;
    struct cupertino_dynamic_island_descriptor desc;
    struct cupertino_dynamic_island *isl = NULL;
    float ix = 0.0f, iy = 0.0f, iw = 0.0f, ih = 0.0f, ir = 0.0f;
    float pp = calc_pingpong(f, n);
    int k;
    desc.initial_state = CUPERTINO_ISLAND_COMPACT;
    desc.initial_template = CUPERTINO_ISLAND_TEMPLATE_MEDIA;
    desc.screen_width = 280.0f;
    rc = cupertino_dynamic_island_create(eng, &desc, &isl);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_dynamic_island_set_state(isl, CUPERTINO_ISLAND_EXPANDED, 1);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc,
                                       cupertino_dynamic_island_destroy(isl));
    }
    rc = cupertino_dynamic_island_tick(isl, pp * 420.0f);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc,
                                       cupertino_dynamic_island_destroy(isl));
    }
    rc = cupertino_dynamic_island_get_bounds(isl, &ix, &iy, &iw, &ih, &ir);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc,
                                       cupertino_dynamic_island_destroy(isl));
    }
    rc = cupertino_dynamic_island_destroy(isl);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (iw > 248.0f) {
      float ratio = 248.0f / iw;
      iw = 248.0f;
      ih *= ratio;
      ix = 16.0f;
    }
    rc = draw_shadow(c, ix, 20.0f, iw, ih, ir, 3);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = native_capture_draw_squircle(c, ix, 20.0f, iw, ih, ir,
                                      UI_COLOR_ARGB(255, 16, 16, 18), 1.0f,
                                      UI_COLOR_ARGB(255, 58, 58, 62));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (ih > 64.0f) {
      rc = draw_rounded_rect(c, ix + 14.0f, 34.0f, 36.0f, 36.0f, 8.0f,
                             p->primary);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_text(c, ix + 60.0f, 36.0f, "Solaris Synth", 0.82f,
                     UI_COLOR_ARGB(255, 255, 255, 255));
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_text(c, ix + 60.0f, 54.0f, "Dynamic Island Live", 0.72f,
                     UI_COLOR_ARGB(255, 160, 160, 168));
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    for (k = 0; k < 5; ++k) {
      float bh = 8.0f + 10.0f * (float)fabs(sin((double)(t * 6.0f + (float)k)));
      rc = draw_rounded_rect(c, ix + iw - 44.0f + (float)k * 6.0f,
                             20.0f + ih * 0.5f - bh * 0.5f, 3.5f, bh, 1.5f,
                             p->success);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    return UI_ERROR_NONE;
  } else {
    /* Fluent 2 SplitButton invoking Acrylic Flyout menu */
    float open_p = 0.0f;
    rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, calc_pingpong(f, n),
                                 &open_p);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 52.0f, 18.0f, 176.0f, 36.0f, 4.0f, p->primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, 194.0f, 22.0f, 194.0f, 50.0f, 1.0f,
                   UI_COLOR_ARGB(110, 255, 255, 255));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, 68.0f, 28.0f, "New Build", 0.86f, p->on_primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_icon(c, 211.0f, 36.0f, ICON_ARROW_DOWN, 12.0f, p->on_primary);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (open_p < 0.08f) {
      return UI_ERROR_NONE;
    }
    {
      float fy = 58.0f + (1.0f - open_p) * (-10.0f);
      int fa = (int)(open_p * 255.0f);
      ui_color_t sbg =
          UI_COLOR_ARGB(fa, UI_COLOR_RED(p->surface),
                        UI_COLOR_GREEN(p->surface), UI_COLOR_BLUE(p->surface));
      ui_color_t stxt =
          UI_COLOR_ARGB(fa, UI_COLOR_RED(p->text), UI_COLOR_GREEN(p->text),
                        UI_COLOR_BLUE(p->text));
      rc = draw_shadow(c, 52.0f, fy, 176.0f, 96.0f, 8.0f, 3);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_rounded_rect(c, 52.0f, fy, 176.0f, 96.0f, 8.0f, sbg);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_rounded_rect_stroke(c, 52.0f, fy, 176.0f, 96.0f, 8.0f, 1.0f,
                                    p->border);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_text(c, 66.0f, fy + 14.0f, "Release Target (LTO)", 0.78f, stxt);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_text(c, 66.0f, fy + 40.0f, "MSVC Wine Matrix", 0.78f, stxt);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      return draw_text(c, 66.0f, fy + 66.0f, "WebAssembly DOM", 0.78f, stxt);
    }
  }
}

/* 6. sheet_detent.gif (280 x 176) */
static ui_error_t anim_sheet_cb(int f, int n, float t, struct canvas *c,
                                void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct cupertino_sheet_descriptor sdesc;
  struct cupertino_sheet *sh = NULL;
  float pp = calc_pingpong(f, n);
  float bg_sc = 1.0f, bg_rad = 0.0f;
  float sh_h = 40.0f + pp * 96.0f;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(&sdesc, 0, sizeof(sdesc));
  sdesc.mode = CUPERTINO_SHEET_MODE_BOTTOM_SHEET;
  sdesc.detent =
      pp > 0.5f ? CUPERTINO_SHEET_DETENT_LARGE : CUPERTINO_SHEET_DETENT_MEDIUM;
  sdesc.show_drag_grabber = 1;
  rc = cupertino_sheet_create(eng, &sdesc, &sh);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = cupertino_sheet_get_parent_card_scale(sh, pp, &bg_sc, &bg_rad);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, cupertino_sheet_destroy(sh));
  }
  rc = cupertino_sheet_destroy(sh);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Parent backdrop card scaling down to 0.92x as sheet rises */
  {
    float pw = 248.0f * bg_sc, ph = 144.0f * bg_sc;
    rc = draw_rounded_rect(c, 140.0f - pw * 0.5f, 12.0f, pw, ph, bg_rad + 4.0f,
                           p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 0.0f, 0.0f, 280.0f, 176.0f, 0.0f,
                           UI_COLOR_ARGB((int)(pp * 90.0f), 0, 0, 0));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  /* Rising detented sheet / dialog surface */
  {
    float rad = (p->ds == WIDGET_DS_FLUENT2) ? 8.0f : 18.0f;
    float sy = 176.0f - sh_h;
    rc = draw_shadow(c, 14.0f, sy, 252.0f, sh_h + 16.0f, rad, 4);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 14.0f, sy, 252.0f, sh_h + 16.0f, rad,
                           p->surface_high);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, 122.0f, sy + 9.0f, 36.0f, 4.5f, 2.2f, p->subtext);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, 30.0f, sy + 24.0f,
                   pp > 0.5f ? "Expanded Detent (92%)" : "Medium Detent (50%)",
                   0.84f, p->text);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_text(c, 30.0f, sy + 46.0f, "Magnetic velocity projection",
                     0.74f, p->subtext);
  }
}

/* 7. picker_interaction.gif (280 x 176) */
static ui_error_t anim_picker_cb(int f, int n, float t, struct canvas *c,
                                 void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (p->ds == WIDGET_DS_CUPERTINO) {
    struct ui_engine *eng = (struct ui_engine *)0x1000;
    struct cupertino_wheel_descriptor wd;
    struct cupertino_wheel *wh = NULL;
    static const char *const months[8] = {"January", "February", "March",
                                          "April",   "May",      "June",
                                          "July",    "August"};
    int k, st;
    wd.item_count = 8;
    wd.selected_index = 1;
    wd.viewport_height = 148.0f;
    wd.item_height = 28.0f;
    rc = cupertino_wheel_create(eng, &wd, &wh);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_wheel_drag_start(wh);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
    }
    rc = cupertino_wheel_drag_end(wh, 360.0f);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
    }
    for (st = 0; st <= f; ++st) {
      int ht = 0;
      rc = cupertino_wheel_tick(wh, 30.0f, &ht);
      if (rc != UI_ERROR_NONE) {
        return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
      }
    }
    rc = draw_rounded_rect(c, 24.0f, 14.0f, 232.0f, 148.0f, 12.0f, p->surface);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
    }
    rc = draw_rounded_rect(c, 34.0f, 74.0f, 212.0f, 28.0f, 7.0f, p->tonal);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
    }
    for (k = 0; k < 8; ++k) {
      float iy = 0.0f, isc = 1.0f, iop = 1.0f, ia = 0.0f;
      rc =
          cupertino_wheel_calculate_item_transform(wh, k, &iy, &isc, &iop, &ia);
      if (rc != UI_ERROR_NONE) {
        return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
      }
      if (iy > 8.0f && iy < 140.0f) {
        ui_color_t tc =
            UI_COLOR_ARGB((int)(iop * 255.0f), UI_COLOR_RED(p->text),
                          UI_COLOR_GREEN(p->text), UI_COLOR_BLUE(p->text));
        rc = draw_text_centered(c, 140.0f, 14.0f + iy, months[k], 0.84f * isc,
                                tc);
        if (rc != UI_ERROR_NONE) {
          return ui_error_coalesce_destroy(rc, cupertino_wheel_destroy(wh));
        }
      }
    }
    return cupertino_wheel_destroy(wh);
  } else {
    /* M3 Date Range sweep / Fluent 2 DatePicker active day glide */
    int end_day = 10 + (int)(calc_pingpong(f, n) * 8.0f);
    int d;
    float rad = (p->ds == WIDGET_DS_FLUENT2) ? 6.0f : 16.0f;
    rc = draw_rounded_rect(c, 20.0f, 12.0f, 240.0f, 152.0f, rad, p->surface);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect_stroke(c, 20.0f, 12.0f, 240.0f, 152.0f, rad, 1.0f,
                                  p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_text(c, 34.0f, 22.0f, "December 2026", 0.84f, p->text);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    for (d = 1; d <= 21; ++d) {
      int col = (d - 1) % 7;
      int row = (d - 1) / 7;
      float dx = 42.0f + (float)col * 32.0f;
      float dy = 58.0f + (float)row * 34.0f;
      char dbuf[8];
#if defined(_MSC_VER)
      sprintf_s(dbuf, sizeof(dbuf), "%d", d);
#else
      sprintf(dbuf, "%d", d);
#endif
      if (d >= 9 && d <= end_day) {
        rc =
            draw_rounded_rect(c, dx - 14.0f, dy - 12.0f, 28.0f, 24.0f,
                              (d == 9 || d == end_day) ? 12.0f : 4.0f,
                              (d == 9 || d == end_day) ? p->primary : p->tonal);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
      rc = draw_text_centered(c, dx, dy - 7.0f, dbuf, 0.76f,
                              (d == 9 || d == end_day) ? p->on_primary
                                                       : p->text);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    return UI_ERROR_NONE;
  }
}

/* 8. progress_interaction.gif (280 x 116) */
static ui_error_t anim_progress_cb(int f, int n, float t, struct canvas *c,
                                   void *ud) {
  const struct widget_matrix_palette *p =
      (const struct widget_matrix_palette *)ud;
  float u = (float)f / (float)n;
  int k;
  ui_error_t rc = canvas_clear(c, p->bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (t < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (p->ds == WIDGET_DS_CUPERTINO) {
    /* Real cupertino_refresh 8-spoke pull-to-refresh spinner */
    struct ui_engine *eng = (struct ui_engine *)0x1000;
    struct cupertino_refresh_descriptor rdesc;
    struct cupertino_refresh *ref = NULL;
    int active_spoke = 0;
    memset(&rdesc, 0, sizeof(rdesc));
    rdesc.trigger_distance = 60.0f;
    rdesc.resting_distance = 44.0f;
    rc = cupertino_refresh_create(eng, &rdesc, &ref);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = cupertino_refresh_handle_pull(ref, 20.0f + u * 55.0f);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_refresh_destroy(ref));
    }
    rc = cupertino_refresh_get_active_spoke(ref, &active_spoke);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, cupertino_refresh_destroy(ref));
    }
    rc = cupertino_refresh_destroy(ref);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    active_spoke = (active_spoke + f) % 8;
    for (k = 0; k < 8; ++k) {
      float ang = (float)k * 0.78539816f;
      int dist = (active_spoke - k + 8) % 8;
      int alpha = 255 - dist * 26;
      ui_color_t sc =
          UI_COLOR_ARGB(alpha, UI_COLOR_RED(p->text), UI_COLOR_GREEN(p->text),
                        UI_COLOR_BLUE(p->text));
      rc = draw_line(c, 84.0f + (float)cos((double)ang) * 9.0f,
                     58.0f + (float)sin((double)ang) * 9.0f,
                     84.0f + (float)cos((double)ang) * 19.0f,
                     58.0f + (float)sin((double)ang) * 19.0f, 3.0f, sc);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    rc = draw_rounded_rect(c, 130.0f, 55.0f, 120.0f, 6.0f, 3.0f, p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_rounded_rect(c, 130.0f, 55.0f, 120.0f * calc_pingpong(f, n),
                             6.0f, 3.0f, p->primary);
  } else {
    /* M3 orbital / Fluent 2 ProgressRing arc + indeterminate bar */
    struct ui_engine *eng = (struct ui_engine *)0x1000;
    struct fluent2_progress_ring *ring = NULL;
    int ind = 0;
    float norm = 0.0f;
    float base_ang = u * 6.2831853f;

    rc = fluent2_progress_ring_create(eng, &ring);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = fluent2_progress_ring_set_state(ring, 0, calc_pingpong(f, n) * 100.0f);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, fluent2_progress_ring_destroy(ring));
    }
    rc = fluent2_progress_ring_get_state(ring, &ind, &norm);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, fluent2_progress_ring_destroy(ring));
    }
    rc = fluent2_progress_ring_destroy(ring);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    rc = draw_circle_stroke(c, 74.0f, 58.0f, 18.0f, 3.5f, p->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    for (k = 0; k < 12; ++k) {
      float a0 = base_ang + (float)k * 0.16f;
      float a1 = a0 + 0.18f;
      rc = draw_line(c, 74.0f + (float)cos((double)a0) * 18.0f,
                     58.0f + (float)sin((double)a0) * 18.0f,
                     74.0f + (float)cos((double)a1) * 18.0f,
                     58.0f + (float)sin((double)a1) * 18.0f, 3.8f, p->primary);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }

    rc = draw_rounded_rect(c, 118.0f, 54.0f, 134.0f, 8.0f, 4.0f, p->tonal);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_rounded_rect(c, 118.0f, 54.0f, 24.0f + norm * 110.0f, 8.0f,
                             4.0f, p->primary);
  }
}

ui_error_t scenes_render_widget_animations(struct native_capture_session *sess,
                                           enum widget_ds_kind ds, int is_dark,
                                           const char *theme_dir) {
  struct widget_matrix_palette pal;
  struct {
    const char *file;
    int w;
    int h;
    int frames;
    native_capture_frame_fn fn;
  } specs[8];
  size_t i;
  ui_error_t rc;

  if (!sess || !theme_dir || strlen(theme_dir) > 450) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = widget_matrix_init_palette(ds, is_dark, &pal);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  specs[0].file = "button_interaction.gif";
  specs[0].w = 280;
  specs[0].h = 116;
  specs[0].frames = 28;
  specs[0].fn = anim_button_cb;

  specs[1].file = "switch_interaction.gif";
  specs[1].w = 280;
  specs[1].h = 116;
  specs[1].frames = 28;
  specs[1].fn = anim_switch_cb;

  specs[2].file = "segmented_interaction.gif";
  specs[2].w = 280;
  specs[2].h = 116;
  specs[2].frames = 30;
  specs[2].fn = anim_segmented_cb;

  specs[3].file = "slider_interaction.gif";
  specs[3].w = 280;
  specs[3].h = 116;
  specs[3].frames = 28;
  specs[3].fn = anim_slider_cb;

  specs[4].file = "signature_morph.gif";
  specs[4].w = 280;
  specs[4].h = 176;
  specs[4].frames = 32;
  specs[4].fn = anim_signature_cb;

  specs[5].file = "sheet_detent.gif";
  specs[5].w = 280;
  specs[5].h = 176;
  specs[5].frames = 28;
  specs[5].fn = anim_sheet_cb;

  specs[6].file = "picker_interaction.gif";
  specs[6].w = 280;
  specs[6].h = 176;
  specs[6].frames = 30;
  specs[6].fn = anim_picker_cb;

  specs[7].file = "progress_interaction.gif";
  specs[7].w = 280;
  specs[7].h = 116;
  specs[7].frames = 24;
  specs[7].fn = anim_progress_cb;

  for (i = 0; i < 8; ++i) {
    char path[512];
#if defined(_MSC_VER)
    sprintf_s(path, sizeof(path), "%s/%s", theme_dir, specs[i].file);
#else
    sprintf(path, "%s/%s", theme_dir, specs[i].file);
#endif
    rc = native_capture_record_animation(sess, specs[i].w, specs[i].h,
                                         specs[i].frames, 4, specs[i].fn, &pal,
                                         path);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_ERROR_NONE;
}
