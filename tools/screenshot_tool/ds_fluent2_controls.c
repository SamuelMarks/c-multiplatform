/**
 * @file ds_fluent2_controls.c
 * @brief Microsoft Fluent 2 control and input screenshot renderers.
 */

/* clang-format off */
#include "ds_fluent2_internal.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

ui_error_t ds_fluent2_make_path(char *dest, size_t dest_sz, const char *dir,
                                const char *filename) {
  int written;
  if (!dest || dest_sz == 0 || !dir || !filename) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (strlen(dir) + 1 + strlen(filename) >= dest_sz) {
    return UI_ERROR_IO_FAILED;
  }
#if defined(_MSC_VER)
  written = sprintf_s(dest, dest_sz, "%s/%s", dir, filename);
  if (written < 0) {
    return UI_ERROR_IO_FAILED;
  }
#else
  written = sprintf(dest, "%s/%s", dir, filename);
  if (written < 0) {
    return UI_ERROR_IO_FAILED;
  }
#endif
  return UI_ERROR_NONE;
}

ui_error_t ds_fluent2_init_palette(int is_dark, struct fluent2_palette *p) {
  if (!p) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (is_dark) {
    p->brand = UI_COLOR_ARGB(255, 40, 134, 222);
    p->brand_hover = UI_COLOR_ARGB(255, 62, 149, 230);
    p->background = UI_COLOR_ARGB(255, 32, 31, 30);
    p->surface = UI_COLOR_ARGB(255, 41, 40, 39);
    p->stroke = UI_COLOR_ARGB(255, 72, 70, 68);
    p->text_primary = UI_COLOR_ARGB(255, 255, 255, 255);
    p->text_secondary = UI_COLOR_ARGB(255, 210, 208, 206);
    p->neutral_subtle = UI_COLOR_ARGB(255, 49, 48, 46);
    p->status_success = UI_COLOR_ARGB(255, 84, 176, 52);
    p->status_error = UI_COLOR_ARGB(255, 232, 17, 35);
  } else {
    p->brand = UI_COLOR_ARGB(255, 15, 108, 189);
    p->brand_hover = UI_COLOR_ARGB(255, 17, 94, 163);
    p->background = UI_COLOR_ARGB(255, 250, 249, 248);
    p->surface = UI_COLOR_ARGB(255, 255, 255, 255);
    p->stroke = UI_COLOR_ARGB(255, 209, 209, 209);
    p->text_primary = UI_COLOR_ARGB(255, 36, 36, 36);
    p->text_secondary = UI_COLOR_ARGB(255, 97, 97, 97);
    p->neutral_subtle = UI_COLOR_ARGB(255, 245, 245, 245);
    p->status_success = UI_COLOR_ARGB(255, 16, 124, 65);
    p->status_error = UI_COLOR_ARGB(255, 197, 15, 31);
  }
  return UI_ERROR_NONE;
}

ui_error_t ds_fluent2_render_controls(const struct design_system_options *opts,
                                      const struct fluent2_palette *p) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!opts || !opts->output_dir || !p) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* 1. button_primary.png */
  rc = canvas_create(220, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 25.0f, 22.0f, 170.0f, 36.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 110.0f, 32.0f, "Primary", 1.0f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "button_primary.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 2. button_standard.png */
  rc = canvas_create(220, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 25.0f, 22.0f, 170.0f, 36.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 25.0f, 22.0f, 170.0f, 36.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 110.0f, 32.0f, "Standard", 1.0f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "button_standard.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 3. button_subtle.png */
  rc = canvas_create(200, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 100.0f, 32.0f, "Subtle Action", 1.0f,
                          p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "button_subtle.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 4. button_split.png */
  rc = canvas_create(240, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 25.0f, 22.0f, 190.0f, 36.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 45.0f, 32.0f, "New Item", 1.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 175.0f, 26.0f, 175.0f, 54.0f, 1.0f,
                 UI_COLOR_ARGB(120, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 193.0f, 40.0f, ICON_ARROW_DOWN, 14.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "button_split.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 5. button_toggle.png */
  rc = canvas_create(220, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 25.0f, 22.0f, 170.0f, 36.0f, 4.0f,
                         p->neutral_subtle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 25.0f, 22.0f, 170.0f, 36.0f, 4.0f, 1.0f,
                                p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 110.0f, 32.0f, "Toggle: ON", 1.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "button_toggle.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 6. checkbox.png */
  rc = canvas_create(260, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 28.0f, 20.0f, 20.0f, 3.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 40.0f, 38.0f, ICON_CHECK, 12.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 62.0f, 31.0f, "Checked box", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "checkbox.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 7. switch.png */
  rc = canvas_create(280, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 26.0f, 44.0f, 22.0f, 11.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 62.0f, 37.0f, 8.0f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 88.0f, 30.0f, "Toggle switch", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir, "switch.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 8. slider.png */
  rc = canvas_create(320, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 38.0f, 260.0f, 4.0f, 2.0f, p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 38.0f, 150.0f, 4.0f, 2.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 180.0f, 40.0f, 9.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle_stroke(c, 180.0f, 40.0f, 9.0f, 2.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir, "slider.png");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = save_canvas_png(c, path);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_destroy(c);
  c = NULL;
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}
