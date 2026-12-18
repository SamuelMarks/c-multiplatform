/**
 * @file render_data_workspace.c
 * @brief Material 3 data hierarchy, media/workspace, progress/shapes, and
 * catalog overview renderers.
 */

/* clang-format off */
#include "components_render_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/* ========================================================================= */
/* Data & Hierarchy                                                          */
/* ========================================================================= */

ui_error_t render_all_data_and_hierarchy(const struct md3_color_scheme *s,
                                         const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. table.png */
  CHECK_RC(canvas_create(440, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 15.0f, 15.0f, 410.0f, 190.0f, 12.0f,
                                    1.0f, s->outline_variant));
  /* Header Row */
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 410.0f, 40.0f, 12.0f,
                             s->surface_container));
  CHECK_RC(draw_rounded_rect_stroke(c, 30.0f, 26.0f, 16.0f, 16.0f, 2.0f, 1.5f,
                                    s->outline));
  CHECK_RC(draw_text(c, 65.0f, 28.0f, "Item Name", 0.9f, s->on_surface));
  CHECK_RC(draw_icon(c, 145.0f, 35.0f, ICON_ARROW_DOWN, 12.0f, s->on_surface));
  CHECK_RC(draw_text(c, 195.0f, 28.0f, "Category", 0.9f, s->on_surface));
  CHECK_RC(draw_text(c, 320.0f, 28.0f, "Price", 0.9f, s->on_surface));
  CHECK_RC(draw_line(c, 15.0f, 55.0f, 425.0f, 55.0f, 1.0f, s->outline_variant));

  /* Row 1 */
  CHECK_RC(draw_rounded_rect_stroke(c, 30.0f, 72.0f, 16.0f, 16.0f, 2.0f, 1.5f,
                                    s->outline));
  CHECK_RC(draw_text(c, 65.0f, 72.0f, "Widget Alpha", 0.95f, s->on_surface));
  CHECK_RC(
      draw_text(c, 195.0f, 72.0f, "Electronics", 0.85f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 320.0f, 72.0f, "$49.99", 0.95f, s->on_surface));
  CHECK_RC(
      draw_line(c, 15.0f, 100.0f, 425.0f, 100.0f, 1.0f, s->outline_variant));

  /* Row 2 (Selected) */
  CHECK_RC(draw_rounded_rect(c, 16.0f, 101.0f, 408.0f, 45.0f, 0.0f,
                             s->secondary_container));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 116.0f, 16.0f, 16.0f, 2.0f, s->primary));
  CHECK_RC(draw_icon(c, 38.0f, 124.0f, ICON_CHECK, 12.0f, s->on_primary));
  CHECK_RC(draw_text(c, 65.0f, 116.0f, "Widget Beta", 0.95f,
                     s->on_secondary_container));
  CHECK_RC(draw_text(c, 195.0f, 116.0f, "Industrial", 0.85f,
                     s->on_secondary_container));
  CHECK_RC(draw_text(c, 320.0f, 116.0f, "$129.00", 0.95f,
                     s->on_secondary_container));
  CHECK_RC(
      draw_line(c, 15.0f, 146.0f, 425.0f, 146.0f, 1.0f, s->outline_variant));

  /* Row 3 */
  CHECK_RC(draw_rounded_rect_stroke(c, 30.0f, 162.0f, 16.0f, 16.0f, 2.0f, 1.5f,
                                    s->outline));
  CHECK_RC(draw_text(c, 65.0f, 162.0f, "Widget Gamma", 0.95f, s->on_surface));
  CHECK_RC(
      draw_text(c, 195.0f, 162.0f, "Hardware", 0.85f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 320.0f, 162.0f, "$18.50", 0.95f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "table.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. paginator.png */
  CHECK_RC(canvas_create(380, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_text(c, 25.0f, 32.0f, "Rows per page: 10", 0.9f,
                     s->on_surface_variant));
  CHECK_RC(draw_icon(c, 185.0f, 40.0f, ICON_ARROW_DOWN, 12.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_text(c, 220.0f, 32.0f, "1-10 of 42", 0.9f, s->on_surface));
  CHECK_RC(
      draw_icon(c, 310.0f, 40.0f, ICON_ARROW_LEFT, 16.0f, s->outline_variant));
  CHECK_RC(draw_icon(c, 345.0f, 40.0f, ICON_ARROW_RIGHT, 16.0f, s->on_surface));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "paginator.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. tree.png */
  CHECK_RC(canvas_create(300, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Level 0 */
  CHECK_RC(draw_icon(c, 35.0f, 30.0f, ICON_ARROW_DOWN, 14.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_icon(c, 55.0f, 30.0f, ICON_FOLDER, 16.0f, s->primary));
  CHECK_RC(draw_text(c, 75.0f, 22.0f, "src", 1.0f, s->on_surface));
  /* Level 1 */
  CHECK_RC(draw_icon(c, 65.0f, 65.0f, ICON_ARROW_DOWN, 14.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_icon(c, 85.0f, 65.0f, ICON_FOLDER, 16.0f, s->primary));
  CHECK_RC(draw_text(c, 105.0f, 57.0f, "material3", 1.0f, s->on_surface));
  /* Level 2 Leaves */
  CHECK_RC(
      draw_text(c, 125.0f, 95.0f, "md3_button.c", 0.9f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 125.0f, 125.0f, "md3_datepicker.c", 0.9f,
                     s->on_surface_variant));
  CHECK_RC(
      draw_text(c, 125.0f, 155.0f, "md3_card.c", 0.9f, s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "tree.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. transfer_list.png */
  CHECK_RC(canvas_create(380, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Left Box */
  CHECK_RC(draw_rounded_rect_stroke(c, 20.0f, 20.0f, 140.0f, 140.0f, 8.0f, 1.0f,
                                    s->outline_variant));
  CHECK_RC(draw_text(c, 35.0f, 35.0f, "Available", 0.9f, s->primary));
  CHECK_RC(draw_line(c, 20.0f, 55.0f, 160.0f, 55.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 35.0f, 70.0f, "Item 1", 0.85f, s->on_surface));
  CHECK_RC(draw_text(c, 35.0f, 95.0f, "Item 2", 0.85f, s->on_surface));
  /* Center Transfer buttons */
  CHECK_RC(draw_circle(c, 190.0f, 70.0f, 16.0f, s->surface_container_high));
  CHECK_RC(draw_icon(c, 190.0f, 70.0f, ICON_ARROW_RIGHT, 14.0f, s->on_surface));
  CHECK_RC(draw_circle(c, 190.0f, 110.0f, 16.0f, s->surface_container_high));
  CHECK_RC(
      draw_icon(c, 190.0f, 110.0f, ICON_ARROW_LEFT, 14.0f, s->outline_variant));
  /* Right Box */
  CHECK_RC(draw_rounded_rect_stroke(c, 220.0f, 20.0f, 140.0f, 140.0f, 8.0f,
                                    1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 235.0f, 35.0f, "Selected", 0.9f, s->primary));
  CHECK_RC(
      draw_line(c, 220.0f, 55.0f, 360.0f, 55.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 235.0f, 70.0f, "Item 3", 0.85f, s->on_surface));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "transfer_list.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Media & Workspace                                                         */
/* ========================================================================= */

ui_error_t render_all_media_and_workspace(const struct md3_color_scheme *s,
                                          const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. chat_bubble.png */
  CHECK_RC(canvas_create(340, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Incoming Bubble */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 200.0f, 50.0f, 16.0f,
                             s->surface_container_high));
  CHECK_RC(draw_text(c, 35.0f, 32.0f, "Hi! How is the M3 design?", 0.9f,
                     s->on_surface));
  CHECK_RC(draw_text(c, 175.0f, 50.0f, "10:14", 0.7f, s->on_surface_variant));
  /* Outgoing Bubble */
  CHECK_RC(draw_rounded_rect(c, 120.0f, 90.0f, 200.0f, 50.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(draw_text(c, 135.0f, 102.0f, "It looks truly pristine!", 0.9f,
                     s->on_primary_container));
  CHECK_RC(
      draw_text(c, 275.0f, 120.0f, "10:15", 0.7f, s->on_primary_container));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "chat_bubble.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. timeline.png */
  CHECK_RC(canvas_create(320, 200, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Vertical line */
  CHECK_RC(draw_line(c, 40.0f, 25.0f, 40.0f, 175.0f, 2.0f, s->outline_variant));
  /* Node 1 */
  CHECK_RC(draw_circle(c, 40.0f, 40.0f, 10.0f, s->primary));
  CHECK_RC(draw_text(c, 65.0f, 32.0f, "Project Kickoff", 1.0f, s->on_surface));
  CHECK_RC(
      draw_text(c, 65.0f, 48.0f, "September 1", 0.8f, s->on_surface_variant));
  /* Node 2 */
  CHECK_RC(draw_circle(c, 40.0f, 100.0f, 10.0f, s->primary));
  CHECK_RC(
      draw_text(c, 65.0f, 92.0f, "M3 Component Beta", 1.0f, s->on_surface));
  CHECK_RC(
      draw_text(c, 65.0f, 108.0f, "September 15", 0.8f, s->on_surface_variant));
  /* Node 3 */
  CHECK_RC(draw_circle(c, 40.0f, 160.0f, 10.0f, s->secondary_container));
  CHECK_RC(
      draw_text(c, 65.0f, 152.0f, "Production Release", 1.0f, s->on_surface));
  CHECK_RC(
      draw_text(c, 65.0f, 168.0f, "October 1", 0.8f, s->on_surface_variant));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "timeline.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. file_uploader.png */
  CHECK_RC(canvas_create(340, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 20.0f, 20.0f, 300.0f, 140.0f, 12.0f,
                                    1.5f, s->primary));
  CHECK_RC(draw_icon(c, 170.0f, 60.0f, ICON_CLOUD_UPLOAD, 36.0f, s->primary));
  CHECK_RC(draw_text_centered(c, 170.0f, 95.0f, "Drag & drop files here", 1.0f,
                              s->on_surface));
  CHECK_RC(
      draw_btn_filled_tonal(c, 120.0f, 115.0f, 100.0f, 32.0f, "Browse", s));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "file_uploader.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. rich_text_editor.png */
  CHECK_RC(canvas_create(380, 180, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect_stroke(c, 15.0f, 15.0f, 350.0f, 150.0f, 12.0f,
                                    1.0f, s->outline_variant));
  /* Toolbar */
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 350.0f, 40.0f, 12.0f,
                             s->surface_container));
  CHECK_RC(draw_text(c, 35.0f, 27.0f, "B", 1.2f, s->on_surface));
  CHECK_RC(draw_text(c, 65.0f, 27.0f, "I", 1.2f, s->on_surface));
  CHECK_RC(draw_text(c, 95.0f, 27.0f, "U", 1.2f, s->on_surface));
  CHECK_RC(
      draw_line(c, 120.0f, 20.0f, 120.0f, 50.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 135.0f, 27.0f, "H1", 1.0f, s->on_surface));
  CHECK_RC(draw_text(c, 170.0f, 27.0f, "H2", 1.0f, s->on_surface));
  CHECK_RC(draw_line(c, 15.0f, 55.0f, 365.0f, 55.0f, 1.0f, s->outline_variant));
  /* Document Content */
  CHECK_RC(draw_text(c, 30.0f, 75.0f, "Material 3 Component Specifications",
                     1.0f, s->on_surface));
  CHECK_RC(draw_text(c, 30.0f, 100.0f,
                     "Rich text formatting support with ease.", 0.85f,
                     s->on_surface_variant));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "rich_text_editor.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 5. video_player.png */
  CHECK_RC(canvas_create(360, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Video canvas */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 20.0f, 320.0f, 180.0f, 16.0f,
                             UI_COLOR_ARGB(255, 20, 20, 25)));
  CHECK_RC(
      draw_circle(c, 180.0f, 100.0f, 28.0f, UI_COLOR_ARGB(200, 255, 255, 255)));
  CHECK_RC(draw_icon(c, 182.0f, 100.0f, ICON_PLAY, 22.0f,
                     UI_COLOR_ARGB(255, 30, 30, 35)));
  /* Control bar */
  CHECK_RC(draw_rounded_rect(c, 20.0f, 160.0f, 320.0f, 40.0f, 16.0f,
                             UI_COLOR_ARGB(220, 30, 30, 35)));
  CHECK_RC(draw_icon(c, 40.0f, 180.0f, ICON_PAUSE, 16.0f,
                     UI_COLOR_ARGB(255, 255, 255, 255)));
  CHECK_RC(draw_rounded_rect(c, 65.0f, 178.0f, 180.0f, 4.0f, 2.0f,
                             UI_COLOR_ARGB(120, 255, 255, 255)));
  CHECK_RC(draw_rounded_rect(c, 65.0f, 178.0f, 90.0f, 4.0f, 2.0f, s->primary));
  CHECK_RC(draw_circle(c, 155.0f, 180.0f, 6.0f, s->primary));
  CHECK_RC(draw_text(c, 255.0f, 174.0f, "02:14 / 04:30", 0.65f,
                     UI_COLOR_ARGB(255, 255, 255, 255)));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "video_player.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 6. dockable_layout.png */
  CHECK_RC(canvas_create(380, 220, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Window Frame */
  CHECK_RC(draw_rounded_rect_stroke(c, 15.0f, 15.0f, 350.0f, 190.0f, 12.0f,
                                    1.0f, s->outline_variant));
  /* Top App Header */
  CHECK_RC(draw_rounded_rect(c, 15.0f, 15.0f, 350.0f, 32.0f, 12.0f,
                             s->surface_container));
  CHECK_RC(draw_text(c, 30.0f, 24.0f, "Workspace - Project Explorer", 0.85f,
                     s->on_surface));
  /* Left Sidebar Pane */
  CHECK_RC(draw_rounded_rect(c, 16.0f, 48.0f, 100.0f, 156.0f, 0.0f,
                             s->surface_container_low));
  CHECK_RC(draw_text(c, 25.0f, 60.0f, "Files", 0.8f, s->primary));
  CHECK_RC(
      draw_line(c, 116.0f, 48.0f, 116.0f, 204.0f, 1.0f, s->outline_variant));
  /* Main Editor Pane */
  CHECK_RC(draw_text(c, 130.0f, 60.0f, "main.c", 0.85f, s->on_surface));
  CHECK_RC(
      draw_line(c, 116.0f, 140.0f, 364.0f, 140.0f, 1.0f, s->outline_variant));
  /* Bottom Terminal Pane */
  CHECK_RC(
      draw_text(c, 130.0f, 150.0f, "Terminal", 0.8f, s->on_surface_variant));
  CHECK_RC(draw_text(c, 130.0f, 170.0f, "$ ./screenshot_material3", 0.75f,
                     s->primary));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "dockable_layout.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Progress & Expressive Shapes                                              */
/* ========================================================================= */

ui_error_t render_all_progress_and_shapes(const struct md3_color_scheme *s,
                                          const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int i;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  /* 1. progress_linear.png */
  CHECK_RC(canvas_create(320, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 36.0f, 260.0f, 8.0f, 4.0f,
                             s->secondary_container));
  CHECK_RC(draw_rounded_rect(c, 30.0f, 36.0f, 175.0f, 8.0f, 4.0f, s->primary));
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "progress_linear.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 2. progress_circular.png */
  CHECK_RC(canvas_create(140, 140, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  CHECK_RC(
      draw_circle_stroke(c, 70.0f, 70.0f, 40.0f, 6.0f, s->secondary_container));
  /* Arc segment */
  for (i = 0; i < 20; ++i) {
    float angle = -1.5707963f + (float)i * 0.22f;
    float px = 70.0f + (float)cos((double)angle) * 40.0f;
    float py = 70.0f + (float)sin((double)angle) * 40.0f;
    CHECK_RC(draw_circle(c, px, py, 3.0f, s->primary));
  }
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "progress_circular.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 3. loading_indicator.png */
  CHECK_RC(canvas_create(160, 80, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  for (i = 0; i < 3; ++i) {
    float cx = 50.0f + (float)i * 30.0f;
    float cy = 40.0f - (i == 1 ? 6.0f : 0.0f);
    CHECK_RC(draw_circle(c, cx, cy, 7.0f,
                         (i == 1) ? s->primary : s->primary_container));
  }
  CHECK_RC(
      make_path(path, sizeof(path), opts->output_dir, "loading_indicator.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

  /* 4. shape_morph.png (Expressive shapes) */
  CHECK_RC(canvas_create(440, 140, &c));
  CHECK_RC(canvas_clear(c, s->surface));
  /* Shape 1: Circle */
  CHECK_RC(draw_circle(c, 60.0f, 70.0f, 40.0f, s->primary_container));
  /* Shape 2: Rounded Rect */
  CHECK_RC(draw_rounded_rect(c, 130.0f, 30.0f, 80.0f, 80.0f, 24.0f,
                             s->secondary_container));
  /* Shape 3: 8-point Star / Flower */
  for (i = 0; i < 8; ++i) {
    float angle = (float)i * (3.14159265f / 4.0f);
    float px = 280.0f + (float)cos((double)angle) * 20.0f;
    float py = 70.0f + (float)sin((double)angle) * 20.0f;
    CHECK_RC(draw_circle(c, px, py, 24.0f, s->tertiary_container));
  }
  CHECK_RC(draw_circle(c, 280.0f, 70.0f, 22.0f, s->tertiary));

  /* Shape 4: Pill */
  CHECK_RC(draw_rounded_rect(c, 350.0f, 45.0f, 75.0f, 50.0f, 25.0f,
                             s->surface_container_highest));
  CHECK_RC(make_path(path, sizeof(path), opts->output_dir, "shape_morph.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}

/* ========================================================================= */
/* Catalog Overview Hero Showcase                                            */
/* ========================================================================= */

ui_error_t render_catalog_overview(const struct md3_color_scheme *s,
                                   const struct render_options *opts) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  if (!s || !opts || !opts->output_dir)
    return UI_ERROR_INVALID_ARGUMENT;

  CHECK_RC(canvas_create(960, 680, &c));
  CHECK_RC(canvas_clear(c, s->surface));

  /* Hero Header */
  CHECK_RC(draw_text(c, 40.0f, 30.0f, "Material 3 Component System", 1.8f,
                     s->on_surface));
  CHECK_RC(
      draw_text(c, 40.0f, 65.0f,
                "C-Multiplatform Native & Cross-Platform UI Component Gallery",
                1.0f, s->on_surface_variant));
  CHECK_RC(draw_line(c, 40.0f, 90.0f, 920.0f, 90.0f, 1.0f, s->outline_variant));

  /* Section 1: Buttons */
  CHECK_RC(draw_text(c, 40.0f, 110.0f, "Buttons & Actions", 1.1f, s->primary));
  CHECK_RC(draw_btn_elevated(c, 40.0f, 135.0f, 110.0f, 40.0f, "Elevated", s));
  CHECK_RC(draw_btn_filled(c, 160.0f, 135.0f, 110.0f, 40.0f, "Filled", s));
  CHECK_RC(draw_btn_filled_tonal(c, 280.0f, 135.0f, 110.0f, 40.0f, "Tonal", s));
  CHECK_RC(draw_btn_outlined(c, 400.0f, 135.0f, 110.0f, 40.0f, "Outlined", s));

  /* FAB */
  CHECK_RC(draw_shadow(c, 525.0f, 131.0f, 48.0f, 48.0f, 16.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 525.0f, 131.0f, 48.0f, 48.0f, 16.0f,
                             s->primary_container));
  CHECK_RC(
      draw_icon(c, 549.0f, 155.0f, ICON_ADD, 22.0f, s->on_primary_container));

  /* Section 2: Cards & Surfaces */
  CHECK_RC(draw_text(c, 620.0f, 110.0f, "Card Component", 1.1f, s->primary));
  CHECK_RC(draw_shadow(c, 620.0f, 135.0f, 300.0f, 180.0f, 16.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 620.0f, 135.0f, 300.0f, 180.0f, 16.0f,
                             s->surface_container_low));
  CHECK_RC(draw_text(c, 640.0f, 155.0f, "Elevated Card", 1.2f, s->on_surface));
  CHECK_RC(draw_text(c, 640.0f, 180.0f, "Material 3 design token styling",
                     0.85f, s->on_surface_variant));
  CHECK_RC(draw_btn_filled(c, 800.0f, 260.0f, 100.0f, 36.0f, "Action", s));

  /* Section 3: Pickers (Datepicker mini) */
  CHECK_RC(
      draw_text(c, 40.0f, 205.0f, "Datepicker & Calendar", 1.1f, s->primary));
  CHECK_RC(draw_shadow(c, 40.0f, 230.0f, 250.0f, 220.0f, 20.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 40.0f, 230.0f, 250.0f, 220.0f, 20.0f,
                             s->surface_container_high));
  CHECK_RC(draw_text(c, 55.0f, 245.0f, "Wed, Sep 30", 1.2f, s->on_surface));
  CHECK_RC(
      draw_line(c, 40.0f, 275.0f, 290.0f, 275.0f, 1.0f, s->outline_variant));
  CHECK_RC(draw_text(c, 55.0f, 288.0f, "September 2026", 0.9f, s->on_surface));
  /* Mini day grid */
  {
    int r_idx, c_idx, d = 1;
    for (r_idx = 0; r_idx < 3; ++r_idx) {
      for (c_idx = 0; c_idx < 7; ++c_idx) {
        char buf[16];
        float cx = 60.0f + (float)c_idx * 30.0f;
        float cy = 325.0f + (float)r_idx * 28.0f;
#if defined(_MSC_VER)
        sprintf_s(buf, sizeof(buf), "%d", d);
#else
        sprintf(buf, "%d", d);
#endif
        if (d == 15) {
          CHECK_RC(draw_circle(c, cx, cy, 12.0f, s->primary));
          CHECK_RC(
              draw_text_centered(c, cx, cy - 6.0f, buf, 0.8f, s->on_primary));
        } else {
          CHECK_RC(
              draw_text_centered(c, cx, cy - 6.0f, buf, 0.8f, s->on_surface));
        }
        d++;
      }
    }
  }

  /* Section 4: Selection Controls */
  CHECK_RC(
      draw_text(c, 320.0f, 205.0f, "Selection Controls", 1.1f, s->primary));
  /* Switch */
  CHECK_RC(
      draw_rounded_rect(c, 320.0f, 235.0f, 52.0f, 32.0f, 16.0f, s->primary));
  CHECK_RC(draw_circle(c, 356.0f, 251.0f, 12.0f, s->on_primary));
  CHECK_RC(draw_icon(c, 356.0f, 251.0f, ICON_CHECK, 12.0f, s->primary));
  CHECK_RC(draw_text(c, 385.0f, 243.0f, "Switch ON", 0.9f, s->on_surface));

  /* Checkbox */
  CHECK_RC(
      draw_rounded_rect(c, 320.0f, 280.0f, 20.0f, 20.0f, 2.0f, s->primary));
  CHECK_RC(draw_icon(c, 330.0f, 290.0f, ICON_CHECK, 14.0f, s->on_primary));
  CHECK_RC(draw_text(c, 350.0f, 282.0f, "Checkbox", 0.9f, s->on_surface));

  /* Radio */
  CHECK_RC(draw_circle_stroke(c, 330.0f, 325.0f, 10.0f, 2.0f, s->primary));
  CHECK_RC(draw_circle(c, 330.0f, 325.0f, 5.0f, s->primary));
  CHECK_RC(draw_text(c, 350.0f, 318.0f, "Radio selected", 0.9f, s->on_surface));

  /* Slider */
  CHECK_RC(draw_rounded_rect(c, 320.0f, 365.0f, 250.0f, 16.0f, 8.0f,
                             s->secondary_container));
  CHECK_RC(
      draw_rounded_rect(c, 320.0f, 365.0f, 150.0f, 16.0f, 8.0f, s->primary));
  CHECK_RC(draw_rounded_rect(c, 468.0f, 351.0f, 4.0f, 44.0f, 2.0f, s->primary));

  /* Section 5: Dialog (Mini) */
  CHECK_RC(draw_text(c, 620.0f, 340.0f, "Modal Dialog", 1.1f, s->primary));
  CHECK_RC(draw_shadow(c, 620.0f, 365.0f, 300.0f, 150.0f, 24.0f, 3));
  CHECK_RC(draw_rounded_rect(c, 620.0f, 365.0f, 300.0f, 150.0f, 24.0f,
                             s->surface_container_high));
  CHECK_RC(draw_icon(c, 770.0f, 395.0f, ICON_INFO, 24.0f, s->secondary));
  CHECK_RC(draw_text_centered(c, 770.0f, 420.0f, "Confirm changes?", 1.1f,
                              s->on_surface));
  CHECK_RC(draw_btn_text(c, 710.0f, 465.0f, 60.0f, 32.0f, "Cancel", s));
  CHECK_RC(draw_btn_filled(c, 785.0f, 465.0f, 75.0f, 32.0f, "Apply", s));

  /* Section 6: Navigation Bar Bottom Banner */
  CHECK_RC(draw_shadow(c, 40.0f, 550.0f, 880.0f, 80.0f, 16.0f, 2));
  CHECK_RC(draw_rounded_rect(c, 40.0f, 550.0f, 880.0f, 80.0f, 16.0f,
                             s->surface_container));
  /* Nav 1 Active */
  CHECK_RC(draw_rounded_rect(c, 90.0f, 565.0f, 70.0f, 32.0f, 16.0f,
                             s->secondary_container));
  CHECK_RC(draw_icon(c, 125.0f, 581.0f, ICON_HOME, 20.0f,
                     s->on_secondary_container));
  CHECK_RC(draw_text_centered(c, 125.0f, 604.0f, "Home", 0.8f, s->on_surface));
  /* Nav 2 */
  CHECK_RC(
      draw_icon(c, 320.0f, 581.0f, ICON_SEARCH, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 320.0f, 604.0f, "Search", 0.8f,
                              s->on_surface_variant));
  /* Nav 3 */
  CHECK_RC(
      draw_icon(c, 520.0f, 581.0f, ICON_BELL, 20.0f, s->on_surface_variant));
  CHECK_RC(draw_circle(c, 530.0f, 573.0f, 4.0f, s->error));
  CHECK_RC(draw_text_centered(c, 520.0f, 604.0f, "Alerts", 0.8f,
                              s->on_surface_variant));
  /* Nav 4 */
  CHECK_RC(draw_icon(c, 720.0f, 581.0f, ICON_SETTINGS, 20.0f,
                     s->on_surface_variant));
  CHECK_RC(draw_text_centered(c, 720.0f, 604.0f, "Settings", 0.8f,
                              s->on_surface_variant));

  CHECK_RC(make_path(path, sizeof(path), opts->output_dir,
                     "material3_catalog_overview.png"));
  CHECK_RC(save_canvas_png(c, path));
  DESTROY_CANVAS(c);

cleanup:
  if (c) {
    rc = ui_error_coalesce_destroy(rc, canvas_destroy(c));
  }
  return rc;
}
