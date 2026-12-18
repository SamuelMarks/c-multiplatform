/**
 * @file ds_cupertino_controls.c
 * @brief Cupertino (Apple iOS / macOS HIG) control and picker screenshot
 * renderers.
 */

/* clang-format off */
#include "ds_cupertino_internal.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

ui_error_t ds_cupertino_make_path(char *dest, size_t dest_sz, const char *dir,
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

ui_error_t ds_cupertino_init_palette(int is_dark, struct cupertino_palette *p) {
  if (!p) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (is_dark) {
    p->system_blue = UI_COLOR_ARGB(255, 10, 132, 255);
    p->system_green = UI_COLOR_ARGB(255, 48, 209, 88);
    p->system_red = UI_COLOR_ARGB(255, 255, 69, 58);
    p->system_orange = UI_COLOR_ARGB(255, 255, 159, 10);
    p->background = UI_COLOR_ARGB(255, 0, 0, 0);
    p->surface = UI_COLOR_ARGB(255, 28, 28, 30);
    p->text_primary = UI_COLOR_ARGB(255, 255, 255, 255);
    p->text_secondary = UI_COLOR_ARGB(255, 142, 142, 147);
    p->separator = UI_COLOR_ARGB(255, 56, 56, 58);
    p->fill_tertiary = UI_COLOR_ARGB(255, 44, 44, 46);
  } else {
    p->system_blue = UI_COLOR_ARGB(255, 0, 122, 255);
    p->system_green = UI_COLOR_ARGB(255, 52, 199, 89);
    p->system_red = UI_COLOR_ARGB(255, 255, 59, 48);
    p->system_orange = UI_COLOR_ARGB(255, 255, 149, 0);
    p->background = UI_COLOR_ARGB(255, 242, 242, 247);
    p->surface = UI_COLOR_ARGB(255, 255, 255, 255);
    p->text_primary = UI_COLOR_ARGB(255, 0, 0, 0);
    p->text_secondary = UI_COLOR_ARGB(255, 142, 142, 147);
    p->separator = UI_COLOR_ARGB(255, 218, 218, 222);
    p->fill_tertiary = UI_COLOR_ARGB(255, 230, 230, 235);
  }
  return UI_ERROR_NONE;
}

ui_error_t
ds_cupertino_render_controls(const struct design_system_options *opts,
                             const struct cupertino_palette *p) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int col, row, day;
  const char *wks[7];

  if (!opts || !opts->output_dir || !p) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  wks[0] = "SUN";
  wks[1] = "MON";
  wks[2] = "TUE";
  wks[3] = "WED";
  wks[4] = "THU";
  wks[5] = "FRI";
  wks[6] = "SAT";

  /* 1. button_filled.png */
  rc = canvas_create(220, 90, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 25.0f, 25.0f, 170.0f, 44.0f, 12.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 110.0f, 38.0f, "Continue", 1.05f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "button_filled.png");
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

  /* 2. button_tinted.png */
  rc = canvas_create(220, 90, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 25.0f, 25.0f, 170.0f, 44.0f, 12.0f,
                         UI_COLOR_ARGB(40, 0, 122, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 110.0f, 38.0f, "Details", 1.05f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "button_tinted.png");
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

  /* 3. button_plain.png */
  rc = canvas_create(200, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 100.0f, 32.0f, "Action Link", 1.05f,
                          p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "button_plain.png");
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

  /* 4. button_bordered.png */
  rc = canvas_create(220, 90, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 25.0f, 25.0f, 170.0f, 44.0f, 12.0f, 1.5f,
                                p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 110.0f, 38.0f, "Bordered", 1.05f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "button_bordered.png");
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

  /* 5. button_segmented.png */
  rc = canvas_create(320, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_rounded_rect(c, 20.0f, 20.0f, 280.0f, 36.0f, 9.0f, p->fill_tertiary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 22.0f, 22.0f, 90.0f, 32.0f, 7.0f, 1);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 22.0f, 22.0f, 90.0f, 32.0f, 7.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 67.0f, 30.0f, "Daily", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 160.0f, 30.0f, "Weekly", 0.95f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_text_centered(c, 253.0f, 30.0f, "Monthly", 0.95f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "button_segmented.png");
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

  /* 6. switch.png */
  rc = canvas_create(280, 110, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 20.0f, 51.0f, 31.0f, 15.5f, p->system_green);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 52.0f, 22.0f, 27.0f, 27.0f, 13.5f, 1);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 65.5f, 35.5f, 13.5f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 95.0f, 27.0f, "Airplane Mode", 1.0f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_rounded_rect(c, 30.0f, 60.0f, 51.0f, 31.0f, 15.5f, p->fill_tertiary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 32.0f, 62.0f, 27.0f, 27.0f, 13.5f, 1);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 45.5f, 75.5f, 13.5f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 95.0f, 67.0f, "Bluetooth", 1.0f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "switch.png");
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

  /* 7. slider.png */
  rc = canvas_create(320, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 38.0f, 260.0f, 4.0f, 2.0f, p->fill_tertiary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 38.0f, 160.0f, 4.0f, 2.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 176.0f, 26.0f, 28.0f, 28.0f, 14.0f, 2);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 190.0f, 40.0f, 14.0f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "slider.png");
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

  /* 8. stepper.png */
  rc = canvas_create(220, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 30.0f, 22.0f, 94.0f, 32.0f, 8.0f, p->fill_tertiary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 53.0f, 28.0f, "-", 1.3f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 77.0f, 26.0f, 77.0f, 50.0f, 1.0f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 101.0f, 28.0f, "+", 1.3f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 135.0f, 30.0f, "Qty: 3", 1.0f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "stepper.png");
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

  /* 9. datepicker.png */
  rc = canvas_create(340, 360, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 15.0f, 15.0f, 310.0f, 330.0f, 14.0f, 2);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 15.0f, 15.0f, 310.0f, 330.0f, 14.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 30.0f, 35.0f, "September 2026", 1.2f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 260.0f, 42.0f, ICON_ARROW_LEFT, 16.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 295.0f, 42.0f, ICON_ARROW_RIGHT, 16.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  for (col = 0; col < 7; ++col) {
    rc = draw_text_centered(c, 40.0f + (float)col * 38.0f, 72.0f, wks[col],
                            0.65f, p->text_secondary);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }
  day = 1;
  for (row = 0; row < 5; ++row) {
    for (col = 0; col < 7; ++col) {
      char num[16];
      float cx = 40.0f + (float)col * 38.0f;
      float cy = 115.0f + (float)row * 40.0f;
      if (row == 0 && col < 2)
        continue;
      if (day > 30)
        break;
#if defined(_MSC_VER)
      sprintf_s(num, sizeof(num), "%d", day);
#else
      sprintf(num, "%d", day);
#endif
      if (day == 30) {
        rc = draw_circle(c, cx, cy, 16.0f, p->system_blue);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        rc = draw_text_centered(c, cx, cy - 8.0f, num, 0.95f,
                                UI_COLOR_ARGB(255, 255, 255, 255));
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
      } else {
        rc = draw_text_centered(c, cx, cy - 8.0f, num, 0.95f, p->text_primary);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
      }
      day++;
    }
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "datepicker.png");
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
