/**
 * @file rasterizer_canvas.c
 * @brief Offscreen RGBA canvas allocation, DPI scaling, clearing, and alpha
 * pixel blending.
 */

/* clang-format off */
#include "rasterizer_internal.h"
#include "../../src/ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Global DPI scaling factor applied during canvas creation. */
static float g_rasterizer_dpi_scale = 1.0f;

ui_error_t rasterizer_set_dpi_scale(float dpi_scale) {
  if (dpi_scale <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  g_rasterizer_dpi_scale = dpi_scale;
  return UI_ERROR_NONE;
}

ui_error_t rasterizer_get_dpi_scale(float *out_dpi_scale) {
  if (!out_dpi_scale) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_dpi_scale = g_rasterizer_dpi_scale;
  return UI_ERROR_NONE;
}

ui_error_t canvas_create(int width, int height, struct canvas **out_canvas) {
  struct canvas *c;
  int scaled_w;
  int scaled_h;
  if (!out_canvas) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_canvas = NULL;
  if (width <= 0 || height <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scaled_w = (int)((float)width * g_rasterizer_dpi_scale);
  scaled_h = (int)((float)height * g_rasterizer_dpi_scale);
  if (scaled_w <= 0 || scaled_h <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  c = (struct canvas *)C_MULTIPLATFORM_MALLOC(sizeof(struct canvas));
  if (!c) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  c->width = scaled_w;
  c->height = scaled_h;
  c->pixels = (unsigned char *)C_MULTIPLATFORM_MALLOC((size_t)scaled_w *
                                                      (size_t)scaled_h * 4);
  if (!c->pixels) {
    C_MULTIPLATFORM_FREE(c);
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(c->pixels, 0, (size_t)scaled_w * (size_t)scaled_h * 4);
  *out_canvas = c;
  return UI_ERROR_NONE;
}

ui_error_t canvas_destroy(struct canvas *c) {
  if (!c) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (c->pixels) {
    C_MULTIPLATFORM_FREE(c->pixels);
  }
  C_MULTIPLATFORM_FREE(c);
  return UI_ERROR_NONE;
}

ui_error_t canvas_clear(struct canvas *c, ui_color_t color) {
  int total;
  int i;
  unsigned char r, g, b, a;
  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  a = (unsigned char)UI_COLOR_ALPHA(color);
  r = (unsigned char)UI_COLOR_RED(color);
  g = (unsigned char)UI_COLOR_GREEN(color);
  b = (unsigned char)UI_COLOR_BLUE(color);

  total = c->width * c->height;
  for (i = 0; i < total; ++i) {
    c->pixels[i * 4 + 0] = r;
    c->pixels[i * 4 + 1] = g;
    c->pixels[i * 4 + 2] = b;
    c->pixels[i * 4 + 3] = a;
  }
  return UI_ERROR_NONE;
}

ui_error_t rasterizer_blend_pixel(struct canvas *c, int x, int y,
                                  unsigned char sr, unsigned char sg,
                                  unsigned char sb, float cov,
                                  float alpha_mult) {
  size_t idx;
  float sa;
  float inv_sa;
  float dr, dg, db, da;

  if (x < 0 || x >= c->width || y < 0 || y >= c->height || cov <= 0.0f) {
    return UI_ERROR_NONE;
  }

  idx = ((size_t)y * (size_t)c->width + (size_t)x) * 4;
  sa = cov * alpha_mult;
  if (sa <= 0.0f) {
    return UI_ERROR_NONE;
  }
  if (sa > 1.0f) {
    sa = 1.0f;
  }

  inv_sa = 1.0f - sa;
  dr = (float)c->pixels[idx + 0];
  dg = (float)c->pixels[idx + 1];
  db = (float)c->pixels[idx + 2];
  da = (float)c->pixels[idx + 3] / 255.0f;

  c->pixels[idx + 0] = (unsigned char)((float)sr * sa + dr * inv_sa);
  c->pixels[idx + 1] = (unsigned char)((float)sg * sa + dg * inv_sa);
  c->pixels[idx + 2] = (unsigned char)((float)sb * sa + db * inv_sa);
  c->pixels[idx + 3] = (unsigned char)((sa + da * inv_sa) * 255.0f);
  return UI_ERROR_NONE;
}
