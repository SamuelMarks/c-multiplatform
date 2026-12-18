/**
 * @file ds_fluent2_surfaces.c
 * @brief Microsoft Fluent 2 surface, dialog, data, navigation, and catalog
 * overview screenshot renderers.
 */

/* clang-format off */
#include "ds_fluent2_internal.h"
#include <math.h>
#include <stddef.h>
/* clang-format on */

ui_error_t
ds_fluent2_render_nav_surfaces(const struct design_system_options *opts,
                               const struct fluent2_palette *p) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int i;

  if (!opts || !opts->output_dir || !p) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* 9. card_acrylic.png */
  rc = canvas_create(320, 180, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 20.0f, 20.0f, 280.0f, 140.0f, 8.0f, 2);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 20.0f, 20.0f, 280.0f, 140.0f, 8.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 20.0f, 20.0f, 280.0f, 140.0f, 8.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 35.0f, 38.0f, "Fluent 2 Surface Card", 1.15f,
                 p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 35.0f, 62.0f, "Acrylic translucent material layer.", 0.85f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 180.0f, 110.0f, 100.0f, 32.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 230.0f, 118.0f, "Explore", 0.95f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "card_acrylic.png");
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

  /* 10. flyout_dialog.png */
  rc = canvas_create(320, 180, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 20.0f, 15.0f, 280.0f, 150.0f, 8.0f, 3);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 20.0f, 15.0f, 280.0f, 150.0f, 8.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 20.0f, 15.0f, 280.0f, 150.0f, 8.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 35.0f, 32.0f, "Save Changes?", 1.2f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 35.0f, 58.0f, "Do you want to save modifications", 0.85f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 35.0f, 75.0f, "to your workspace project?", 0.85f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 90.0f, 115.0f, 80.0f, 32.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 90.0f, 115.0f, 80.0f, 32.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 130.0f, 123.0f, "Don't Save", 0.85f,
                          p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 180.0f, 115.0f, 100.0f, 32.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 230.0f, 123.0f, "Save", 0.95f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "flyout_dialog.png");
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

  /* 11. info_bar.png */
  rc = canvas_create(360, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 15.0f, 15.0f, 330.0f, 50.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 15.0f, 15.0f, 330.0f, 50.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 15.0f, 15.0f, 4.0f, 50.0f, 2.0f, p->status_success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 35.0f, 40.0f, ICON_CHECK, 16.0f, p->status_success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 27.0f, "Update Available", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 45.0f, "A newer package build was found.", 0.8f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 325.0f, 40.0f, ICON_CLOSE, 14.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "info_bar.png");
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

  /* 12. datagrid.png */
  rc = canvas_create(400, 180, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 15.0f, 15.0f, 370.0f, 150.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 15.0f, 15.0f, 370.0f, 150.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 30.0f, 26.0f, "Name", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 80.0f, 33.0f, ICON_ARROW_DOWN, 10.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 150.0f, 26.0f, "Modified", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 290.0f, 26.0f, "Size", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 15.0f, 48.0f, 385.0f, 48.0f, 1.0f, p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 35.0f, 65.0f, ICON_FOLDER, 14.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 58.0f, "Documents", 0.9f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 150.0f, 58.0f, "Sep 28, 2026", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 290.0f, 58.0f, "24 MB", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 15.0f, 85.0f, 385.0f, 85.0f, 1.0f, p->neutral_subtle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 16.0f, 86.0f, 368.0f, 36.0f, 0.0f,
                         p->neutral_subtle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 16.0f, 94.0f, 3.0f, 20.0f, 1.5f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 35.0f, 104.0f, ICON_EDIT, 14.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 97.0f, "report.docx", 0.9f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 150.0f, 97.0f, "Sep 29, 2026", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 290.0f, 97.0f, "1.2 MB", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 15.0f, 124.0f, 385.0f, 124.0f, 1.0f, p->neutral_subtle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 35.0f, 143.0f, ICON_STAR, 14.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 136.0f, "notes.txt", 0.9f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 150.0f, 136.0f, "Sep 30, 2026", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 290.0f, 136.0f, "15 KB", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "datagrid.png");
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

  /* 13. tab_list.png */
  rc = canvas_create(340, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 60.0f, 30.0f, "Home", 1.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 35.0f, 54.0f, 50.0f, 3.0f, 1.5f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 160.0f, 30.0f, "Files", 1.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_text_centered(c, 260.0f, 30.0f, "Activity", 1.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 20.0f, 57.0f, 320.0f, 57.0f, 1.0f, p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "tab_list.png");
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

  /* 14. progress_ring.png */
  rc = canvas_create(140, 140, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle_stroke(c, 70.0f, 70.0f, 36.0f, 4.0f, p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  for (i = 0; i < 16; ++i) {
    float a = -1.5707963f + (float)i * 0.28f;
    float px = 70.0f + (float)cos((double)a) * 36.0f;
    float py = 70.0f + (float)sin((double)a) * 36.0f;
    rc = draw_circle(c, px, py, 2.5f, p->brand);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }
  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "progress_ring.png");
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

  /* 15. fluent2_catalog_overview.png */
  rc = canvas_create(960, 640, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 40.0f, 30.0f, "Microsoft Fluent 2 Design System", 1.8f,
                 p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 40.0f, 65.0f,
                 "Cross-Platform Fluent 2 UI Controls & Design Tokens", 1.0f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 40.0f, 90.0f, 920.0f, 90.0f, 1.0f, p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 40.0f, 110.0f, "Button Hierarchy", 1.1f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 40.0f, 135.0f, 110.0f, 36.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 95.0f, 145.0f, "Primary", 0.95f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 160.0f, 135.0f, 110.0f, 36.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 160.0f, 135.0f, 110.0f, 36.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_text_centered(c, 215.0f, 145.0f, "Standard", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 280.0f, 135.0f, 140.0f, 36.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 295.0f, 145.0f, "Split Button", 0.95f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 390.0f, 139.0f, 390.0f, 167.0f, 1.0f,
                 UI_COLOR_ARGB(120, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 405.0f, 153.0f, ICON_ARROW_DOWN, 12.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_rounded_rect(c, 440.0f, 143.0f, 20.0f, 20.0f, 3.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 450.0f, 153.0f, ICON_CHECK, 12.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 470.0f, 146.0f, "Checkbox", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 560.0f, 142.0f, 44.0f, 22.0f, 11.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 592.0f, 153.0f, 8.0f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 615.0f, 146.0f, "Switch", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 40.0f, 205.0f, "Acrylic Surface Card", 1.1f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 40.0f, 230.0f, 260.0f, 150.0f, 8.0f, 2);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 40.0f, 230.0f, 260.0f, 150.0f, 8.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 40.0f, 230.0f, 260.0f, 150.0f, 8.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 250.0f, "Fluent Card Headline", 1.1f,
                 p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 55.0f, 275.0f, "Translucent depth texture.", 0.85f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 160.0f, 330.0f, 120.0f, 32.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 220.0f, 338.0f, "Action CTA", 0.9f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 340.0f, 205.0f, "Flyout / Dialog", 1.1f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 340.0f, 230.0f, 280.0f, 150.0f, 8.0f, 3);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 340.0f, 230.0f, 280.0f, 150.0f, 8.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 340.0f, 230.0f, 280.0f, 150.0f, 8.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 360.0f, 250.0f, "Publish Workflow?", 1.1f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 360.0f, 275.0f, "Deploy updates to production.", 0.85f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 430.0f, 330.0f, 80.0f, 32.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 430.0f, 330.0f, 80.0f, 32.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 470.0f, 338.0f, "Cancel", 0.85f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 520.0f, 330.0f, 85.0f, 32.0f, 4.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 562.0f, 338.0f, "Publish", 0.85f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 660.0f, 205.0f, "DataGrid Hierarchy", 1.1f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 660.0f, 230.0f, 260.0f, 150.0f, 4.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 660.0f, 230.0f, 260.0f, 150.0f, 4.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 675.0f, 245.0f, "Resource", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 840.0f, 245.0f, "State", 0.85f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 660.0f, 265.0f, 920.0f, 265.0f, 1.0f, p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 675.0f, 280.0f, "AppService", 0.9f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 840.0f, 280.0f, "Running", 0.85f, p->status_success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 660.0f, 305.0f, 920.0f, 305.0f, 1.0f, p->neutral_subtle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 661.0f, 306.0f, 258.0f, 30.0f, 0.0f,
                         p->neutral_subtle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 661.0f, 311.0f, 3.0f, 20.0f, 1.5f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 675.0f, 318.0f, "Database", 0.9f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 840.0f, 318.0f, "Active", 0.85f, p->status_success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_rounded_rect(c, 40.0f, 520.0f, 880.0f, 70.0f, 8.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 40.0f, 520.0f, 880.0f, 70.0f, 8.0f, 1.0f,
                                p->stroke);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 150.0f, 545.0f, "Overview", 1.0f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 115.0f, 570.0f, 70.0f, 3.0f, 1.5f, p->brand);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 370.0f, 545.0f, "Diagnostics", 1.0f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 590.0f, 545.0f, "Settings", 1.0f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 810.0f, 545.0f, "Documentation", 1.0f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ds_fluent2_make_path(path, sizeof(path), opts->output_dir,
                            "fluent2_catalog_overview.png");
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

/**
 * @brief Renders all Fluent 2 component screenshots to the output directory.
 *
 * @param opts Design system rendering options.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t fluent2_render_all(const struct design_system_options *opts) {
  struct fluent2_palette p;
  ui_error_t rc;

  if (!opts || !opts->output_dir) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ds_fluent2_init_palette(opts->is_dark, &p);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ds_fluent2_render_controls(opts, &p);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ds_fluent2_render_nav_surfaces(opts, &p);
}

/** @brief Built-in Fluent 2 screenshot driver descriptor. */
const struct design_system_driver g_driver_fluent2 = {
    "fluent2", "Fluent 2 (Microsoft)",
    "Microsoft Fluent 2 design language with 4px control radius, acrylic "
    "elevation, and brand palettes",
    fluent2_render_all};
