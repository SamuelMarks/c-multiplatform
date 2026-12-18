/**
 * @file render_actions_inputs.c
 * @brief Material 3 buttons, date/time pickers, and selection controls
 * screenshot renderers.
 */

/* clang-format off */
#include "components_render_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

ui_error_t render_all_buttons(const struct md3_color_scheme *s,
                              const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. button_elevated.png */
  CHECK_RC(canvas_create(220, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_btn_elevated(c, 30.0f, 30.0f, 160.0f, 40.0f, "Elevated", s));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "button_elevated.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. button_filled.png */
  CHECK_RC(canvas_create(220, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_btn_filled(c, 30.0f, 30.0f, 160.0f, 40.0f, "Filled", s));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "button_filled.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. button_filled_tonal.png */
  CHECK_RC(canvas_create(220, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(
      draw_btn_filled_tonal(c, 30.0f, 30.0f, 160.0f, 40.0f, "Filled Tonal", s));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir,
                     "button_filled_tonal.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. button_outlined.png */
  CHECK_RC(canvas_create(220, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_btn_outlined(c, 30.0f, 30.0f, 160.0f, 40.0f, "Outlined", s));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "button_outlined.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 5. button_text.png */
  CHECK_RC(canvas_create(220, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_btn_text(c, 30.0f, 30.0f, 160.0f, 40.0f, "Text Button", s));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "button_text.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 6. button_icon.png */
  CHECK_RC(canvas_create(320, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Standard */
  CHECK_RC(
      draw_icon(c, 50.0f, 50.0f, ICON_HEART, 24.0f, s->on_surface_variant));
  /* Filled */
  CHECK_RC(draw_circle(c, 110.0f, 50.0f, 20.0f, s->primary));
  CHECK_RC(draw_icon(c, 110.0f, 50.0f, ICON_HEART, 20.0f, s->on_primary));
  /* Filled Tonal */
  CHECK_RC(draw_circle(c, 170.0f, 50.0f, 20.0f, s->secondary_container));
  CHECK_RC(draw_icon(c, 170.0f, 50.0f, ICON_HEART, 20.0f,
                     s->on_secondary_container));
  /* Outlined */
  CHECK_RC(draw_circle_stroke(c, 230.0f, 50.0f, 20.0f, 1.0f, s->outline));
  CHECK_RC(
      draw_icon(c, 230.0f, 50.0f, ICON_HEART, 20.0f, s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "button_icon.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 7. button_split.png */
  CHECK_RC(canvas_create(260, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(
      draw_rounded_rect(c, 30.0f, 30.0f, 140.0f, 40.0f, 20.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 90.0f, 42.0f, "Publish", 1.0f, s->on_primary));
  CHECK_RC(draw_line(c, 145.0f, 34.0f, 145.0f, 66.0f, 1.0f, s->on_primary));
  CHECK_RC(draw_icon(c, 157.0f, 50.0f, ICON_ARROW_DOWN, 16.0f, s->on_primary));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "button_split.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 8. button_segmented.png */
  CHECK_RC(canvas_create(340, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 20.0f, 30.0f, 300.0f, 40.0f, 20.0f, 1.0f,
                                    s->outline));
  /* Segment 1: Selected */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 30.0f, 100.0f, 40.0f, 20.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_icon(c, 42.0f, 50.0f, ICON_CHECK, 14.0f, s->on_secondary_container));
  CHECK_RC(draw_text(c, 56.0f, 42.0f, "Day", 1.0f, s->on_secondary_container));
  /* Divider 1 */
  CHECK_RC(draw_line(c, 120.0f, 30.0f, 120.0f, 70.0f, 1.0f, s->outline));
  /* Segment 2 */
  CHECK_RC(draw_text(c, 148.0f, 42.0f, "Week", 1.0f, s->on_surface));
  /* Divider 2 */
  CHECK_RC(draw_line(c, 220.0f, 30.0f, 220.0f, 70.0f, 1.0f, s->outline));
  /* Segment 3 */
  CHECK_RC(draw_text(c, 246.0f, 42.0f, "Month", 1.0f, s->on_surface));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "button_segmented.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 9. fab.png */
  CHECK_RC(canvas_create(360, 120, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Small FAB */
  CHECK_RC(draw_shadow(c, 30.0f, 40.0f, 40.0f, 40.0f, 12.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 40.0f, 40.0f, 40.0f, 12.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 50.0f, 60.0f, ICON_ADD, 20.0f, s->on_primary_container));
  /* Regular FAB */
  CHECK_RC(draw_shadow(c, 90.0f, 32.0f, 56.0f, 56.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 90.0f, 32.0f, 56.0f, 56.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 118.0f, 60.0f, ICON_EDIT, 24.0f, s->on_primary_container));
  /* Large FAB */
  CHECK_RC(draw_shadow(c, 166.0f, 12.0f, 96.0f, 96.0f, 28.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 166.0f, 12.0f, 96.0f, 96.0f, 28.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 214.0f, 60.0f, ICON_ADD, 36.0f, s->on_primary_container));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "fab.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 10. fab_extended.png */
  CHECK_RC(canvas_create(260, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 30.0f, 22.0f, 200.0f, 56.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 22.0f, 200.0f, 56.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 58.0f, 50.0f, ICON_EDIT, 24.0f, s->on_primary_container));
  CHECK_RC(
      draw_text(c, 80.0f, 42.0f, "Compose", 1.25f, s->on_primary_container));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "fab_extended.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 11. fab_menu.png */
  CHECK_RC(canvas_create(180, 240, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Action 1 */
  CHECK_RC(draw_shadow(c, 90.0f, 30.0f, 40.0f, 40.0f, 12.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 90.0f, 30.0f, 40.0f, 40.0f, 12.0f,
                             s->secondary_container));
  CHECK_RC(draw_icon(c, 110.0f, 50.0f, ICON_SETTINGS, 20.0f,
                     s->on_secondary_container));
  /* Action 2 */
  CHECK_RC(draw_shadow(c, 90.0f, 85.0f, 40.0f, 40.0f, 12.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 90.0f, 85.0f, 40.0f, 40.0f, 12.0f,
                             s->secondary_container));
  CHECK_RC(draw_icon(c, 110.0f, 105.0f, ICON_SHARE, 20.0f,
                     s->on_secondary_container));
  /* Main FAB (Expanded with close icon) */
  CHECK_RC(draw_shadow(c, 82.0f, 145.0f, 56.0f, 56.0f, 16.0f, 4));
  CHECK_RC(draw_rounded_rect(c, 82.0f, 145.0f, 56.0f, 56.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 110.0f, 173.0f, ICON_CLOSE, 24.0f, s->on_primary_container));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "fab_menu.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 12. button_group.png */
  CHECK_RC(canvas_create(340, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_btn_filled(c, 20.0f, 30.0f, 90.0f, 40.0f, "Action 1", s));
  CHECK_RC(
      draw_btn_filled_tonal(c, 120.0f, 30.0f, 90.0f, 40.0f, "Action 2", s));
  CHECK_RC(draw_btn_outlined(c, 220.0f, 30.0f, 90.0f, 40.0f, "Action 3", s));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "button_group.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 13. buttons_all.png (Composite) */
  CHECK_RC(canvas_create(700, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_text(c, 30.0f, 25.0f, "Material 3 Button Family", 1.2f,
                     s->on_surface));
  CHECK_RC(draw_btn_elevated(c, 30.0f, 60.0f, 120.0f, 40.0f, "Elevated", s));
  CHECK_RC(draw_btn_filled(c, 160.0f, 60.0f, 120.0f, 40.0f, "Filled", s));
  CHECK_RC(draw_btn_filled_tonal(c, 290.0f, 60.0f, 120.0f, 40.0f, "Tonal", s));
  CHECK_RC(draw_btn_outlined(c, 420.0f, 60.0f, 120.0f, 40.0f, "Outlined", s));
  CHECK_RC(draw_btn_text(c, 550.0f, 60.0f, 110.0f, 40.0f, "Text", s));
  /* Row 2: FAB, Segmented, Icon */
  CHECK_RC(draw_shadow(c, 30.0f, 130.0f, 48.0f, 48.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 130.0f, 48.0f, 48.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 54.0f, 154.0f, ICON_ADD, 24.0f, s->on_primary_container));

  CHECK_RC(draw_shadow(c, 95.0f, 134.0f, 140.0f, 40.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 95.0f, 134.0f, 140.0f, 40.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 115.0f, 154.0f, ICON_EDIT, 18.0f, s->on_primary_container));
  CHECK_RC(
      draw_text(c, 135.0f, 146.0f, "Compose", 1.0f, s->on_primary_container));

  CHECK_RC(draw_rounded_rect_stroke(c, 260.0f, 134.0f, 220.0f, 40.0f, 20.0f,
                                    1.0f, s->outline));
  CHECK_RC(draw_rounded_rect(c, 260.0f, 134.0f, 75.0f, 40.0f, 20.0f,
                             s->secondary_container));
  CHECK_RC(draw_text_centered(c, 297.0f, 146.0f, "List", 1.0f,
                              s->on_secondary_container));
  CHECK_RC(draw_line(c, 335.0f, 134.0f, 335.0f, 174.0f, 1.0f, s->outline));
  CHECK_RC(draw_text_centered(c, 370.0f, 146.0f, "Grid", 1.0f, s->on_surface));
  CHECK_RC(draw_line(c, 405.0f, 134.0f, 405.0f, 174.0f, 1.0f, s->outline));
  CHECK_RC(draw_text_centered(c, 442.0f, 146.0f, "Cards", 1.0f, s->on_surface));

  CHECK_RC(draw_circle(c, 520.0f, 154.0f, 20.0f, s->primary));
  CHECK_RC(draw_icon(c, 520.0f, 154.0f, ICON_HEART, 18.0f, s->on_primary));
  CHECK_RC(draw_circle(c, 570.0f, 154.0f, 20.0f, s->secondary_container));
  CHECK_RC(draw_icon(c, 570.0f, 154.0f, ICON_STAR, 18.0f,
                     s->on_secondary_container));
  CHECK_RC(draw_circle_stroke(c, 620.0f, 154.0f, 20.0f, 1.0f, s->outline));
  CHECK_RC(draw_icon(c, 620.0f, 154.0f, ICON_SETTINGS, 18.0f,
                     s->on_surface_variant));

  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "buttons_all.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Pickers                                                                   */
/* ========================================================================= */

ui_error_t render_all_pickers(const struct md3_color_scheme *s,
                              const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int row, col;
  int day = 1;
  const char *weekdays[] = {"S", "M", "T", "W", "T", "F", "S"};

  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. datepicker.png */
  CHECK_RC(canvas_create(360, 480, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 15.0f, 15.0f, 330.0f, 450.0f, 28.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 330.0f, 450.0f, 28.0f,
                             s->surface_container_high));

  /* Header */
  CHECK_RC(
      draw_text(c, 35.0f, 35.0f, "Select date", 0.9f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 35.0f, 58.0f, "Wed, Sep 30", 1.7f, s->on_surface));
  CHECK_RC(
      draw_line(c, 15.0f, 105.0f, 345.0f, 105.0f, 1.0f, s->outline_variant));

  /* Month nav */
  CHECK_RC(draw_text(c, 35.0f, 122.0f, "September 2026", 1.0f, s->on_surface));
  CHECK_RC(draw_icon(c, 275.0f, 130.0f, ICON_ARROW_LEFT, 18.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_icon(c, 310.0f, 130.0f, ICON_ARROW_RIGHT, 18.0f,
                     s->on_surface_variant));

  /* Weekday labels */
  for (col = 0; col < 7; ++col) {
    CHECK_RC(draw_text_centered(c, 45.0f + (float)col * 40.0f, 158.0f,
                                weekdays[col], 0.9f, s->on_surface_variant));
  }

  /* Calendar days grid (Sep 2026 starts on Tuesday = col 2) */
  for (row = 0; row < 5; ++row) {
    for (col = 0; col < 7; ++col) {
      char day_str[16];
      float cx = 45.0f + (float)col * 40.0f;
      float cy = 200.0f + (float)row * 40.0f;

      if (row == 0 && col < 2)
        continue;
      if (day > 30)
        break;

#if defined(_MSC_VER)
      sprintf_s(day_str, sizeof(day_str), "%d", day);
#else
      sprintf(day_str, "%d", day);
#endif

      if (day == 30) {
        /* Selected Day */
        CHECK_RC(draw_circle(c, cx, cy, 18.0f, s->primary));
        CHECK_RC(
            draw_text_centered(c, cx, cy - 8.0f, day_str, 1.0f, s->on_primary));
      } else if (day == 29) {
        /* Today indicator */
        CHECK_RC(draw_circle_stroke(c, cx, cy, 18.0f, 1.0f, s->primary));
        CHECK_RC(
            draw_text_centered(c, cx, cy - 8.0f, day_str, 1.0f, s->primary));
      } else {
        CHECK_RC(
            draw_text_centered(c, cx, cy - 8.0f, day_str, 1.0f, s->on_surface));
      }
      day++;
    }
  }

  /* Actions */
  CHECK_RC(draw_text_centered(c, 240.0f, 425.0f, "Cancel", 1.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 305.0f, 425.0f, "OK", 1.0f, s->primary));

  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "datepicker.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. date_range_picker.png */
  CHECK_RC(canvas_create(360, 480, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 15.0f, 15.0f, 330.0f, 450.0f, 28.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 330.0f, 450.0f, 28.0f,
                             s->surface_container_high));
  CHECK_RC(
      draw_text(c, 35.0f, 35.0f, "Select range", 0.9f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 35.0f, 58.0f, "Sep 15 - Sep 22", 1.5f, s->on_surface));
  CHECK_RC(
      draw_line(c, 15.0f, 105.0f, 345.0f, 105.0f, 1.0f, s->outline_variant));

  CHECK_RC(draw_text(c, 35.0f, 122.0f, "September 2026", 1.0f, s->on_surface));
  for (col = 0; col < 7; ++col) {
    CHECK_RC(draw_text_centered(c, 45.0f + (float)col * 40.0f, 158.0f,
                                weekdays[col], 0.9f, s->on_surface_variant));
  }

  /* Range span on Row 2 (Sep 15 is col 2, Sep 20 is col 0 row 3) */
  CHECK_RC(draw_rounded_rect(c, 45.0f + 2.0f * 40.0f, 262.0f, 4.0f * 40.0f,
                             36.0f, 18.0f, s->secondary_container));

  day = 1;
  for (row = 0; row < 5; ++row) {
    for (col = 0; col < 7; ++col) {
      char day_str[16];
      float cx = 45.0f + (float)col * 40.0f;
      float cy = 200.0f + (float)row * 40.0f;

      if (row == 0 && col < 2)
        continue;
      if (day > 30)
        break;

#if defined(_MSC_VER)
      sprintf_s(day_str, sizeof(day_str), "%d", day);
#else
      sprintf(day_str, "%d", day);
#endif

      if (day == 15 || day == 19) {
        CHECK_RC(draw_circle(c, cx, cy, 18.0f, s->primary));
        CHECK_RC(
            draw_text_centered(c, cx, cy - 8.0f, day_str, 1.0f, s->on_primary));
      } else if (day > 15 && day < 19) {
        CHECK_RC(draw_text_centered(c, cx, cy - 8.0f, day_str, 1.0f,
                                    s->on_secondary_container));
      } else {
        CHECK_RC(
            draw_text_centered(c, cx, cy - 8.0f, day_str, 1.0f, s->on_surface));
      }
      day++;
    }
  }

  CHECK_RC(draw_text_centered(c, 240.0f, 425.0f, "Cancel", 1.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 305.0f, 425.0f, "Save", 1.0f, s->primary));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "date_range_picker.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. timepicker.png */
  CHECK_RC(canvas_create(340, 440, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 15.0f, 15.0f, 310.0f, 410.0f, 28.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 310.0f, 410.0f, 28.0f,
                             s->surface_container_high));

  CHECK_RC(
      draw_text(c, 35.0f, 35.0f, "Select time", 0.9f, s->on_surface_variant));

  /* Digital display chips: 10 : 30 AM */
  CHECK_RC(draw_rounded_rect(c, 35.0f, 65.0f, 80.0f, 60.0f, 12.0f,
                             s->primary_container));
  CHECK_RC(
      draw_text_centered(c, 75.0f, 80.0f, "10", 2.0f, s->on_primary_container));
  CHECK_RC(draw_text_centered(c, 125.0f, 80.0f, ":", 2.0f, s->on_surface));
  CHECK_RC(draw_rounded_rect(c, 135.0f, 65.0f, 80.0f, 60.0f, 12.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_text_centered(c, 175.0f, 80.0f, "30", 2.0f, s->on_surface));

  /* AM/PM toggle */
  CHECK_RC(draw_rounded_rect_stroke(c, 230.0f, 65.0f, 65.0f, 60.0f, 12.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_rounded_rect(c, 230.0f, 65.0f, 65.0f, 30.0f, 12.0f,
                             s->secondary_container));
  CHECK_RC(draw_text_centered(c, 262.0f, 72.0f, "AM", 0.9f,
                              s->on_secondary_container));
  CHECK_RC(
      draw_text_centered(c, 262.0f, 102.0f, "PM", 0.9f, s->on_surface_variant));

  /* Clock Dial */
  {
    float dial_cx = 170.0f;
    float dial_cy = 245.0f;
    float dial_r = 95.0f;
    int h_idx;

    CHECK_RC(
        draw_circle(c, dial_cx, dial_cy, dial_r, s->surface_container_highest));
    CHECK_RC(draw_circle(c, dial_cx, dial_cy, 4.0f, s->primary));

    /* Clock hand to 10 */
    {
      float angle = (-1.5707963f + 10.0f * (3.14159265f / 6.0f));
      float hx = dial_cx + (float)cos((double)angle) * (dial_r - 25.0f);
      float hy = dial_cy + (float)sin((double)angle) * (dial_r - 25.0f);
      CHECK_RC(draw_line(c, dial_cx, dial_cy, hx, hy, 2.0f, s->primary));
      CHECK_RC(draw_circle(c, hx, hy, 16.0f, s->primary));
    }

    for (h_idx = 1; h_idx <= 12; ++h_idx) {
      char num_str[16];
      float angle = (-1.5707963f + (float)h_idx * (3.14159265f / 6.0f));
      float nx = dial_cx + (float)cos((double)angle) * (dial_r - 25.0f);
      float ny = dial_cy + (float)sin((double)angle) * (dial_r - 25.0f);
#if defined(_MSC_VER)
      sprintf_s(num_str, sizeof(num_str), "%d", h_idx);
#else
      sprintf(num_str, "%d", h_idx);
#endif
      CHECK_RC(
          draw_text_centered(c, nx, ny - 8.0f, num_str, 0.9f,
                             (h_idx == 10) ? s->on_primary : s->on_surface));
    }
  }

  CHECK_RC(
      draw_icon(c, 45.0f, 395.0f, ICON_CLOCK, 22.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 230.0f, 388.0f, "Cancel", 1.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 285.0f, 388.0f, "OK", 1.0f, s->primary));

  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "timepicker.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Selection Controls                                                        */
/* ========================================================================= */

ui_error_t render_all_selection_controls(const struct md3_color_scheme *s,
                                         const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int i;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. checkbox.png */
  CHECK_RC(canvas_create(280, 150, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Unchecked */
  CHECK_RC(draw_rounded_rect_stroke(c, 30.0f, 25.0f, 20.0f, 20.0f, 2.0f, 2.0f,
                                    s->outline));
  CHECK_RC(draw_text(c, 65.0f, 28.0f, "Unchecked", 1.0f, s->on_surface));
  /* Checked */
  CHECK_RC(draw_rounded_rect(c, 30.0f, 65.0f, 20.0f, 20.0f, 2.0f, s->primary));
  CHECK_RC(draw_icon(c, 40.0f, 75.0f, ICON_CHECK, 14.0f, s->on_primary));
  CHECK_RC(draw_text(c, 65.0f, 68.0f, "Checked", 1.0f, s->on_surface));
  /* Indeterminate */
  CHECK_RC(draw_rounded_rect(c, 30.0f, 105.0f, 20.0f, 20.0f, 2.0f, s->primary));
  CHECK_RC(draw_line(c, 35.0f, 115.0f, 45.0f, 115.0f, 2.0f, s->on_primary));
  CHECK_RC(draw_text(c, 65.0f, 108.0f, "Indeterminate", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "checkbox.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. radio_button.png */
  CHECK_RC(canvas_create(280, 110, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Selected */
  CHECK_RC(draw_circle_stroke(c, 40.0f, 35.0f, 10.0f, 2.0f, s->primary));
  CHECK_RC(draw_circle(c, 40.0f, 35.0f, 5.0f, s->primary));
  CHECK_RC(draw_text(c, 65.0f, 28.0f, "Selected option", 1.0f, s->on_surface));
  /* Unselected */
  CHECK_RC(draw_circle_stroke(c, 40.0f, 75.0f, 10.0f, 2.0f, s->outline));
  CHECK_RC(
      draw_text(c, 65.0f, 68.0f, "Unselected option", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "radio_button.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. switch.png */
  CHECK_RC(canvas_create(280, 120, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Switch ON */
  CHECK_RC(draw_rounded_rect(c, 30.0f, 25.0f, 52.0f, 32.0f, 16.0f, s->primary));
  CHECK_RC(draw_circle(c, 66.0f, 41.0f, 12.0f, s->on_primary));
  CHECK_RC(draw_icon(c, 66.0f, 41.0f, ICON_CHECK, 12.0f, s->primary));
  CHECK_RC(draw_text(c, 100.0f, 32.0f, "Enabled ON", 1.0f, s->on_surface));
  /* Switch OFF */
  CHECK_RC(draw_rounded_rect_stroke(c, 30.0f, 68.0f, 52.0f, 32.0f, 16.0f, 2.0f,
                                    s->outline));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 68.0f, 52.0f, 32.0f, 16.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_circle(c, 46.0f, 84.0f, 8.0f, s->outline));
  CHECK_RC(draw_text(c, 100.0f, 75.0f, "Disabled OFF", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "switch.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. slider.png */
  CHECK_RC(canvas_create(340, 140, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Continuous Slider with value badge */
  CHECK_RC(draw_rounded_rect(c, 30.0f, 40.0f, 280.0f, 16.0f, 8.0f,
                             s->secondary_container));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 40.0f, 170.0f, 16.0f, 8.0f, s->primary));
  /* Value tooltip badge */
  CHECK_RC(
      draw_rounded_rect(c, 185.0f, 10.0f, 30.0f, 24.0f, 12.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 200.0f, 14.0f, "60", 0.85f, s->on_primary));
  /* Thumb handle */
  CHECK_RC(draw_rounded_rect(c, 198.0f, 26.0f, 4.0f, 44.0f, 2.0f, s->primary));

  /* Discrete Slider with tick marks */
  CHECK_RC(draw_rounded_rect(c, 30.0f, 105.0f, 280.0f, 16.0f, 8.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_rounded_rect(c, 30.0f, 105.0f, 112.0f, 16.0f, 8.0f, s->primary));
  /* Ticks */
  for (i = 0; i <= 5; ++i) {
    float tx = 30.0f + (float)i * 56.0f;
    CHECK_RC(draw_circle(c, tx, 113.0f, 2.0f,
                         (i <= 2) ? s->on_primary : s->primary));
  }
  CHECK_RC(draw_rounded_rect(c, 140.0f, 91.0f, 4.0f, 44.0f, 2.0f, s->primary));

  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "slider.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 5. range_slider.png */
  CHECK_RC(canvas_create(340, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Track */
  CHECK_RC(draw_rounded_rect(c, 30.0f, 42.0f, 280.0f, 16.0f, 8.0f,
                             s->secondary_container));
  /* Active Range Span */
  CHECK_RC(draw_rounded_rect(c, 90.0f, 42.0f, 140.0f, 16.0f, 8.0f, s->primary));
  /* Left Thumb */
  CHECK_RC(draw_rounded_rect(c, 88.0f, 28.0f, 4.0f, 44.0f, 2.0f, s->primary));
  /* Right Thumb */
  CHECK_RC(draw_rounded_rect(c, 228.0f, 28.0f, 4.0f, 44.0f, 2.0f, s->primary));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "range_slider.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 6. pin_input.png */
  CHECK_RC(canvas_create(360, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  for (i = 0; i < 6; ++i) {
    float bx = 30.0f + (float)i * 52.0f;
    if (i == 2) {
      CHECK_RC(draw_rounded_rect_stroke(c, bx, 25.0f, 44.0f, 50.0f, 12.0f, 2.0f,
                                        s->primary));
      CHECK_RC(
          draw_line(c, bx + 22.0f, 35.0f, bx + 22.0f, 65.0f, 2.0f, s->primary));
    } else if (i < 2) {
      CHECK_RC(draw_rounded_rect_stroke(c, bx, 25.0f, 44.0f, 50.0f, 12.0f, 1.0f,
                                        s->outline));
      CHECK_RC(draw_circle(c, bx + 22.0f, 50.0f, 6.0f, s->on_surface));
    } else {
      CHECK_RC(draw_rounded_rect_stroke(c, bx, 25.0f, 44.0f, 50.0f, 12.0f, 1.0f,
                                        s->outline_variant));
    }
  }
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "pin_input.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 7. rating.png */
  CHECK_RC(canvas_create(260, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  for (i = 0; i < 5; ++i) {
    float sx = 40.0f + (float)i * 42.0f;
    CHECK_RC(
        draw_icon(c, sx, 40.0f, (i < 4) ? ICON_STAR : ICON_STAR_OUTLINE, 28.0f,
                  (i < 4) ? UI_COLOR_ARGB(255, 235, 175, 25) : s->outline));
  }
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "rating.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 8. spin_button.png */
  CHECK_RC(canvas_create(240, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 30.0f, 25.0f, 160.0f, 48.0f, 8.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_text(c, 50.0f, 40.0f, "Quantity: 4", 1.0f, s->on_surface));
  /* Stepper buttons */
  CHECK_RC(draw_line(c, 150.0f, 25.0f, 150.0f, 73.0f, 1.0f, s->outline));
  CHECK_RC(draw_line(c, 150.0f, 49.0f, 190.0f, 49.0f, 1.0f, s->outline));
  CHECK_RC(
      draw_icon(c, 170.0f, 37.0f, ICON_ARROW_UP, 14.0f, s->on_surface_variant));
  CHECK_RC(draw_icon(c, 170.0f, 61.0f, ICON_ARROW_DOWN, 14.0f,
                     s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "spin_button.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 9. autocomplete.png */
  CHECK_RC(canvas_create(320, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Text field */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 280.0f, 52.0f, 4.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_line(c, 20.0f, 70.0f, 300.0f, 70.0f, 2.0f, s->primary));
  CHECK_RC(draw_text(c, 35.0f, 26.0f, "Country", 0.75f, s->primary));
  CHECK_RC(draw_text(c, 35.0f, 44.0f, "Unit", 1.0f, s->on_surface));
  CHECK_RC(draw_line(c, 70.0f, 42.0f, 70.0f, 60.0f, 1.5f, s->primary));
  /* Dropdown suggestions */
  CHECK_RC(draw_shadow(c, 20.0f, 76.0f, 280.0f, 120.0f, 8.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 76.0f, 280.0f, 120.0f, 8.0f,
                             s->surface_container_low));
  /* Item 1 */
  CHECK_RC(draw_text(c, 35.0f, 92.0f, "United States", 1.0f, s->on_surface));
  /* Item 2 (Highlighted) */
  CHECK_RC(draw_rounded_rect(c, 22.0f, 116.0f, 276.0f, 36.0f, 4.0f,
                             s->secondary_container));
  CHECK_RC(draw_text(c, 35.0f, 126.0f, "United Kingdom", 1.0f,
                     s->on_secondary_container));
  /* Item 3 */
  CHECK_RC(
      draw_text(c, 35.0f, 162.0f, "United Arab Emirates", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "autocomplete.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 10. select.png */
  CHECK_RC(canvas_create(280, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 25.0f, 22.0f, 230.0f, 56.0f, 8.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_text(c, 40.0f, 14.0f, " Fruit ", 0.75f, s->primary));
  CHECK_RC(draw_text(c, 40.0f, 42.0f, "Apple", 1.0f, s->on_surface));
  CHECK_RC(draw_icon(c, 230.0f, 50.0f, ICON_ARROW_DOWN, 18.0f,
                     s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "select.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 11. text_field.png */
  CHECK_RC(canvas_create(340, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Filled Text Field */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 300.0f, 56.0f, 4.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_line(c, 20.0f, 74.0f, 320.0f, 74.0f, 2.0f, s->primary));
  CHECK_RC(draw_text(c, 35.0f, 27.0f, "Label (Filled)", 0.75f, s->primary));
  CHECK_RC(draw_text(c, 35.0f, 46.0f, "Input text value", 1.0f, s->on_surface));

  /* Outlined Text Field */
  CHECK_RC(draw_rounded_rect_stroke(c, 20.0f, 100.0f, 300.0f, 56.0f, 8.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_text(c, 35.0f, 92.0f, " Label (Outlined) ", 0.75f, s->primary));
  CHECK_RC(
      draw_text(c, 35.0f, 122.0f, "Supporting value", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "text_field.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}
