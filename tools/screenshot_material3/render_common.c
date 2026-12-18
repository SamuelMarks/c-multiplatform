/**
 * @file render_common.c
 * @brief Shared path helpers and Material 3 button drawing primitives for
 * screenshot generation.
 */

/* clang-format off */
#include "components_render_internal.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

ui_error_t md3_render_make_path(char *dest, size_t dest_sz, const char *dir,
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

ui_error_t md3_draw_btn_elevated(struct canvas *c, float x, float y, float w,
                                 float h, const char *text,
                                 const struct md3_color_scheme *s) {
  ui_error_t rc;
  rc = draw_shadow(c, x, y, w, h, h * 0.5f, 1);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = draw_rounded_rect(c, x, y, w, h, h * 0.5f, s->surface_container_low);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return draw_text_centered(c, x + w * 0.5f, y + (h - 16.0f) * 0.5f, text, 1.0f,
                            s->primary);
}

ui_error_t md3_draw_btn_filled(struct canvas *c, float x, float y, float w,
                               float h, const char *text,
                               const struct md3_color_scheme *s) {
  ui_error_t rc;
  rc = draw_rounded_rect(c, x, y, w, h, h * 0.5f, s->primary);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return draw_text_centered(c, x + w * 0.5f, y + (h - 16.0f) * 0.5f, text, 1.0f,
                            s->on_primary);
}

ui_error_t md3_draw_btn_filled_tonal(struct canvas *c, float x, float y,
                                     float w, float h, const char *text,
                                     const struct md3_color_scheme *s) {
  ui_error_t rc;
  rc = draw_rounded_rect(c, x, y, w, h, h * 0.5f, s->secondary_container);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return draw_text_centered(c, x + w * 0.5f, y + (h - 16.0f) * 0.5f, text, 1.0f,
                            s->on_secondary_container);
}

ui_error_t md3_draw_btn_outlined(struct canvas *c, float x, float y, float w,
                                 float h, const char *text,
                                 const struct md3_color_scheme *s) {
  ui_error_t rc;
  rc = draw_rounded_rect_stroke(c, x, y, w, h, h * 0.5f, 1.0f, s->outline);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return draw_text_centered(c, x + w * 0.5f, y + (h - 16.0f) * 0.5f, text, 1.0f,
                            s->primary);
}

ui_error_t md3_draw_btn_text(struct canvas *c, float x, float y, float w,
                             float h, const char *text,
                             const struct md3_color_scheme *s) {
  return draw_text_centered(c, x + w * 0.5f, y + (h - 16.0f) * 0.5f, text, 1.0f,
                            s->primary);
}
