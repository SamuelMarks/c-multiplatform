/**
 * @file rasterizer_shapes.c
 * @brief Anti-aliased SDF rounded rectangles, strokes, drop shadows, circles,
 * lines, and vector icons.
 */

/* clang-format off */
#include "rasterizer_internal.h"
#include <math.h>
/* clang-format on */

/**
 * @brief Computes the signed distance from a point to a rounded box.
 *
 * @param px Sample X coordinate.
 * @param py Sample Y coordinate.
 * @param cx Box center X coordinate.
 * @param cy Box center Y coordinate.
 * @param half_w Half-width of the box.
 * @param half_h Half-height of the box.
 * @param r Corner radius.
 * @return Signed distance in pixels (negative inside, positive outside).
 */
static float calc_rounded_box_sdf(float px, float py, float cx, float cy,
                                  float half_w, float half_h, float r) {
  float qx, qy;
  if (r > half_w) {
    r = half_w;
  }
  if (r > half_h) {
    r = half_h;
  }
  if (r < 0.0f) {
    r = 0.0f;
  }

  qx = (float)fabs((double)(px - cx)) - (half_w - r);
  qy = (float)fabs((double)(py - cy)) - (half_h - r);

  if (qx > 0.0f && qy > 0.0f) {
    return (float)sqrt((double)(qx * qx + qy * qy)) - r;
  }
  return (qx > qy ? qx : qy) - r;
}

