/**
 * @file ds_cupertino_surfaces.c
 * @brief Cupertino (Apple iOS / macOS HIG) navigation, modal surface, list,
 * and catalog overview screenshot renderers.
 */

/* clang-format off */
#include "ds_cupertino_internal.h"
#include <stddef.h>
/* clang-format on */

ui_error_t
ds_cupertino_render_nav_surfaces(const struct design_system_options *opts,
                                 const struct cupertino_palette *p) {
  char path[512];
  struct canvas *c = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!opts || !opts->output_dir || !p) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* 10. alert_dialog.png */
  rc = canvas_create(300, 200, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 15.0f, 15.0f, 270.0f, 170.0f, 14.0f, 3);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 15.0f, 15.0f, 270.0f, 170.0f, 14.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 150.0f, 35.0f, "Delete Photo?", 1.15f,
                          p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 150.0f, 62.0f, "This photo will be deleted", 0.8f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_text_centered(c, 150.0f, 78.0f, "from iCloud Photos on all devices.",
                         0.8f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 15.0f, 120.0f, 285.0f, 120.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 150.0f, 120.0f, 150.0f, 185.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 82.0f, 145.0f, "Cancel", 1.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 217.0f, 145.0f, "Delete", 1.0f, p->system_red);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "alert_dialog.png");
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

  /* 11. action_sheet.png */
  rc = canvas_create(320, 220, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 20.0f, 15.0f, 280.0f, 130.0f, 14.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 160.0f, 28.0f, "Choose Destination", 0.85f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 20.0f, 50.0f, 300.0f, 50.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 160.0f, 65.0f, "Save to Files", 1.05f,
                          p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 20.0f, 95.0f, 300.0f, 95.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 160.0f, 110.0f, "Remove Item", 1.05f,
                          p->system_red);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 20.0f, 155.0f, 280.0f, 50.0f, 14.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 160.0f, 172.0f, "Cancel", 1.1f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "action_sheet.png");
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

  /* 12. navigation_bar.png */
  rc = canvas_create(360, 110, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 0.0f, 0.0f, 360.0f, 110.0f, 0.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 30.0f, 30.0f, ICON_ARROW_LEFT, 16.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 45.0f, 22.0f, "Settings", 1.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 300.0f, 22.0f, "Edit", 1.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 25.0f, 65.0f, "General", 1.7f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 0.0f, 109.0f, 360.0f, 109.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "navigation_bar.png");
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

  /* 13. tab_bar.png */
  rc = canvas_create(360, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 0.0f, 0.0f, 360.0f, 80.0f, 0.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 0.0f, 0.0f, 360.0f, 0.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 45.0f, 26.0f, ICON_HOME, 20.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 45.0f, 48.0f, "Today", 0.75f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 135.0f, 26.0f, ICON_STAR, 20.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 135.0f, 48.0f, "Games", 0.75f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 225.0f, 26.0f, ICON_FOLDER, 20.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 225.0f, 48.0f, "Apps", 0.75f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 315.0f, 26.0f, ICON_SEARCH, 20.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 315.0f, 48.0f, "Search", 0.75f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "tab_bar.png");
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

  /* 14. grouped_list.png */
  rc = canvas_create(340, 200, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 30.0f, 15.0f, "ACCOUNT", 0.75f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 20.0f, 30.0f, 300.0f, 140.0f, 12.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 32.0f, 42.0f, 28.0f, 28.0f, 6.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 46.0f, 56.0f, ICON_PERSON, 16.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_text(c, 70.0f, 48.0f, "Profile Information", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 295.0f, 56.0f, ICON_ARROW_RIGHT, 12.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 70.0f, 76.0f, 320.0f, 76.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 32.0f, 86.0f, 28.0f, 28.0f, 6.0f, p->system_green);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 46.0f, 100.0f, ICON_SETTINGS, 16.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 70.0f, 92.0f, "Security & Privacy", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 295.0f, 100.0f, ICON_ARROW_RIGHT, 12.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 70.0f, 120.0f, 320.0f, 120.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_rounded_rect(c, 32.0f, 130.0f, 28.0f, 28.0f, 6.0f, p->system_orange);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 46.0f, 144.0f, ICON_BELL, 16.0f,
                 UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 70.0f, 136.0f, "Notifications", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 295.0f, 144.0f, ICON_ARROW_RIGHT, 12.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "grouped_list.png");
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

  /* 15. search_bar.png */
  rc = canvas_create(340, 80, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 20.0f, 22.0f, 240.0f, 36.0f, 10.0f,
                         p->fill_tertiary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 38.0f, 40.0f, ICON_SEARCH, 16.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_text(c, 56.0f, 32.0f, "Search apps, files", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 270.0f, 32.0f, "Cancel", 0.95f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "search_bar.png");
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

  /* 16. cupertino_catalog_overview.png */
  rc = canvas_create(960, 640, &c);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = canvas_clear(c, p->background);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 40.0f, 30.0f, "Cupertino Design System", 1.8f,
                 p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 40.0f, 65.0f,
                 "Apple Human Interface Guidelines (HIG) Component Suite", 1.0f,
                 p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 40.0f, 90.0f, 920.0f, 90.0f, 1.0f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 40.0f, 110.0f, "Controls & Buttons", 1.1f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc =
      draw_rounded_rect(c, 40.0f, 135.0f, 110.0f, 40.0f, 12.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 95.0f, 147.0f, "Filled", 1.0f,
                          UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 165.0f, 135.0f, 110.0f, 40.0f, 12.0f,
                         UI_COLOR_ARGB(40, 0, 122, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 220.0f, 147.0f, "Tinted", 1.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect_stroke(c, 290.0f, 135.0f, 110.0f, 40.0f, 12.0f, 1.5f,
                                p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 345.0f, 147.0f, "Bordered", 1.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_rounded_rect(c, 420.0f, 137.0f, 210.0f, 36.0f, 9.0f,
                         p->fill_tertiary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 422.0f, 139.0f, 68.0f, 32.0f, 7.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 456.0f, 147.0f, "Day", 0.9f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 525.0f, 147.0f, "Week", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 595.0f, 147.0f, "Month", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_rounded_rect(c, 660.0f, 140.0f, 51.0f, 31.0f, 15.5f,
                         p->system_green);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_circle(c, 695.5f, 155.5f, 13.5f, UI_COLOR_ARGB(255, 255, 255, 255));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 40.0f, 205.0f, "Modal Alert & Pickers", 1.1f,
                 p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_shadow(c, 40.0f, 230.0f, 260.0f, 150.0f, 14.0f, 2);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 40.0f, 230.0f, 260.0f, 150.0f, 14.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 170.0f, 250.0f, "Allow Notifications?", 1.1f,
                          p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 170.0f, 275.0f, "Stay updated with latest alerts.",
                          0.8f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 40.0f, 315.0f, 300.0f, 315.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 170.0f, 315.0f, 170.0f, 380.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 105.0f, 338.0f, "Don't Allow", 0.95f,
                          p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 235.0f, 338.0f, "Allow", 0.95f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 340.0f, 205.0f, "Inset Grouped List", 1.1f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 340.0f, 230.0f, 290.0f, 150.0f, 12.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 360.0f, 250.0f, "Wi-Fi", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 560.0f, 250.0f, "Office", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 360.0f, 278.0f, 630.0f, 278.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 360.0f, 295.0f, "Bluetooth", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 580.0f, 295.0f, "On", 0.9f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 360.0f, 323.0f, 630.0f, 323.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text(c, 360.0f, 340.0f, "Cellular", 0.95f, p->text_primary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_text(c, 660.0f, 205.0f, "Action Sheet", 1.1f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_rounded_rect(c, 660.0f, 230.0f, 260.0f, 150.0f, 14.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 790.0f, 245.0f, "Select Action", 0.85f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 660.0f, 270.0f, 920.0f, 270.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 790.0f, 288.0f, "Open in New Tab", 1.0f,
                          p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_line(c, 660.0f, 318.0f, 920.0f, 318.0f, 0.5f, p->separator);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 790.0f, 338.0f, "Remove", 1.0f, p->system_red);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = draw_rounded_rect(c, 40.0f, 520.0f, 880.0f, 75.0f, 16.0f, p->surface);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 150.0f, 545.0f, ICON_HOME, 20.0f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 150.0f, 568.0f, "Home", 0.8f, p->system_blue);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 370.0f, 545.0f, ICON_SEARCH, 20.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 370.0f, 568.0f, "Search", 0.8f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 590.0f, 545.0f, ICON_BELL, 20.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 590.0f, 568.0f, "Notifications", 0.8f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_icon(c, 810.0f, 545.0f, ICON_SETTINGS, 20.0f, p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = draw_text_centered(c, 810.0f, 568.0f, "Settings", 0.8f,
                          p->text_secondary);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ds_cupertino_make_path(path, sizeof(path), opts->output_dir,
                              "cupertino_catalog_overview.png");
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
 * @brief Renders all Cupertino component screenshots to the output directory.
 *
 * @param opts Design system rendering options.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t
cupertino_render_all(const struct design_system_options *opts) {
  struct cupertino_palette p;
  ui_error_t rc;

  if (!opts || !opts->output_dir) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ds_cupertino_init_palette(opts->is_dark, &p);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ds_cupertino_render_controls(opts, &p);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ds_cupertino_render_nav_surfaces(opts, &p);
}

/** @brief Built-in Cupertino screenshot driver descriptor. */
const struct design_system_driver g_driver_cupertino = {
    "cupertino", "Cupertino (Apple iOS / macOS HIG)",
    "Native Apple visual fidelity, squircle curves, segmented controls, and "
    "inset tables",
    cupertino_render_all};
