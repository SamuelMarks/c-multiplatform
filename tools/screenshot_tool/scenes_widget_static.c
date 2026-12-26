/**
 * @file scenes_widget_static.c
 * @brief Crisp structural widget `.png` scenes (10 widget families x 3 design
 * systems x Light/Dark = 60 PNGs) captured via real native OS window
 * `glReadPixels` with assertive `ui_error_t` percolation.
 */

/* clang-format off */
#include "scenes_widget_matrix.h"
#include "fluent2/fluent2_controls.h"
#include "fluent2/fluent2_surfaces.h"
#include "material3/md3_shape_morph.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/** @brief Assertive `ui_error_t` percolation macro branching to `cleanup`. */
#define UI_TRY(expr)                                                           \
  do {                                                                         \
    rc = (expr);                                                               \
    if (rc != UI_ERROR_NONE) {                                                 \
      goto cleanup;                                                            \
    }                                                                          \
  } while (0)

/** @brief Resolves design-system control corner radius. */
static float calc_ctrl_rad(enum widget_ds_kind ds, float h) {
  if (ds == WIDGET_DS_MATERIAL3) {
    return h * 0.5f;
  }
  if (ds == WIDGET_DS_CUPERTINO) {
    return 10.0f;
  }
  return 4.0f;
}

/** @brief Resolves design-system card/dialog corner radius. */
static float calc_card_rad(enum widget_ds_kind ds) {
  if (ds == WIDGET_DS_MATERIAL3) {
    return 18.0f;
  }
  if (ds == WIDGET_DS_CUPERTINO) {
    return 13.0f;
  }
  return 7.0f;
}

/** @brief Saves `c` through real OS window `glReadPixels` and destroys `c`. */
static ui_error_t save_and_destroy_canvas(struct native_capture_session *sess,
                                          struct canvas *c, const char *dir,
                                          const char *name) {
  char path[512];
  ui_error_t rc;
#if defined(_MSC_VER)
  sprintf_s(path, sizeof(path), "%s/%s", dir, name);
#else
  sprintf(path, "%s/%s", dir, name);
#endif
  rc = native_capture_save_png(sess, c, path);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return canvas_destroy(c);
}