ui_error_t draw_rounded_rect(struct canvas *c, float x, float y, float w,
                             float h, float radius, ui_color_t color) {
  int min_x, max_x, min_y, max_y;
  int px, py;
  float cx, cy, half_w, half_h;
  unsigned char r, g, b;
  float alpha_mult;
  ui_error_t rc;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (w <= 0.0f || h <= 0.0f) {
    return UI_ERROR_NONE;
  }

  alpha_mult = (float)UI_COLOR_ALPHA(color) / 255.0f;
  if (alpha_mult <= 0.0f) {
    return UI_ERROR_NONE;
  }
  r = (unsigned char)UI_COLOR_RED(color);
  g = (unsigned char)UI_COLOR_GREEN(color);
  b = (unsigned char)UI_COLOR_BLUE(color);

  cx = x + w * 0.5f;
  cy = y + h * 0.5f;
  half_w = w * 0.5f;
  half_h = h * 0.5f;

  min_x = (int)floor((double)(x - 1.0f));
  max_x = (int)ceil((double)(x + w + 1.0f));
  min_y = (int)floor((double)(y - 1.0f));
  max_y = (int)ceil((double)(y + h + 1.0f));

  if (min_x < 0)
    min_x = 0;
  if (max_x > c->width)
    max_x = c->width;
  if (min_y < 0)
    min_y = 0;
  if (max_y > c->height)
    max_y = c->height;

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float dist = calc_rounded_box_sdf((float)px + 0.5f, (float)py + 0.5f, cx,
                                        cy, half_w, half_h, radius);
      float cov = 0.5f - dist;
      if (cov > 1.0f)
        cov = 1.0f;
      if (cov > 0.0f) {
        rc = rasterizer_blend_pixel(c, px, py, r, g, b, cov, alpha_mult);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t draw_rounded_rect_stroke(struct canvas *c, float x, float y, float w,
                                    float h, float radius, float stroke_width,
                                    ui_color_t color) {
  int min_x, max_x, min_y, max_y;
  int px, py;
  float cx, cy, half_w, half_h;
  unsigned char r, g, b;
  float alpha_mult;
  ui_error_t rc;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (w <= 0.0f || h <= 0.0f || stroke_width <= 0.0f) {
    return UI_ERROR_NONE;
  }

  alpha_mult = (float)UI_COLOR_ALPHA(color) / 255.0f;
  if (alpha_mult <= 0.0f) {
    return UI_ERROR_NONE;
  }
  r = (unsigned char)UI_COLOR_RED(color);
  g = (unsigned char)UI_COLOR_GREEN(color);
  b = (unsigned char)UI_COLOR_BLUE(color);

  cx = x + w * 0.5f;
  cy = y + h * 0.5f;
  half_w = w * 0.5f;
  half_h = h * 0.5f;

  min_x = (int)floor((double)(x - stroke_width - 1.0f));
  max_x = (int)ceil((double)(x + w + stroke_width + 1.0f));
  min_y = (int)floor((double)(y - stroke_width - 1.0f));
  max_y = (int)ceil((double)(y + h + stroke_width + 1.0f));

  if (min_x < 0)
    min_x = 0;
  if (max_x > c->width)
    max_x = c->width;
  if (min_y < 0)
    min_y = 0;
  if (max_y > c->height)
    max_y = c->height;

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float dist = calc_rounded_box_sdf((float)px + 0.5f, (float)py + 0.5f, cx,
                                        cy, half_w, half_h, radius);
      float d_stroke = (float)fabs((double)dist) - stroke_width * 0.5f;
      float cov = 0.5f - d_stroke;
      if (cov > 1.0f)
        cov = 1.0f;
      if (cov > 0.0f) {
        rc = rasterizer_blend_pixel(c, px, py, r, g, b, cov, alpha_mult);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t draw_shadow(struct canvas *c, float x, float y, float w, float h,
                       float radius, int elevation) {
  float dy, blur, shadow_alpha;
  float sigma, two_sigma_sq;
  float cx, cy, half_w, half_h;
  int min_x, max_x, min_y, max_y;
  int px, py;
  ui_error_t rc;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (elevation <= 0) {
    return UI_ERROR_NONE;
  }

  switch (elevation) {
  case 1:
    dy = 1.0f;
    blur = 3.0f;
    shadow_alpha = 0.12f;
    break;
  case 2:
    dy = 2.0f;
    blur = 6.0f;
    shadow_alpha = 0.16f;
    break;
  case 3:
    dy = 4.0f;
    blur = 10.0f;
    shadow_alpha = 0.20f;
    break;
  case 4:
    dy = 6.0f;
    blur = 14.0f;
    shadow_alpha = 0.22f;
    break;
  case 5:
  default:
    dy = 8.0f;
    blur = 18.0f;
    shadow_alpha = 0.25f;
    break;
  }

  sigma = blur * 0.5f;
  two_sigma_sq = 2.0f * sigma * sigma;

  cx = x + w * 0.5f;
  cy = (y + dy) + h * 0.5f;
  half_w = w * 0.5f;
  half_h = h * 0.5f;

  min_x = (int)floor((double)(x - blur * 2.0f));
  max_x = (int)ceil((double)(x + w + blur * 2.0f));
  min_y = (int)floor((double)(y + dy - blur * 2.0f));
  max_y = (int)ceil((double)(y + h + dy + blur * 2.0f));

  if (min_x < 0)
    min_x = 0;
  if (max_x > c->width)
    max_x = c->width;
  if (min_y < 0)
    min_y = 0;
  if (max_y > c->height)
    max_y = c->height;

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float dist = calc_rounded_box_sdf((float)px + 0.5f, (float)py + 0.5f, cx,
                                        cy, half_w, half_h, radius);
      float cov;
      if (dist <= 0.0f) {
        cov = 1.0f;
      } else {
        cov = (float)exp((double)(-(dist * dist) / two_sigma_sq));
      }
      if (cov > 0.005f) {
        rc = rasterizer_blend_pixel(c, px, py, 0, 0, 0, cov, shadow_alpha);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t draw_circle(struct canvas *c, float cx, float cy, float radius,
                       ui_color_t color) {
  int min_x, max_x, min_y, max_y;
  int px, py;
  unsigned char r, g, b;
  float alpha_mult;
  ui_error_t rc;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (radius <= 0.0f) {
    return UI_ERROR_NONE;
  }

  alpha_mult = (float)UI_COLOR_ALPHA(color) / 255.0f;
  if (alpha_mult <= 0.0f) {
    return UI_ERROR_NONE;
  }
  r = (unsigned char)UI_COLOR_RED(color);
  g = (unsigned char)UI_COLOR_GREEN(color);
  b = (unsigned char)UI_COLOR_BLUE(color);

  min_x = (int)floor((double)(cx - radius - 1.0f));
  max_x = (int)ceil((double)(cx + radius + 1.0f));
  min_y = (int)floor((double)(cy - radius - 1.0f));
  max_y = (int)ceil((double)(cy + radius + 1.0f));

  if (min_x < 0)
    min_x = 0;
  if (max_x > c->width)
    max_x = c->width;
  if (min_y < 0)
    min_y = 0;
  if (max_y > c->height)
    max_y = c->height;

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float dx = (float)px + 0.5f - cx;
      float dy = (float)py + 0.5f - cy;
      float dist = (float)sqrt((double)(dx * dx + dy * dy)) - radius;
      float cov = 0.5f - dist;
      if (cov > 1.0f)
        cov = 1.0f;
      if (cov > 0.0f) {
        rc = rasterizer_blend_pixel(c, px, py, r, g, b, cov, alpha_mult);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t draw_circle_stroke(struct canvas *c, float cx, float cy,
                              float radius, float stroke_width,
                              ui_color_t color) {
  int min_x, max_x, min_y, max_y;
  int px, py;
  unsigned char r, g, b;
  float alpha_mult;
  ui_error_t rc;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (radius <= 0.0f || stroke_width <= 0.0f) {
    return UI_ERROR_NONE;
  }

  alpha_mult = (float)UI_COLOR_ALPHA(color) / 255.0f;
  if (alpha_mult <= 0.0f) {
    return UI_ERROR_NONE;
  }
  r = (unsigned char)UI_COLOR_RED(color);
  g = (unsigned char)UI_COLOR_GREEN(color);
  b = (unsigned char)UI_COLOR_BLUE(color);

  min_x = (int)floor((double)(cx - radius - stroke_width - 1.0f));
  max_x = (int)ceil((double)(cx + radius + stroke_width + 1.0f));
  min_y = (int)floor((double)(cy - radius - stroke_width - 1.0f));
  max_y = (int)ceil((double)(cy + radius + stroke_width + 1.0f));

  if (min_x < 0)
    min_x = 0;
  if (max_x > c->width)
    max_x = c->width;
  if (min_y < 0)
    min_y = 0;
  if (max_y > c->height)
    max_y = c->height;

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float dx = (float)px + 0.5f - cx;
      float dy = (float)py + 0.5f - cy;
      float dist =
          (float)fabs(
              (double)((float)sqrt((double)(dx * dx + dy * dy)) - radius)) -
          stroke_width * 0.5f;
      float cov = 0.5f - dist;
      if (cov > 1.0f)
        cov = 1.0f;
      if (cov > 0.0f) {
        rc = rasterizer_blend_pixel(c, px, py, r, g, b, cov, alpha_mult);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t draw_line(struct canvas *c, float x0, float y0, float x1, float y1,
                     float width, ui_color_t color) {
  int min_x, max_x, min_y, max_y;
  int px, py;
  float vx, vy, len_sq;
  unsigned char r, g, b;
  float alpha_mult;
  ui_error_t rc;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (width <= 0.0f) {
    return UI_ERROR_NONE;
  }

  alpha_mult = (float)UI_COLOR_ALPHA(color) / 255.0f;
  if (alpha_mult <= 0.0f) {
    return UI_ERROR_NONE;
  }
  r = (unsigned char)UI_COLOR_RED(color);
  g = (unsigned char)UI_COLOR_GREEN(color);
  b = (unsigned char)UI_COLOR_BLUE(color);

  min_x = (int)floor((double)((x0 < x1 ? x0 : x1) - width - 1.0f));
  max_x = (int)ceil((double)((x0 > x1 ? x0 : x1) + width + 1.0f));
  min_y = (int)floor((double)((y0 < y1 ? y0 : y1) - width - 1.0f));
  max_y = (int)ceil((double)((y0 > y1 ? y0 : y1) + width + 1.0f));

  if (min_x < 0)
    min_x = 0;
  if (max_x > c->width)
    max_x = c->width;
  if (min_y < 0)
    min_y = 0;
  if (max_y > c->height)
    max_y = c->height;

  vx = x1 - x0;
  vy = y1 - y0;
  len_sq = vx * vx + vy * vy;

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float wx = (float)px + 0.5f - x0;
      float wy = (float)py + 0.5f - y0;
      float t, dist_sq;
      if (len_sq <= 0.0001f) {
        t = 0.0f;
      } else {
        t = (wx * vx + wy * vy) / len_sq;
        if (t < 0.0f)
          t = 0.0f;
        else if (t > 1.0f)
          t = 1.0f;
      }
      {
        float qx = x0 + t * vx - ((float)px + 0.5f);
        float qy = y0 + t * vy - ((float)py + 0.5f);
        dist_sq = qx * qx + qy * qy;
      }
      {
        float dist = (float)sqrt((double)dist_sq) - width * 0.5f;
        float cov = 0.5f - dist;
        if (cov > 1.0f)
          cov = 1.0f;
        if (cov > 0.0f) {
          rc = rasterizer_blend_pixel(c, px, py, r, g, b, cov, alpha_mult);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t draw_icon(struct canvas *c, float cx, float cy, enum icon_type type,
                     float size, ui_color_t color) {
  float s, stroke;
  ui_error_t rc = UI_ERROR_NONE;

  if (!c || !c->pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (size <= 0.0f) {
    return UI_ERROR_NONE;
  }

  s = size * 0.5f;
  stroke = size > 24.0f ? 2.5f : 2.0f;

  switch (type) {
  case ICON_CHECK: {
    rc = draw_line(c, cx - s * 0.7f, cy, cx - s * 0.2f, cy + s * 0.6f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.2f, cy + s * 0.6f, cx + s * 0.8f,
                     cy - s * 0.6f, stroke, color);
  }

  case ICON_CLOSE: {
    rc = draw_line(c, cx - s * 0.6f, cy - s * 0.6f, cx + s * 0.6f,
                   cy + s * 0.6f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx + s * 0.6f, cy - s * 0.6f, cx - s * 0.6f,
                     cy + s * 0.6f, stroke, color);
  }

  case ICON_SEARCH: {
    float r = s * 0.55f;
    float scx = cx - s * 0.2f;
    float scy = cy - s * 0.2f;
    rc = draw_circle_stroke(c, scx, scy, r, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, scx + r * 0.7f, scy + r * 0.7f, cx + s * 0.8f,
                     cy + s * 0.8f, stroke + 0.5f, color);
  }

  case ICON_CALENDAR: {
    rc = draw_rounded_rect_stroke(c, cx - s * 0.8f, cy - s * 0.6f, s * 1.6f,
                                  s * 1.5f, 3.0f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.8f, cy - s * 0.1f, cx + s * 0.8f,
                   cy - s * 0.1f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.5f, cy - s * 0.9f, cx - s * 0.5f,
                   cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx + s * 0.5f, cy - s * 0.9f, cx + s * 0.5f,
                   cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx - s * 0.3f, cy + s * 0.3f, 1.5f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, cx + s * 0.3f, cy + s * 0.3f, 1.5f, color);
  }

  case ICON_CLOCK: {
    rc = draw_circle_stroke(c, cx, cy, s * 0.85f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx, cy, cx, cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy, cx + s * 0.45f, cy, stroke, color);
  }

  case ICON_ARROW_DOWN: {
    rc = draw_line(c, cx - s * 0.6f, cy - s * 0.3f, cx, cy + s * 0.3f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy + s * 0.3f, cx + s * 0.6f, cy - s * 0.3f, stroke,
                     color);
  }

  case ICON_ARROW_UP: {
    rc = draw_line(c, cx - s * 0.6f, cy + s * 0.3f, cx, cy - s * 0.3f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy - s * 0.3f, cx + s * 0.6f, cy + s * 0.3f, stroke,
                     color);
  }

  case ICON_ARROW_LEFT: {
    rc = draw_line(c, cx + s * 0.7f, cy, cx - s * 0.7f, cy, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.7f, cy, cx - s * 0.1f, cy - s * 0.6f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.7f, cy, cx - s * 0.1f, cy + s * 0.6f, stroke,
                     color);
  }

  case ICON_ARROW_RIGHT: {
    rc = draw_line(c, cx - s * 0.7f, cy, cx + s * 0.7f, cy, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx + s * 0.7f, cy, cx + s * 0.1f, cy - s * 0.6f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx + s * 0.7f, cy, cx + s * 0.1f, cy + s * 0.6f, stroke,
                     color);
  }

  case ICON_ADD: {
    rc = draw_line(c, cx - s * 0.7f, cy, cx + s * 0.7f, cy, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy - s * 0.7f, cx, cy + s * 0.7f, stroke, color);
  }

  case ICON_EDIT: {
    rc = draw_line(c, cx - s * 0.5f, cy + s * 0.5f, cx + s * 0.5f,
                   cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.7f, cy + s * 0.7f, cx - s * 0.4f,
                   cy + s * 0.7f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.7f, cy + s * 0.7f, cx - s * 0.7f,
                     cy + s * 0.4f, stroke, color);
  }

  case ICON_MORE_VERT: {
    rc = draw_circle(c, cx, cy - s * 0.6f, 2.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx, cy, 2.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, cx, cy + s * 0.6f, 2.0f, color);
  }

  case ICON_MENU: {
    rc = draw_line(c, cx - s * 0.7f, cy - s * 0.5f, cx + s * 0.7f,
                   cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.7f, cy, cx + s * 0.7f, cy, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.7f, cy + s * 0.5f, cx + s * 0.7f,
                     cy + s * 0.5f, stroke, color);
  }

  case ICON_STAR:
  case ICON_STAR_OUTLINE: {
    float r_out = s * 0.85f;
    float r_in = s * 0.38f;
    int k;
    for (k = 0; k < 5; ++k) {
      float a0 = -1.5707963f + (float)k * 1.256637f;
      float a1 = a0 + 0.6283185f;
      float a2 = a0 + 1.256637f;
      float x0 = cx + (float)cos((double)a0) * r_out;
      float y0 = cy + (float)sin((double)a0) * r_out;
      float x1 = cx + (float)cos((double)a1) * r_in;
      float y1 = cy + (float)sin((double)a1) * r_in;
      float x2 = cx + (float)cos((double)a2) * r_out;
      float y2 = cy + (float)sin((double)a2) * r_out;
      rc = draw_line(c, x0, y0, x1, y1, stroke, color);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = draw_line(c, x1, y1, x2, y2, stroke, color);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    if (type == ICON_STAR) {
      return draw_circle(c, cx, cy, r_in, color);
    }
    return UI_ERROR_NONE;
  }

  case ICON_HEART: {
    rc = draw_circle(c, cx - s * 0.35f, cy - s * 0.2f, s * 0.42f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx + s * 0.35f, cy - s * 0.2f, s * 0.42f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.7f, cy - s * 0.1f, cx, cy + s * 0.75f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx + s * 0.7f, cy - s * 0.1f, cx, cy + s * 0.75f,
                     stroke, color);
  }

  case ICON_PERSON: {
    rc = draw_circle(c, cx, cy - s * 0.35f, s * 0.38f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_rounded_rect(c, cx - s * 0.7f, cy + s * 0.15f, s * 1.4f,
                             s * 0.7f, s * 0.4f, color);
  }

  case ICON_SETTINGS: {
    rc = draw_circle_stroke(c, cx, cy, s * 0.65f, stroke + 1.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx, cy, s * 0.3f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.85f, cy, cx + s * 0.85f, cy, stroke + 1.5f,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy - s * 0.85f, cx, cy + s * 0.85f, stroke + 1.5f,
                     color);
  }

  case ICON_HOME: {
    rc = draw_line(c, cx - s * 0.8f, cy, cx, cy - s * 0.7f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx, cy - s * 0.7f, cx + s * 0.8f, cy, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_rounded_rect(c, cx - s * 0.55f, cy - s * 0.05f, s * 1.1f,
                             s * 0.75f, 2.0f, color);
  }

  case ICON_BELL: {
    rc = draw_rounded_rect(c, cx - s * 0.55f, cy - s * 0.5f, s * 1.1f, s * 0.8f,
                           s * 0.4f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.75f, cy + s * 0.35f, cx + s * 0.75f,
                   cy + s * 0.35f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, cx, cy + s * 0.55f, 2.0f, color);
  }

  case ICON_INFO: {
    rc = draw_circle_stroke(c, cx, cy, s * 0.8f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx, cy - s * 0.4f, 1.8f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy - s * 0.1f, cx, cy + s * 0.45f, stroke, color);
  }

  case ICON_WARNING: {
    rc = draw_line(c, cx, cy - s * 0.8f, cx - s * 0.8f, cy + s * 0.7f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx, cy - s * 0.8f, cx + s * 0.8f, cy + s * 0.7f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.8f, cy + s * 0.7f, cx + s * 0.8f,
                   cy + s * 0.7f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx, cy - s * 0.2f, cx, cy + s * 0.25f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_circle(c, cx, cy + s * 0.45f, 1.5f, color);
  }

  case ICON_DELETE: {
    rc = draw_line(c, cx - s * 0.6f, cy - s * 0.5f, cx + s * 0.6f,
                   cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect_stroke(c, cx - s * 0.45f, cy - s * 0.4f, s * 0.9f,
                                  s * 1.1f, 2.0f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.2f, cy - s * 0.2f, cx - s * 0.2f,
                   cy + s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx + s * 0.2f, cy - s * 0.2f, cx + s * 0.2f,
                     cy + s * 0.5f, stroke, color);
  }

  case ICON_SHARE: {
    rc = draw_circle(c, cx - s * 0.5f, cy, s * 0.25f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx + s * 0.5f, cy - s * 0.5f, s * 0.25f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx + s * 0.5f, cy + s * 0.5f, s * 0.25f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.4f, cy, cx + s * 0.4f, cy - s * 0.45f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.4f, cy, cx + s * 0.4f, cy + s * 0.45f,
                     stroke, color);
  }

  case ICON_CLOUD_UPLOAD: {
    rc = draw_circle(c, cx - s * 0.35f, cy - s * 0.1f, s * 0.38f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_circle(c, cx + s * 0.3f, cy - s * 0.2f, s * 0.48f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_rounded_rect(c, cx - s * 0.7f, cy + s * 0.1f, s * 1.4f, s * 0.45f,
                           s * 0.2f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx, cy + s * 0.35f, cx, cy - s * 0.3f, stroke,
                   UI_COLOR_ARGB(255, 255, 255, 255));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx, cy - s * 0.3f, cx - s * 0.3f, cy, stroke,
                   UI_COLOR_ARGB(255, 255, 255, 255));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx, cy - s * 0.3f, cx + s * 0.3f, cy, stroke,
                     UI_COLOR_ARGB(255, 255, 255, 255));
  }

  case ICON_PLAY: {
    rc = draw_line(c, cx - s * 0.5f, cy - s * 0.6f, cx - s * 0.5f,
                   cy + s * 0.6f, stroke + 1.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.5f, cy - s * 0.6f, cx + s * 0.6f, cy,
                   stroke + 1.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.5f, cy + s * 0.6f, cx + s * 0.6f, cy,
                     stroke + 1.0f, color);
  }

  case ICON_PAUSE: {
    rc = draw_line(c, cx - s * 0.35f, cy - s * 0.6f, cx - s * 0.35f,
                   cy + s * 0.6f, stroke + 1.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx + s * 0.35f, cy - s * 0.6f, cx + s * 0.35f,
                     cy + s * 0.6f, stroke + 1.0f, color);
  }

  case ICON_DRAG_HANDLE: {
    return draw_rounded_rect(c, cx - s * 0.7f, cy - s * 0.15f, s * 1.4f,
                             s * 0.3f, s * 0.15f, color);
  }

  case ICON_FOLDER: {
    rc = draw_rounded_rect(c, cx - s * 0.8f, cy - s * 0.4f, s * 1.6f, s * 1.1f,
                           3.0f, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_rounded_rect(c, cx - s * 0.8f, cy - s * 0.7f, s * 0.8f,
                             s * 0.4f, 2.0f, color);
  }

  case ICON_FILTER: {
    rc = draw_line(c, cx - s * 0.7f, cy - s * 0.5f, cx + s * 0.7f,
                   cy - s * 0.5f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx - s * 0.4f, cy, cx + s * 0.4f, cy, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx - s * 0.15f, cy + s * 0.5f, cx + s * 0.15f,
                     cy + s * 0.5f, stroke, color);
  }

  case ICON_REFRESH: {
    rc = draw_circle_stroke(c, cx, cy, s * 0.65f, stroke, color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = draw_line(c, cx + s * 0.65f, cy, cx + s * 0.95f, cy - s * 0.3f, stroke,
                   color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return draw_line(c, cx + s * 0.65f, cy, cx + s * 0.35f, cy - s * 0.3f,
                     stroke, color);
  }

  default: {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  }
}
