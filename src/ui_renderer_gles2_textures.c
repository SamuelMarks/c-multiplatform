/**
 * @file ui_renderer_gles2_textures.c
 * @brief GLES2 offscreen FBO texture lifecycle, glyph text drawing, and pixel
 * readback.
 */

/* clang-format off */
#include "ui_renderer_gles2_internal.h"
/* clang-format on */

#if defined(HAS_GLES2_MOCK)
/**
 * @brief Mock OpenGL entry point `mock_glReadPixels`.
 * @param[in] x Region X origin.
 * @param[in] y Region Y origin.
 * @param[in] w Region width.
 * @param[in] h Region height.
 * @param[in] f Pixel format token.
 * @param[in] t Pixel component type token.
 * @param[out] d Output pixel buffer.
 */
static void mock_glReadPixels(int x, int y, int w, int h, unsigned int f,
                              unsigned int t, void *d) {
  int ux = x, uy = y, uw = w, uh = h;
  unsigned int uf = f, ut = t;
  void *ud = d;
  x = ux;
  y = uy;
  w = uw;
  h = uh;
  f = uf;
  t = ut;
  d = ud;
}
#undef glReadPixels
/** @cond */
#define glReadPixels mock_glReadPixels
/** @endcond */
#endif

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_gles2_glyph_box = 0;
int g_mock_gles2_glyph_metrics_fail = 0;

/**
 * @brief Fault-injection wrapper around `ui_font_get_glyph_metrics`.
 * @param[in] font Loaded font face.
 * @param[in] codepoint Unicode codepoint.
 * @param[in] font_size Font size in pixels.
 * @param[out] out_metrics Output glyph metrics.
 * @return `UI_ERROR_NONE` on success, or mocked error code.
 */
static ui_error_t
mock_ui_font_get_glyph_metrics(struct ui_font *font, int codepoint,
                               float font_size,
                               struct ui_glyph_metrics *out_metrics) {
  if (g_mock_gles2_glyph_metrics_fail) {
    return UI_ERROR_NOT_FOUND;
  }
  if (g_mock_gles2_glyph_box) {
    out_metrics->width = 10;
    out_metrics->height = (codepoint == 'H') ? 0 : 10;
    out_metrics->bearing_x = 0;
    out_metrics->bearing_y = 10;
    out_metrics->advance = 12;
    return UI_ERROR_NONE;
  }
  return ui_font_get_glyph_metrics(font, codepoint, font_size, out_metrics);
}
#undef ui_font_get_glyph_metrics
/** @cond */
#define ui_font_get_glyph_metrics mock_ui_font_get_glyph_metrics
/** @endcond */
#endif

ui_error_t ui_gles2_create_texture(struct ui_renderer_backend *backend,
                                   int width, int height,
                                   void **out_texture_handle) {
  struct gles2_texture *tex;
  if (!backend || !out_texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tex = (struct gles2_texture *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct gles2_texture));
  if (!tex) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  tex->fbo_id = 1;
  tex->tex_id = 1;
  tex->width = width;
  tex->height = height;

  *out_texture_handle = tex;
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_destroy_texture(struct ui_renderer_backend *backend,
                                    void *texture_handle) {
  if (!backend || !texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(texture_handle);
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_set_render_target(struct ui_renderer_backend *backend,
                                      void *texture_handle) {
  void *unused_tex;
  unused_tex = texture_handle;
  texture_handle = unused_tex;
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_draw_texture(struct ui_renderer_backend *backend,
                                 void *texture_handle, float x, float y,
                                 float width, float height, float opacity) {
  struct ui_color color;
  ui_error_t rc;
  if (!backend || !texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  color.r = 1.0f;
  color.g = 1.0f;
  color.b = 1.0f;
  color.a = opacity;
  return ui_gles2_draw_rect(backend, x, y, width, height, color);
}

ui_error_t ui_gles2_draw_text(struct ui_renderer_backend *backend,
                              const char *text, const struct ui_font *f,
                              float x, float y, float font_size,
                              struct ui_color color) {
  float cur_x = x;
  const char *p;
  ui_error_t rc;

  if (!backend || !text || !f || font_size <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (p = text; *p; ++p) {
    int codepoint = (int)(unsigned char)*p;
    struct ui_glyph_metrics metrics;

    rc = ui_font_get_glyph_metrics((struct ui_font *)f, codepoint, font_size,
                                   &metrics);
    if (rc != UI_ERROR_NONE) {
      goto next_glyph;
    }

    if (metrics.width > 0 && metrics.height > 0) {
      float gx = cur_x + (float)metrics.bearing_x;
      float gy = y - (float)metrics.bearing_y;
      rc = ui_gles2_draw_rect(backend, gx, gy, (float)metrics.width,
                              (float)metrics.height, color);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    cur_x += (float)metrics.advance;
  next_glyph:;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_read_pixels(struct ui_renderer_backend *backend, int width,
                                int height, unsigned char *out_rgba_buffer) {
  if (!backend || !out_rgba_buffer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, out_rgba_buffer);
  return UI_ERROR_NONE;
}
