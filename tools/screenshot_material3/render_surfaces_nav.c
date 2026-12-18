/**
 * @file render_surfaces_nav.c
 * @brief Material 3 containment, cards, navigation, and overlay/dialog
 * screenshot renderers.
 */

/* clang-format off */
#include "components_render_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/* ========================================================================= */
/* Containment & Cards                                                       */
/* ========================================================================= */

ui_error_t render_all_containment_and_cards(const struct md3_color_scheme *s,
                                            const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int i;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. card_elevated.png */
  CHECK_RC(canvas_create(320, 240, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 20.0f, 20.0f, 280.0f, 200.0f, 16.0f, 1));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 280.0f, 200.0f, 16.0f,
                             s->surface_container_low));
  /* Thumbnail media */
  CHECK_RC(draw_rounded_rect(c, 35.0f, 35.0f, 250.0f, 80.0f, 10.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_icon(c, 160.0f, 75.0f, ICON_STAR, 32.0f, s->on_secondary_container));
  CHECK_RC(
      draw_text(c, 35.0f, 130.0f, "Elevated Card Title", 1.2f, s->on_surface));
  CHECK_RC(draw_text(c, 35.0f, 155.0f, "Supporting secondary text line.", 0.85f,
                     s->on_surface_variant));
  CHECK_RC(draw_btn_filled_tonal(c, 190.0f, 180.0f, 95.0f, 32.0f, "Action", s));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "card_elevated.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. card_filled.png */
  CHECK_RC(canvas_create(320, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 280.0f, 140.0f, 16.0f,
                             s->surface_container_highest));
  CHECK_RC(
      draw_text(c, 40.0f, 40.0f, "Filled Card Headline", 1.2f, s->on_surface));
  CHECK_RC(draw_text(c, 40.0f, 65.0f, "Material 3 tonal surface fill.", 0.9f,
                     s->on_surface_variant));
  CHECK_RC(draw_btn_filled(c, 180.0f, 110.0f, 100.0f, 36.0f, "Explore", s));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "card_filled.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. card_outlined.png */
  CHECK_RC(canvas_create(320, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 20.0f, 20.0f, 280.0f, 140.0f, 16.0f,
                                    1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 40.0f, 40.0f, "Outlined Card", 1.2f, s->on_surface));
  CHECK_RC(draw_text(c, 40.0f, 65.0f, "Subtle structural containment.", 0.9f,
                     s->on_surface_variant));
  CHECK_RC(draw_btn_outlined(c, 180.0f, 110.0f, 100.0f, 36.0f, "Details", s));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "card_outlined.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. chips.png */
  CHECK_RC(canvas_create(440, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Assist chip */
  CHECK_RC(draw_rounded_rect_stroke(c, 20.0f, 32.0f, 90.0f, 32.0f, 8.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_icon(c, 34.0f, 48.0f, ICON_CALENDAR, 14.0f, s->primary));
  CHECK_RC(draw_text(c, 48.0f, 42.0f, "Assist", 0.9f, s->on_surface));

  /* Filter chip (selected) */
  CHECK_RC(draw_rounded_rect(c, 120.0f, 32.0f, 90.0f, 32.0f, 8.0f,
                             s->secondary_container));
  CHECK_RC(draw_icon(c, 134.0f, 48.0f, ICON_CHECK, 14.0f,
                     s->on_secondary_container));
  CHECK_RC(
      draw_text(c, 148.0f, 42.0f, "Filter", 0.9f, s->on_secondary_container));

  /* Input chip */
  CHECK_RC(draw_rounded_rect_stroke(c, 220.0f, 32.0f, 90.0f, 32.0f, 8.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_text(c, 234.0f, 42.0f, "Input", 0.9f, s->on_surface));
  CHECK_RC(
      draw_icon(c, 292.0f, 48.0f, ICON_CLOSE, 14.0f, s->on_surface_variant));

  /* Suggestion chip */
  CHECK_RC(draw_rounded_rect_stroke(c, 320.0f, 32.0f, 105.0f, 32.0f, 8.0f, 1.0f,
                                    s->outline));
  CHECK_RC(draw_text(c, 335.0f, 42.0f, "Suggestion", 0.9f, s->on_surface));

  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "chips.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 5. badge.png */
  CHECK_RC(canvas_create(220, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Icon with dot badge */
  CHECK_RC(draw_icon(c, 60.0f, 50.0f, ICON_BELL, 28.0f, s->on_surface_variant));
  CHECK_RC(draw_circle(c, 72.0f, 38.0f, 4.0f, s->error));
  /* Icon with count badge */
  CHECK_RC(
      draw_icon(c, 140.0f, 50.0f, ICON_HOME, 28.0f, s->on_surface_variant));
  CHECK_RC(draw_rounded_rect(c, 148.0f, 30.0f, 22.0f, 16.0f, 8.0f, s->error));
  CHECK_RC(draw_text_centered(c, 159.0f, 33.0f, "9+", 0.7f, s->on_error));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "badge.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 6. avatar.png */
  CHECK_RC(canvas_create(340, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Initials */
  CHECK_RC(draw_circle(c, 50.0f, 50.0f, 24.0f, s->primary_container));
  CHECK_RC(
      draw_text_centered(c, 50.0f, 42.0f, "SM", 1.0f, s->on_primary_container));
  /* Icon */
  CHECK_RC(draw_circle(c, 115.0f, 50.0f, 24.0f, s->secondary_container));
  CHECK_RC(draw_icon(c, 115.0f, 50.0f, ICON_PERSON, 24.0f,
                     s->on_secondary_container));
  /* Avatar Group */
  for (i = 0; i < 3; ++i) {
    float gx = 195.0f + (float)i * 32.0f;
    CHECK_RC(draw_circle(c, gx, 50.0f, 20.0f, s->surface_container_highest));
    CHECK_RC(draw_circle_stroke(c, gx, 50.0f, 20.0f, 2.0f, s->surface));
  }
  CHECK_RC(draw_circle(c, 291.0f, 50.0f, 20.0f, s->surface_container_high));
  CHECK_RC(draw_circle_stroke(c, 291.0f, 50.0f, 20.0f, 2.0f, s->surface));
  CHECK_RC(draw_text_centered(c, 291.0f, 44.0f, "+4", 0.8f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "avatar.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 7. divider.png */
  CHECK_RC(canvas_create(320, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(
      draw_text(c, 20.0f, 20.0f, "Full Width Divider", 0.9f, s->on_surface));
  CHECK_RC(draw_line(c, 20.0f, 40.0f, 300.0f, 40.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 60.0f, 55.0f, "Inset Divider Below Item", 0.9f,
                     s->on_surface));
  CHECK_RC(draw_line(c, 60.0f, 75.0f, 300.0f, 75.0f, 1.0f, s->outline_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "divider.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 8. list.png */
  CHECK_RC(canvas_create(340, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Item 1 */
  CHECK_RC(draw_circle(c, 45.0f, 45.0f, 18.0f, s->primary_container));
  CHECK_RC(
      draw_icon(c, 45.0f, 45.0f, ICON_FOLDER, 18.0f, s->on_primary_container));
  CHECK_RC(draw_text(c, 75.0f, 35.0f, "Photos", 1.0f, s->on_surface));
  CHECK_RC(
      draw_text(c, 75.0f, 50.0f, "Jan 9, 2026", 0.8f, s->on_surface_variant));
  CHECK_RC(draw_icon(c, 305.0f, 45.0f, ICON_MORE_VERT, 16.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_line(c, 75.0f, 70.0f, 320.0f, 70.0f, 1.0f, s->outline_variant));

  /* Item 2 */
  CHECK_RC(draw_circle(c, 45.0f, 95.0f, 18.0f, s->secondary_container));
  CHECK_RC(
      draw_icon(c, 45.0f, 95.0f, ICON_EDIT, 18.0f, s->on_secondary_container));
  CHECK_RC(draw_text(c, 75.0f, 85.0f, "Documents", 1.0f, s->on_surface));
  CHECK_RC(
      draw_text(c, 75.0f, 100.0f, "Feb 17, 2026", 0.8f, s->on_surface_variant));
  CHECK_RC(draw_icon(c, 305.0f, 95.0f, ICON_MORE_VERT, 16.0f,
                     s->on_surface_variant));
  CHECK_RC(
      draw_line(c, 75.0f, 120.0f, 320.0f, 120.0f, 1.0f, s->outline_variant));

  /* Item 3 */
  CHECK_RC(draw_circle(c, 45.0f, 145.0f, 18.0f, s->tertiary_container));
  CHECK_RC(
      draw_icon(c, 45.0f, 145.0f, ICON_STAR, 18.0f, s->on_tertiary_container));
  CHECK_RC(draw_text(c, 75.0f, 135.0f, "Favorites", 1.0f, s->on_surface));
  CHECK_RC(draw_text(c, 75.0f, 150.0f, "Work files and specs", 0.8f,
                     s->on_surface_variant));
  CHECK_RC(draw_icon(c, 305.0f, 145.0f, ICON_MORE_VERT, 16.0f,
                     s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "list.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 9. accordion.png */
  CHECK_RC(canvas_create(340, 160, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Expanded panel */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 15.0f, 300.0f, 85.0f, 12.0f,
                             s->surface_container_low));
  CHECK_RC(
      draw_text(c, 35.0f, 30.0f, "Personal Information", 1.0f, s->on_surface));
  CHECK_RC(
      draw_icon(c, 295.0f, 35.0f, ICON_ARROW_UP, 16.0f, s->on_surface_variant));
  CHECK_RC(draw_line(c, 35.0f, 50.0f, 305.0f, 50.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 35.0f, 62.0f, "Name: Samuel Marks", 0.85f,
                     s->on_surface_variant));
  CHECK_RC(draw_text(c, 35.0f, 78.0f, "Location: Sydney, Australia", 0.85f,
                     s->on_surface_variant));

  /* Collapsed panel */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 108.0f, 300.0f, 40.0f, 12.0f,
                             s->surface_container_low));
  CHECK_RC(
      draw_text(c, 35.0f, 120.0f, "Account Preferences", 1.0f, s->on_surface));
  CHECK_RC(draw_icon(c, 295.0f, 126.0f, ICON_ARROW_DOWN, 16.0f,
                     s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "accordion.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 10. carousel.png */
  CHECK_RC(canvas_create(440, 160, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Card 1 (Hero) */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 15.0f, 180.0f, 130.0f, 20.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 110.0f, 60.0f, ICON_STAR, 32.0f, s->on_primary_container));
  CHECK_RC(draw_text(c, 35.0f, 115.0f, "Featured Story", 1.0f,
                     s->on_primary_container));
  /* Card 2 */
  CHECK_RC(draw_rounded_rect(c, 210.0f, 15.0f, 140.0f, 130.0f, 20.0f,
                             s->secondary_container));
  CHECK_RC(draw_icon(c, 280.0f, 60.0f, ICON_HEART, 28.0f,
                     s->on_secondary_container));
  CHECK_RC(
      draw_text(c, 225.0f, 115.0f, "Popular", 1.0f, s->on_secondary_container));
  /* Card 3 (Peeked) */
  CHECK_RC(draw_rounded_rect(c, 360.0f, 15.0f, 80.0f, 130.0f, 20.0f,
                             s->tertiary_container));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "carousel.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 11. empty_state.png */
  CHECK_RC(canvas_create(320, 240, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_circle(c, 160.0f, 70.0f, 36.0f, s->surface_container_highest));
  CHECK_RC(
      draw_icon(c, 160.0f, 70.0f, ICON_SEARCH, 36.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 160.0f, 125.0f, "No Results Found", 1.2f,
                              s->on_surface));
  CHECK_RC(draw_text_centered(c, 160.0f, 150.0f,
                              "Try adjusting your search criteria.", 0.85f,
                              s->on_surface_variant));
  CHECK_RC(draw_btn_filled(c, 110.0f, 180.0f, 100.0f, 36.0f, "Clear", s));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "empty_state.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 12. skeleton.png */
  CHECK_RC(canvas_create(320, 160, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 25.0f, 25.0f, 50.0f, 50.0f, 25.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_rounded_rect(c, 90.0f, 32.0f, 180.0f, 14.0f, 4.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_rounded_rect(c, 90.0f, 54.0f, 130.0f, 12.0f, 4.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_rounded_rect(c, 25.0f, 95.0f, 270.0f, 16.0f, 4.0f,
                             s->surface_container_highest));
  CHECK_RC(draw_rounded_rect(c, 25.0f, 120.0f, 220.0f, 16.0f, 4.0f,
                             s->surface_container_highest));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "skeleton.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 13. aspect_ratio.png */
  CHECK_RC(canvas_create(320, 200, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 280.0f, 157.5f, 12.0f,
                             s->surface_container_high));
  CHECK_RC(draw_icon(c, 160.0f, 90.0f, ICON_PLAY, 40.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 160.0f, 130.0f, "16:9 Aspect Ratio", 0.9f,
                              s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "aspect_ratio.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Navigation                                                                */
/* ========================================================================= */

ui_error_t render_all_navigation(const struct md3_color_scheme *s,
                                 const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. navigation_bar.png (Bottom navigation) */
  CHECK_RC(canvas_create(360, 110, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 0.0f, 10.0f, 360.0f, 90.0f, 0.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 0.0f, 15.0f, 360.0f, 90.0f, 0.0f,
                             s->surface_container));
  /* Destination 1: Active */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 28.0f, 60.0f, 32.0f, 16.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_icon(c, 50.0f, 44.0f, ICON_HOME, 20.0f, s->on_secondary_container));
  CHECK_RC(draw_text_centered(c, 50.0f, 68.0f, "Home", 0.8f, s->on_surface));
  /* Destination 2 */
  CHECK_RC(
      draw_icon(c, 135.0f, 44.0f, ICON_SEARCH, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 135.0f, 68.0f, "Search", 0.8f,
                              s->on_surface_variant));
  /* Destination 3 with Badge */
  CHECK_RC(
      draw_icon(c, 225.0f, 44.0f, ICON_BELL, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_circle(c, 235.0f, 36.0f, 4.0f, s->error));
  CHECK_RC(draw_text_centered(c, 225.0f, 68.0f, "Alerts", 0.8f,
                              s->on_surface_variant));
  /* Destination 4 */
  CHECK_RC(
      draw_icon(c, 310.0f, 44.0f, ICON_SETTINGS, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 310.0f, 68.0f, "Settings", 0.8f,
                              s->on_surface_variant));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "navigation_bar.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. navigation_rail.png */
  CHECK_RC(canvas_create(110, 360, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 10.0f, 10.0f, 90.0f, 340.0f, 16.0f,
                             s->surface_container));
  /* Menu icon */
  CHECK_RC(draw_icon(c, 55.0f, 35.0f, ICON_MENU, 22.0f, s->on_surface_variant));
  /* FAB in rail */
  CHECK_RC(draw_shadow(c, 27.0f, 65.0f, 56.0f, 56.0f, 16.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 27.0f, 65.0f, 56.0f, 56.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 55.0f, 93.0f, ICON_EDIT, 22.0f, s->on_primary_container));
  /* Item 1 Active */
  CHECK_RC(draw_rounded_rect(c, 25.0f, 150.0f, 60.0f, 32.0f, 16.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_icon(c, 55.0f, 166.0f, ICON_HOME, 20.0f, s->on_secondary_container));
  CHECK_RC(draw_text_centered(c, 55.0f, 188.0f, "Home", 0.75f, s->on_surface));
  /* Item 2 */
  CHECK_RC(
      draw_icon(c, 55.0f, 225.0f, ICON_STAR, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 55.0f, 245.0f, "Starred", 0.75f,
                              s->on_surface_variant));
  /* Item 3 */
  CHECK_RC(
      draw_icon(c, 55.0f, 280.0f, ICON_SETTINGS, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 55.0f, 300.0f, "Settings", 0.75f,
                              s->on_surface_variant));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "navigation_rail.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. navigation_drawer.png */
  CHECK_RC(canvas_create(280, 360, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 10.0f, 10.0f, 260.0f, 340.0f, 16.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 10.0f, 10.0f, 260.0f, 340.0f, 16.0f,
                             s->surface_container_low));
  CHECK_RC(draw_text(c, 30.0f, 35.0f, "Mail & Notes", 1.2f, s->on_surface));
  /* Active Destination Pill */
  CHECK_RC(draw_rounded_rect(c, 22.0f, 65.0f, 236.0f, 48.0f, 24.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_icon(c, 45.0f, 89.0f, ICON_HOME, 20.0f, s->on_secondary_container));
  CHECK_RC(
      draw_text(c, 70.0f, 82.0f, "Inbox", 1.0f, s->on_secondary_container));
  CHECK_RC(draw_text(c, 220.0f, 82.0f, "24", 0.9f, s->on_secondary_container));
  /* Item 2 */
  CHECK_RC(
      draw_icon(c, 45.0f, 137.0f, ICON_STAR, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 70.0f, 130.0f, "Starred", 1.0f, s->on_surface_variant));
  /* Item 3 */
  CHECK_RC(
      draw_icon(c, 45.0f, 185.0f, ICON_BELL, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 70.0f, 178.0f, "Notifications", 1.0f,
                     s->on_surface_variant));
  /* Divider */
  CHECK_RC(
      draw_line(c, 25.0f, 215.0f, 255.0f, 215.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 30.0f, 230.0f, "Labels", 0.85f, s->on_surface_variant));
  /* Item 4 */
  CHECK_RC(
      draw_icon(c, 45.0f, 265.0f, ICON_FOLDER, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 70.0f, 258.0f, "Work Projects", 1.0f,
                     s->on_surface_variant));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "navigation_drawer.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. top_app_bar.png */
  CHECK_RC(canvas_create(440, 90, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 10.0f, 10.0f, 420.0f, 68.0f, 12.0f,
                             s->surface_container));
  CHECK_RC(draw_icon(c, 40.0f, 44.0f, ICON_MENU, 24.0f, s->on_surface));
  CHECK_RC(draw_text(c, 75.0f, 35.0f, "Dashboard Title", 1.25f, s->on_surface));
  CHECK_RC(
      draw_icon(c, 325.0f, 44.0f, ICON_SEARCH, 20.0f, s->on_surface_variant));
  CHECK_RC(
      draw_icon(c, 365.0f, 44.0f, ICON_BELL, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_icon(c, 400.0f, 44.0f, ICON_MORE_VERT, 20.0f,
                     s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "top_app_bar.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 5. bottom_app_bar.png */
  CHECK_RC(canvas_create(440, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 10.0f, 15.0f, 420.0f, 70.0f, 16.0f,
                             s->surface_container));
  CHECK_RC(draw_icon(c, 45.0f, 50.0f, ICON_MENU, 22.0f, s->on_surface));
  CHECK_RC(
      draw_icon(c, 95.0f, 50.0f, ICON_SEARCH, 22.0f, s->on_surface_variant));
  CHECK_RC(
      draw_icon(c, 145.0f, 50.0f, ICON_DELETE, 22.0f, s->on_surface_variant));
  /* Docked FAB */
  CHECK_RC(draw_shadow(c, 345.0f, 22.0f, 56.0f, 56.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 345.0f, 22.0f, 56.0f, 56.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 373.0f, 50.0f, ICON_ADD, 24.0f, s->on_primary_container));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "bottom_app_bar.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 6. tabs.png */
  CHECK_RC(canvas_create(400, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 25.0f, 370.0f, 50.0f, 8.0f,
                             s->surface_container));
  /* Tab 1 Active */
  CHECK_RC(draw_text_centered(c, 75.0f, 42.0f, "Overview", 1.0f, s->primary));
  CHECK_RC(draw_rounded_rect(c, 45.0f, 71.0f, 60.0f, 3.0f, 1.5f, s->primary));
  /* Tab 2 */
  CHECK_RC(draw_text_centered(c, 200.0f, 42.0f, "Specs", 1.0f,
                              s->on_surface_variant));
  /* Tab 3 */
  CHECK_RC(draw_text_centered(c, 325.0f, 42.0f, "Metrics", 1.0f,
                              s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "tabs.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 7. breadcrumbs.png */
  CHECK_RC(canvas_create(380, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_text(c, 25.0f, 32.0f, "Home", 1.0f, s->primary));
  CHECK_RC(draw_icon(c, 75.0f, 40.0f, ICON_ARROW_RIGHT, 14.0f, s->outline));
  CHECK_RC(draw_text(c, 90.0f, 32.0f, "Library", 1.0f, s->primary));
  CHECK_RC(draw_icon(c, 160.0f, 40.0f, ICON_ARROW_RIGHT, 14.0f, s->outline));
  CHECK_RC(draw_text(c, 175.0f, 32.0f, "Components", 1.0f, s->primary));
  CHECK_RC(draw_icon(c, 275.0f, 40.0f, ICON_ARROW_RIGHT, 14.0f, s->outline));
  CHECK_RC(draw_text(c, 290.0f, 32.0f, "Button", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "breadcrumbs.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 8. stepper.png */
  CHECK_RC(canvas_create(380, 100, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Connecting lines */
  CHECK_RC(draw_line(c, 60.0f, 40.0f, 190.0f, 40.0f, 2.0f, s->primary));
  CHECK_RC(
      draw_line(c, 190.0f, 40.0f, 320.0f, 40.0f, 2.0f, s->outline_variant));
  /* Step 1: Completed */
  CHECK_RC(draw_circle(c, 60.0f, 40.0f, 16.0f, s->primary));
  CHECK_RC(draw_icon(c, 60.0f, 40.0f, ICON_CHECK, 12.0f, s->on_primary));
  CHECK_RC(draw_text_centered(c, 60.0f, 65.0f, "Cart", 0.85f, s->on_surface));
  /* Step 2: Active */
  CHECK_RC(draw_circle(c, 190.0f, 40.0f, 16.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 190.0f, 32.0f, "2", 1.0f, s->on_primary));
  CHECK_RC(draw_text_centered(c, 190.0f, 65.0f, "Shipping", 0.85f, s->primary));
  /* Step 3: Upcoming */
  CHECK_RC(draw_circle_stroke(c, 320.0f, 40.0f, 16.0f, 2.0f, s->outline));
  CHECK_RC(draw_text_centered(c, 320.0f, 32.0f, "3", 1.0f, s->outline));
  CHECK_RC(draw_text_centered(c, 320.0f, 65.0f, "Payment", 0.85f,
                              s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "stepper.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 9. page_indicator.png */
  CHECK_RC(canvas_create(240, 60, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_circle(c, 70.0f, 30.0f, 4.0f, s->outline_variant));
  /* Active elongated pill */
  CHECK_RC(draw_rounded_rect(c, 86.0f, 26.0f, 24.0f, 8.0f, 4.0f, s->primary));
  CHECK_RC(draw_circle(c, 124.0f, 30.0f, 4.0f, s->outline_variant));
  CHECK_RC(draw_circle(c, 142.0f, 30.0f, 4.0f, s->outline_variant));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "page_indicator.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Overlays, Dialogs & Menus                                                 */
/* ========================================================================= */

ui_error_t render_all_overlays_and_dialogs(const struct md3_color_scheme *s,
                                           const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. dialog.png */
  CHECK_RC(canvas_create(340, 260, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 20.0f, 20.0f, 300.0f, 220.0f, 28.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 300.0f, 220.0f, 28.0f,
                             s->surface_container_high));
  /* Icon */
  CHECK_RC(draw_icon(c, 170.0f, 55.0f, ICON_INFO, 28.0f, s->secondary));
  /* Headline */
  CHECK_RC(draw_text_centered(c, 170.0f, 85.0f, "Reset Settings?", 1.3f,
                              s->on_surface));
  /* Supporting text */
  CHECK_RC(draw_text_centered(c, 170.0f, 115.0f, "This will restore default",
                              0.85f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 170.0f, 133.0f, "system preferences.", 0.85f,
                              s->on_surface_variant));
  /* Actions */
  CHECK_RC(draw_btn_text(c, 140.0f, 185.0f, 70.0f, 36.0f, "Cancel", s));
  CHECK_RC(draw_btn_filled(c, 220.0f, 185.0f, 80.0f, 36.0f, "Confirm", s));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "dialog.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. bottom_sheet.png */
  CHECK_RC(canvas_create(340, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 15.0f, 20.0f, 310.0f, 200.0f, 28.0f, 4));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 20.0f, 310.0f, 200.0f, 28.0f,
                             s->surface_container_low));
  CHECK_RC(draw_icon(c, 170.0f, 35.0f, ICON_DRAG_HANDLE, 28.0f, s->outline));
  CHECK_RC(draw_text(c, 35.0f, 55.0f, "Share Options", 1.2f, s->on_surface));
  /* Option 1 */
  CHECK_RC(
      draw_icon(c, 45.0f, 100.0f, ICON_SHARE, 20.0f, s->on_surface_variant));
  CHECK_RC(
      draw_text(c, 75.0f, 92.0f, "Send copy via link", 1.0f, s->on_surface));
  /* Option 2 */
  CHECK_RC(
      draw_icon(c, 45.0f, 145.0f, ICON_EDIT, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 75.0f, 137.0f, "Collaborate with team", 1.0f,
                     s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "bottom_sheet.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. snackbar.png */
  CHECK_RC(canvas_create(360, 90, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 20.0f, 20.0f, 320.0f, 48.0f, 8.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 320.0f, 48.0f, 8.0f,
                             s->inverse_surface));
  CHECK_RC(draw_text(c, 36.0f, 36.0f, "Message sent to archive.", 0.9f,
                     s->inverse_on_surface));
  CHECK_RC(draw_text(c, 275.0f, 36.0f, "Undo", 0.95f, s->inverse_primary));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "snackbar.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. banner.png */
  CHECK_RC(canvas_create(360, 110, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 10.0f, 330.0f, 88.0f, 12.0f,
                             s->surface_container));
  CHECK_RC(draw_icon(c, 40.0f, 40.0f, ICON_WARNING, 24.0f, s->primary));
  CHECK_RC(draw_text(c, 65.0f, 28.0f, "Low storage remaining.", 1.0f,
                     s->on_surface));
  CHECK_RC(draw_text(c, 65.0f, 46.0f, "Back up files now.", 0.85f,
                     s->on_surface_variant));
  CHECK_RC(draw_text(c, 190.0f, 70.0f, "Dismiss", 0.9f, s->primary));
  CHECK_RC(draw_text(c, 260.0f, 70.0f, "Manage", 0.9f, s->primary));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "banner.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 5. inline_alert.png */
  CHECK_RC(canvas_create(360, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 330.0f, 50.0f, 12.0f,
                             s->error_container));
  CHECK_RC(
      draw_icon(c, 40.0f, 40.0f, ICON_WARNING, 20.0f, s->on_error_container));
  CHECK_RC(draw_text(c, 65.0f, 32.0f, "Critical network outage detected.",
                     0.95f, s->on_error_container));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "inline_alert.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 6. tooltip.png */
  CHECK_RC(canvas_create(220, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 30.0f, 20.0f, 160.0f, 36.0f, 6.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 20.0f, 160.0f, 36.0f, 6.0f,
                             s->inverse_surface));
  CHECK_RC(draw_text_centered(c, 110.0f, 30.0f, "Copy to clipboard", 0.85f,
                              s->inverse_on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "tooltip.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 7. menu.png */
  CHECK_RC(canvas_create(240, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 20.0f, 15.0f, 200.0f, 150.0f, 8.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 15.0f, 200.0f, 150.0f, 8.0f,
                             s->surface_container));
  /* Item 1 */
  CHECK_RC(draw_icon(c, 42.0f, 40.0f, ICON_EDIT, 16.0f, s->on_surface));
  CHECK_RC(draw_text(c, 65.0f, 32.0f, "Edit file", 0.95f, s->on_surface));
  CHECK_RC(draw_text(c, 170.0f, 32.0f, "Ctrl+E", 0.75f, s->outline));
  /* Item 2 */
  CHECK_RC(draw_icon(c, 42.0f, 75.0f, ICON_SHARE, 16.0f, s->on_surface));
  CHECK_RC(draw_text(c, 65.0f, 67.0f, "Share link", 0.95f, s->on_surface));
  /* Divider */
  CHECK_RC(
      draw_line(c, 20.0f, 100.0f, 220.0f, 100.0f, 1.0f, s->outline_variant));
  /* Item 3 (Destructive) */
  CHECK_RC(draw_icon(c, 42.0f, 125.0f, ICON_DELETE, 16.0f, s->error));
  CHECK_RC(draw_text(c, 65.0f, 117.0f, "Remove", 0.95f, s->error));
  CHECK_RC(draw_text(c, 175.0f, 117.0f, "Del", 0.75f, s->outline));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "menu.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 8. color_picker.png */
  CHECK_RC(canvas_create(280, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 20.0f, 15.0f, 240.0f, 190.0f, 16.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 20.0f, 15.0f, 240.0f, 190.0f, 16.0f,
                             s->surface_container));
  /* Color palette preview block */
  CHECK_RC(draw_rounded_rect(c, 35.0f, 30.0f, 210.0f, 80.0f, 8.0f, s->primary));
  /* Hue slider */
  CHECK_RC(draw_rounded_rect(c, 35.0f, 125.0f, 210.0f, 16.0f, 8.0f,
                             s->secondary_container));
  CHECK_RC(draw_circle(c, 120.0f, 133.0f, 10.0f, s->primary));
  CHECK_RC(draw_circle_stroke(c, 120.0f, 133.0f, 10.0f, 2.0f, s->surface));
  /* Hex value */
  CHECK_RC(draw_text(c, 35.0f, 162.0f, "HEX: #6750A4", 1.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "color_picker.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 9. command_palette.png */
  CHECK_RC(canvas_create(360, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_shadow(c, 15.0f, 15.0f, 330.0f, 190.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 330.0f, 190.0f, 16.0f,
                             s->surface_container_high));
  /* Search input */
  CHECK_RC(draw_icon(c, 38.0f, 42.0f, ICON_SEARCH, 20.0f, s->primary));
  CHECK_RC(draw_text(c, 60.0f, 34.0f, "Type command...", 1.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_line(c, 15.0f, 65.0f, 345.0f, 65.0f, 1.0f, s->outline_variant));
  /* Result 1 (Active) */
  CHECK_RC(draw_rounded_rect(c, 25.0f, 75.0f, 310.0f, 36.0f, 8.0f,
                             s->secondary_container));
  CHECK_RC(draw_icon(c, 45.0f, 93.0f, ICON_SETTINGS, 16.0f,
                     s->on_secondary_container));
  CHECK_RC(draw_text(c, 68.0f, 85.0f, "Open User Settings", 0.95f,
                     s->on_secondary_container));
  /* Result 2 */
  CHECK_RC(
      draw_icon(c, 45.0f, 130.0f, ICON_FOLDER, 16.0f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 68.0f, 122.0f, "Browse Recent Projects", 0.95f,
                     s->on_surface));
  /* Result 3 */
  CHECK_RC(
      draw_icon(c, 45.0f, 165.0f, ICON_STAR, 16.0f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 68.0f, 157.0f, "View Component Catalog", 0.95f,
                     s->on_surface));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "command_palette.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}