/* 1. buttons_hierarchy.png (280 x 148) */
static ui_error_t
render_buttons_hierarchy(struct native_capture_session *sess,
                         const struct widget_matrix_palette *p,
                         const char *dir) {
  struct canvas *c = NULL;
  float r = calc_ctrl_rad(p->ds, 36.0f);
  ui_error_t rc = canvas_create(280, 148, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 18.0f, 22.0f, 116.0f, 36.0f, r, p->primary));
  UI_TRY(draw_text_centered(c, 76.0f, 32.0f, "Primary", 0.84f, p->on_primary));
  UI_TRY(draw_rounded_rect(c, 146.0f, 22.0f, 116.0f, 36.0f, r, p->tonal));
  UI_TRY(draw_text_centered(c, 204.0f, 32.0f, "Tonal", 0.84f, p->on_tonal));
  UI_TRY(draw_rounded_rect(c, 18.0f, 82.0f, 116.0f, 36.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 18.0f, 82.0f, 116.0f, 36.0f, r, 1.2f,
                                  p->border));
  UI_TRY(draw_text_centered(c, 76.0f, 92.0f, "Outlined", 0.84f, p->text));
  UI_TRY(
      draw_text_centered(c, 204.0f, 92.0f, "Subtle / Link", 0.84f, p->primary));
  return save_and_destroy_canvas(sess, c, dir, "buttons_hierarchy.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 2. checkbox_radio.png (280 x 148) */
static ui_error_t render_checkbox_radio(struct native_capture_session *sess,
                                        const struct widget_matrix_palette *p,
                                        const char *dir) {
  struct canvas *c = NULL;
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct fluent2_checkbox *fcb = NULL;
  enum ui_checkbox_state st = UI_CHECKBOX_STATE_UNCHECKED;
  float cbrad = (p->ds == WIDGET_DS_CUPERTINO) ? 10.0f : 4.0f;
  ui_error_t rc;

  rc = fluent2_checkbox_create(eng, &fcb, NULL);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = fluent2_checkbox_set_state(fcb, UI_CHECKBOX_STATE_INDETERMINATE);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, fluent2_checkbox_destroy(fcb));
  }
  rc = fluent2_checkbox_get_state(fcb, &st);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, fluent2_checkbox_destroy(fcb));
  }
  rc = fluent2_checkbox_destroy(fcb);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = canvas_create(280, 148, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 22.0f, 24.0f, 20.0f, 20.0f, cbrad, p->primary));
  UI_TRY(draw_icon(c, 32.0f, 34.0f, ICON_CHECK, 13.0f, p->on_primary));
  UI_TRY(draw_text(c, 50.0f, 26.0f, "Checked", 0.80f, p->text));
  if (st == UI_CHECKBOX_STATE_INDETERMINATE) {
    UI_TRY(draw_rounded_rect(c, 22.0f, 64.0f, 20.0f, 20.0f, cbrad, p->primary));
  }
  UI_TRY(draw_line(c, 27.0f, 74.0f, 37.0f, 74.0f, 2.2f, p->on_primary));
  UI_TRY(draw_text(c, 50.0f, 66.0f, "Tri-State", 0.80f, p->text));
  UI_TRY(draw_rounded_rect_stroke(c, 22.0f, 104.0f, 20.0f, 20.0f, cbrad, 1.5f,
                                  p->subtext));
  UI_TRY(draw_text(c, 50.0f, 106.0f, "Unchecked", 0.80f, p->subtext));
  UI_TRY(draw_circle_stroke(c, 166.0f, 44.0f, 10.0f, 2.0f, p->primary));
  UI_TRY(draw_circle(c, 166.0f, 44.0f, 5.0f, p->primary));
  UI_TRY(draw_text(c, 184.0f, 36.0f, "Option A", 0.80f, p->text));
  UI_TRY(draw_circle_stroke(c, 166.0f, 94.0f, 10.0f, 1.6f, p->subtext));
  UI_TRY(draw_text(c, 184.0f, 86.0f, "Option B", 0.80f, p->subtext));
  return save_and_destroy_canvas(sess, c, dir, "checkbox_radio.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 3. textfield_search.png (280 x 148) */
static ui_error_t render_textfield_search(struct native_capture_session *sess,
                                          const struct widget_matrix_palette *p,
                                          const char *dir) {
  struct canvas *c = NULL;
  float srad = (p->ds == WIDGET_DS_MATERIAL3)
                   ? 19.0f
                   : ((p->ds == WIDGET_DS_CUPERTINO) ? 10.0f : 4.0f);
  ui_error_t rc = canvas_create(280, 148, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 18.0f, 18.0f, 244.0f, 42.0f, 6.0f, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 18.0f, 18.0f, 244.0f, 42.0f, 6.0f, 1.6f,
                                  p->primary));
  UI_TRY(draw_text(c, 30.0f, 31.0f, "samuel@offscale.io", 0.82f, p->text));
  UI_TRY(draw_text(c, 22.0f, 65.0f, "Verified CVA email validator", 0.68f,
                   p->success));
  UI_TRY(
      draw_rounded_rect(c, 18.0f, 92.0f, 244.0f, 38.0f, srad, p->surface_high));
  UI_TRY(draw_rounded_rect_stroke(c, 18.0f, 92.0f, 244.0f, 38.0f, srad, 1.0f,
                                  p->border));
  UI_TRY(draw_icon(c, 36.0f, 111.0f, ICON_SEARCH, 15.0f, p->subtext));
  UI_TRY(
      draw_text(c, 52.0f, 103.0f, "Search components...", 0.80f, p->subtext));
  return save_and_destroy_canvas(sess, c, dir, "textfield_search.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 4. card_surface.png (280 x 176) */
static ui_error_t render_card_surface(struct native_capture_session *sess,
                                      const struct widget_matrix_palette *p,
                                      const char *dir) {
  struct canvas *c = NULL;
  float r = calc_card_rad(p->ds);
  ui_error_t rc = canvas_create(280, 176, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_shadow(c, 18.0f, 18.0f, 244.0f, 140.0f, r, 2));
  if (p->ds == WIDGET_DS_CUPERTINO) {
    UI_TRY(native_capture_draw_squircle(c, 18.0f, 18.0f, 244.0f, 140.0f, r,
                                        p->surface, 1.0f, p->border));
  } else {
    UI_TRY(draw_rounded_rect(c, 18.0f, 18.0f, 244.0f, 140.0f, r, p->surface));
    UI_TRY(draw_rounded_rect_stroke(c, 18.0f, 18.0f, 244.0f, 140.0f, r, 1.0f,
                                    p->border));
  }
  UI_TRY(draw_circle(c, 44.0f, 46.0f, 14.0f, p->tonal));
  UI_TRY(draw_icon(c, 44.0f, 46.0f, ICON_STAR, 14.0f, p->primary));
  UI_TRY(draw_text(c, 68.0f, 32.0f, "Hardware Surface", 0.90f, p->text));
  UI_TRY(draw_text(c, 68.0f, 51.0f, "Tonal / Squircle / Acrylic", 0.74f,
                   p->subtext));
  UI_TRY(draw_line(c, 32.0f, 76.0f, 248.0f, 76.0f, 1.0f, p->border));
  UI_TRY(
      draw_text(c, 32.0f, 90.0f, "Zero-GC C89 layout & SDF", 0.78f, p->text));
  UI_TRY(draw_rounded_rect(c, 166.0f, 118.0f, 80.0f, 28.0f,
                           calc_ctrl_rad(p->ds, 28.0f), p->primary));
  UI_TRY(
      draw_text_centered(c, 206.0f, 125.0f, "Inspect", 0.76f, p->on_primary));
  return save_and_destroy_canvas(sess, c, dir, "card_surface.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 5. top_navigation.png (280 x 116) */
static ui_error_t render_top_navigation(struct native_capture_session *sess,
                                        const struct widget_matrix_palette *p,
                                        const char *dir) {
  struct canvas *c = NULL;
  ui_error_t rc = canvas_create(280, 116, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 12.0f, 14.0f, 256.0f, 88.0f, 10.0f, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 12.0f, 14.0f, 256.0f, 88.0f, 10.0f, 1.0f,
                                  p->border));
  UI_TRY(draw_icon(c, 32.0f, 38.0f, ICON_ARROW_LEFT, 15.0f, p->primary));
  UI_TRY(draw_icon(c, 244.0f, 38.0f, ICON_MORE_VERT, 15.0f, p->text));
  if (p->ds == WIDGET_DS_CUPERTINO) {
    UI_TRY(draw_text(c, 44.0f, 30.0f, "Library", 0.78f, p->primary));
    UI_TRY(draw_text(c, 24.0f, 62.0f, "Components", 1.18f, p->text));
  } else if (p->ds == WIDGET_DS_FLUENT2) {
    UI_TRY(
        draw_text(c, 50.0f, 30.0f, "Studio  >  Fluent 2", 0.80f, p->subtext));
    UI_TRY(draw_text(c, 24.0f, 64.0f, "Navigation Header", 1.02f, p->text));
  } else {
    UI_TRY(draw_text(c, 52.0f, 30.0f, "Material 3 Expressive", 0.86f, p->text));
    UI_TRY(draw_text(c, 24.0f, 64.0f, "Medium Top App Bar", 1.04f, p->text));
  }
  return save_and_destroy_canvas(sess, c, dir, "top_navigation.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 6. tabs_bottom_nav.png (280 x 116) */
static ui_error_t render_tabs_bottom_nav(struct native_capture_session *sess,
                                         const struct widget_matrix_palette *p,
                                         const char *dir) {
  struct canvas *c = NULL;
  static const enum icon_type ic[3] = {ICON_HOME, ICON_STAR, ICON_SETTINGS};
  static const char *const lb[3] = {"Home", "Tokens", "Settings"};
  int i;
  ui_error_t rc = canvas_create(280, 116, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 12.0f, 22.0f, 256.0f, 72.0f, 12.0f, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 12.0f, 22.0f, 256.0f, 72.0f, 12.0f, 1.0f,
                                  p->border));
  for (i = 0; i < 3; ++i) {
    float cx = 56.0f + (float)i * 84.0f;
    if (i == 0 && p->ds == WIDGET_DS_MATERIAL3) {
      UI_TRY(draw_rounded_rect(c, cx - 26.0f, 30.0f, 52.0f, 26.0f, 13.0f,
                               p->tonal));
    } else if (i == 0 && p->ds == WIDGET_DS_FLUENT2) {
      UI_TRY(draw_rounded_rect(c, cx - 16.0f, 88.0f, 32.0f, 3.0f, 1.5f,
                               p->primary));
    }
    UI_TRY(draw_icon(c, cx, 43.0f, ic[i], 16.0f,
                     i == 0 ? p->primary : p->subtext));
    UI_TRY(draw_text_centered(c, cx, 66.0f, lb[i], 0.74f,
                              i == 0 ? p->primary : p->subtext));
  }
  return save_and_destroy_canvas(sess, c, dir, "tabs_bottom_nav.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 7. alert_dialog.png (280 x 176) */
static ui_error_t render_alert_dialog(struct native_capture_session *sess,
                                      const struct widget_matrix_palette *p,
                                      const char *dir) {
  struct canvas *c = NULL;
  float r = calc_card_rad(p->ds);
  ui_error_t rc = canvas_create(280, 176, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_shadow(c, 22.0f, 16.0f, 236.0f, 144.0f, r, 4));
  UI_TRY(
      draw_rounded_rect(c, 22.0f, 16.0f, 236.0f, 144.0f, r, p->surface_high));
  UI_TRY(draw_rounded_rect_stroke(c, 22.0f, 16.0f, 236.0f, 144.0f, r, 1.0f,
                                  p->border));
  UI_TRY(
      draw_text_centered(c, 140.0f, 32.0f, "Publish Release?", 0.92f, p->text));
  UI_TRY(draw_text_centered(c, 140.0f, 58.0f, "All 440 CTest suites passed",
                            0.74f, p->subtext));
  UI_TRY(draw_text_centered(c, 140.0f, 76.0f, "with 100.0% branch coverage.",
                            0.74f, p->subtext));
  if (p->ds == WIDGET_DS_CUPERTINO) {
    UI_TRY(draw_line(c, 22.0f, 114.0f, 258.0f, 114.0f, 1.0f, p->border));
    UI_TRY(draw_line(c, 140.0f, 114.0f, 140.0f, 160.0f, 1.0f, p->border));
    UI_TRY(draw_text_centered(c, 81.0f, 129.0f, "Cancel", 0.84f, p->subtext));
    UI_TRY(draw_text_centered(c, 199.0f, 129.0f, "Publish", 0.84f, p->primary));
  } else {
    float br = calc_ctrl_rad(p->ds, 30.0f);
    UI_TRY(draw_rounded_rect(c, 74.0f, 114.0f, 80.0f, 30.0f, br, p->surface));
    UI_TRY(draw_text_centered(c, 114.0f, 121.0f, "Cancel", 0.78f, p->text));
    UI_TRY(draw_rounded_rect(c, 164.0f, 114.0f, 80.0f, 30.0f, br, p->primary));
    UI_TRY(
        draw_text_centered(c, 204.0f, 121.0f, "Publish", 0.78f, p->on_primary));
  }
  return save_and_destroy_canvas(sess, c, dir, "alert_dialog.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 8. alert_banner_badge.png (280 x 148) */
static ui_error_t
render_alert_banner_badge(struct native_capture_session *sess,
                          const struct widget_matrix_palette *p,
                          const char *dir) {
  struct canvas *c = NULL;
  float r = (p->ds == WIDGET_DS_FLUENT2) ? 4.0f : 10.0f;
  ui_error_t rc = canvas_create(280, 148, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 14.0f, 18.0f, 252.0f, 48.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 14.0f, 18.0f, 252.0f, 48.0f, r, 1.0f,
                                  p->success));
  UI_TRY(draw_circle(c, 34.0f, 42.0f, 9.0f, p->success));
  UI_TRY(draw_icon(c, 34.0f, 42.0f, ICON_CHECK, 11.0f,
                   UI_COLOR_ARGB(255, 255, 255, 255)));
  UI_TRY(draw_text(c, 52.0f, 34.0f, "Build succeeded (0 warnings)", 0.76f,
                   p->text));
  UI_TRY(draw_rounded_rect(c, 18.0f, 92.0f, 68.0f, 26.0f, 13.0f, p->primary));
  UI_TRY(draw_text_centered(c, 52.0f, 97.0f, "99+ New", 0.74f, p->on_primary));
  UI_TRY(draw_rounded_rect(c, 98.0f, 92.0f, 76.0f, 26.0f, 13.0f, p->success));
  UI_TRY(draw_text_centered(c, 136.0f, 97.0f, "100% Cov", 0.74f,
                            UI_COLOR_ARGB(255, 255, 255, 255)));
  UI_TRY(draw_rounded_rect(c, 186.0f, 92.0f, 76.0f, 26.0f, 13.0f, p->danger));
  UI_TRY(draw_text_centered(c, 224.0f, 97.0f, "2 Alerts", 0.74f,
                            UI_COLOR_ARGB(255, 255, 255, 255)));
  return save_and_destroy_canvas(sess, c, dir, "alert_banner_badge.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 9. data_table.png (280 x 176) */
static ui_error_t render_data_table(struct native_capture_session *sess,
                                    const struct widget_matrix_palette *p,
                                    const char *dir) {
  struct canvas *c = NULL;
  static const char *const r_mod[3] = {"ui_spring", "ui_layout", "ui_cssom"};
  static const char *const r_lat[3] = {"0.02 ms", "0.18 ms", "0.09 ms"};
  int row;
  float r = calc_card_rad(p->ds);
  ui_error_t rc = canvas_create(280, 176, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));
  UI_TRY(draw_rounded_rect(c, 12.0f, 14.0f, 256.0f, 148.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 12.0f, 14.0f, 256.0f, 148.0f, r, 1.0f,
                                  p->border));
  UI_TRY(draw_text(c, 26.0f, 25.0f, "MODULE", 0.68f, p->subtext));
  UI_TRY(draw_text(c, 134.0f, 25.0f, "TIME", 0.68f, p->subtext));
  UI_TRY(draw_text(c, 206.0f, 25.0f, "STATUS", 0.68f, p->subtext));
  for (row = 0; row < 3; ++row) {
    float ry = 48.0f + (float)row * 36.0f;
    UI_TRY(draw_line(c, 12.0f, ry, 268.0f, ry, 1.0f, p->border));
    if (row == 0) {
      UI_TRY(draw_rounded_rect(c, 16.0f, ry + 3.0f, 248.0f, 30.0f, 6.0f,
                               p->tonal));
    }
    UI_TRY(draw_text(c, 26.0f, ry + 10.0f, r_mod[row], 0.78f, p->text));
    UI_TRY(draw_text(c, 134.0f, ry + 10.0f, r_lat[row], 0.78f, p->subtext));
    UI_TRY(draw_text(c, 206.0f, ry + 10.0f, "100%", 0.78f, p->success));
  }
  return save_and_destroy_canvas(sess, c, dir, "data_table.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

/* 10. catalog_overview.png (920 x 500 Hero Overview Board) */
static ui_error_t render_catalog_hero(struct native_capture_session *sess,
                                      const struct widget_matrix_palette *p,
                                      const char *dir) {
  struct canvas *c = NULL;
  const char *title =
      (p->ds == WIDGET_DS_MATERIAL3)
          ? "Material 3 & Material 3 Expressive  |  C89 Component Catalog"
          : ((p->ds == WIDGET_DS_CUPERTINO)
                 ? "Cupertino (Apple iOS / macOS HIG)  |  C89 Component Catalog"
                 : "Microsoft Fluent 2  |  C89 Component Catalog");
  float r = calc_card_rad(p->ds);
  float br = calc_ctrl_rad(p->ds, 38.0f);
  struct md3_shape sh;
  float pts[64 * 2];
  size_t i;
  int k;
  ui_error_t rc = canvas_create(920, 500, &c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  UI_TRY(canvas_clear(c, p->bg));

  /* Header Bar */
  UI_TRY(draw_rounded_rect(c, 20.0f, 18.0f, 880.0f, 64.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 20.0f, 18.0f, 880.0f, 64.0f, r, 1.0f,
                                  p->border));
  UI_TRY(draw_text(c, 42.0f, 32.0f, title, 1.08f, p->text));
  UI_TRY(draw_text(
      c, 42.0f, 56.0f,
      "Captured from Native OS Window Framebuffer (glReadPixels) | 100% ISO "
      "C89 | Headless CDK + CVA",
      0.78f, p->subtext));
  UI_TRY(draw_rounded_rect(c, 770.0f, 34.0f, 110.0f, 32.0f, br, p->primary));
  UI_TRY(draw_text_centered(c, 825.0f, 42.0f,
                            p->is_dark ? "Dark Theme" : "Light Theme", 0.80f,
                            p->on_primary));

  /* Card 1: Actions & Selection Controls */
  UI_TRY(draw_shadow(c, 20.0f, 100.0f, 280.0f, 186.0f, r, 2));
  UI_TRY(draw_rounded_rect(c, 20.0f, 100.0f, 280.0f, 186.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 20.0f, 100.0f, 280.0f, 186.0f, r, 1.0f,
                                  p->border));
  UI_TRY(draw_text(c, 38.0f, 116.0f, "Actions & Selection", 0.88f, p->text));
  UI_TRY(draw_rounded_rect(c, 38.0f, 148.0f, 114.0f, 36.0f, br, p->primary));
  UI_TRY(draw_text_centered(c, 95.0f, 158.0f, "Confirm", 0.82f, p->on_primary));
  UI_TRY(draw_rounded_rect(c, 164.0f, 148.0f, 114.0f, 36.0f, br, p->tonal));
  UI_TRY(
      draw_text_centered(c, 221.0f, 158.0f, "Secondary", 0.82f, p->on_tonal));
  UI_TRY(draw_rounded_rect(c, 38.0f, 204.0f, 52.0f, 28.0f, 14.0f,
                           p->ds == WIDGET_DS_CUPERTINO ? p->success
                                                        : p->primary));
  UI_TRY(
      draw_circle(c, 76.0f, 218.0f, 11.0f, UI_COLOR_ARGB(255, 255, 255, 255)));
  UI_TRY(draw_rounded_rect(c, 114.0f, 215.0f, 160.0f, 6.0f, 3.0f, p->border));
  UI_TRY(draw_rounded_rect(c, 114.0f, 215.0f, 108.0f, 6.0f, 3.0f, p->primary));
  UI_TRY(draw_circle(c, 222.0f, 218.0f, 9.0f, p->primary));
  UI_TRY(draw_rounded_rect(c, 38.0f, 248.0f, 20.0f, 20.0f, 5.0f, p->primary));
  UI_TRY(draw_icon(c, 48.0f, 258.0f, ICON_CHECK, 12.0f, p->on_primary));
  UI_TRY(draw_text(c, 68.0f, 250.0f, "CVA Reactive Binding", 0.78f, p->text));

  /* Card 2: Expressive Geometry & Motion */
  UI_TRY(draw_shadow(c, 320.0f, 100.0f, 280.0f, 186.0f, r, 2));
  UI_TRY(draw_rounded_rect(c, 320.0f, 100.0f, 280.0f, 186.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 320.0f, 100.0f, 280.0f, 186.0f, r, 1.0f,
                                  p->border));
  UI_TRY(draw_text(c, 338.0f, 116.0f, "Expressive Geometry & Motion", 0.88f,
                   p->text));
  UI_TRY(md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CLOVER_4, 64, &sh));
  for (i = 0; i < sh.vertex_count; ++i) {
    pts[i * 2 + 0] = 390.0f + sh.vertices[i].x * 38.0f;
    pts[i * 2 + 1] = 204.0f + sh.vertices[i].y * 38.0f;
  }
  UI_TRY(native_capture_draw_polygon_aa(c, pts, sh.vertex_count, p->primary,
                                        0.0f, 0));
  UI_TRY(draw_icon(c, 390.0f, 204.0f, ICON_STAR, 18.0f, p->on_primary));
  UI_TRY(native_capture_draw_squircle(c, 452.0f, 162.0f, 128.0f, 84.0f, 16.0f,
                                      p->tonal, 1.2f, p->primary));
  UI_TRY(
      draw_text_centered(c, 516.0f, 188.0f, "Lame Squircle", 0.80f, p->text));
  UI_TRY(draw_text_centered(c, 516.0f, 210.0f, "& 64-pt Morph", 0.76f,
                            p->subtext));

  /* Card 3: Forms, Search & Alerts */
  UI_TRY(draw_shadow(c, 620.0f, 100.0f, 280.0f, 186.0f, r, 2));
  UI_TRY(draw_rounded_rect(c, 620.0f, 100.0f, 280.0f, 186.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 620.0f, 100.0f, 280.0f, 186.0f, r, 1.0f,
                                  p->border));
  UI_TRY(
      draw_text(c, 638.0f, 116.0f, "Forms, Search & Alerts", 0.88f, p->text));
  UI_TRY(draw_rounded_rect(c, 638.0f, 148.0f, 244.0f, 38.0f, 6.0f, p->bg));
  UI_TRY(draw_rounded_rect_stroke(c, 638.0f, 148.0f, 244.0f, 38.0f, 6.0f, 1.5f,
                                  p->primary));
  UI_TRY(draw_text(c, 650.0f, 159.0f, "samuel@offscale.io", 0.80f, p->text));
  UI_TRY(draw_rounded_rect(c, 638.0f, 204.0f, 244.0f, 58.0f, 8.0f, p->bg));
  UI_TRY(draw_rounded_rect_stroke(c, 638.0f, 204.0f, 244.0f, 58.0f, 8.0f, 1.0f,
                                  p->success));
  UI_TRY(draw_text(c, 654.0f, 218.0f, "100% Doc & Test Coverage", 0.80f,
                   p->success));
  UI_TRY(draw_text(c, 654.0f, 238.0f, "Clang | GCC | MSVC Wine", 0.74f,
                   p->subtext));

  /* Bottom Row: Navigation + DataGrid */
  UI_TRY(draw_shadow(c, 20.0f, 304.0f, 880.0f, 176.0f, r, 2));
  UI_TRY(draw_rounded_rect(c, 20.0f, 304.0f, 880.0f, 176.0f, r, p->surface));
  UI_TRY(draw_rounded_rect_stroke(c, 20.0f, 304.0f, 880.0f, 176.0f, r, 1.0f,
                                  p->border));
  UI_TRY(draw_text(c, 40.0f, 322.0f,
                   "Navigation Bar, Segmented Tabs & Virtualized DataGrid",
                   0.90f, p->text));
  for (k = 0; k < 4; ++k) {
    static const char *const navs[4] = {"Overview", "Physics", "Controls",
                                        "Surfaces"};
    float nx = 40.0f + (float)k * 112.0f;
    UI_TRY(draw_rounded_rect(c, nx, 356.0f, 102.0f, 34.0f, br,
                             k == 0 ? p->primary : p->bg));
    UI_TRY(draw_text_centered(c, nx + 51.0f, 365.0f, navs[k], 0.80f,
                              k == 0 ? p->on_primary : p->text));
  }
  for (k = 0; k < 3; ++k) {
    static const char *const cols[3] = {
        "Spring ODE: m x'' + c x' + k x = 0",
        "Scroll: v(t) = v0 * 0.998^t  |  c = 0.55",
        "Predictive Back + 64-Vertex Morph"};
    float rx = 40.0f + (float)k * 284.0f;
    UI_TRY(draw_rounded_rect(c, rx, 408.0f, 272.0f, 52.0f, 8.0f, p->bg));
    UI_TRY(draw_rounded_rect_stroke(c, rx, 408.0f, 272.0f, 52.0f, 8.0f, 1.0f,
                                    p->border));
    UI_TRY(draw_text(c, rx + 14.0f, 427.0f, cols[k], 0.75f, p->text));
  }

  return save_and_destroy_canvas(sess, c, dir, "catalog_overview.png");

cleanup:
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  return rc;
}

ui_error_t scenes_render_widget_statics(struct native_capture_session *sess,
                                        enum widget_ds_kind ds, int is_dark,
                                        const char *theme_dir) {
  struct widget_matrix_palette pal;
  ui_error_t rc;

  if (!sess || !theme_dir || strlen(theme_dir) > 450) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = widget_matrix_init_palette(ds, is_dark, &pal);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = render_buttons_hierarchy(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_checkbox_radio(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_textfield_search(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_card_surface(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_top_navigation(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_tabs_bottom_nav(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_alert_dialog(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_alert_banner_badge(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = render_data_table(sess, &pal, theme_dir);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return render_catalog_hero(sess, &pal, theme_dir);
}
