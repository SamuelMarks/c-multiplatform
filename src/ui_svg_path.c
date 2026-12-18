/**
 * @file ui_svg_path.c
 * @brief SVG path d-attribute command parser and adaptive Bezier/arc
 * flattening.
 */

/* clang-format off */
#include "ui_svg_internal.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_svg_skip_ws_fail = 0;
int g_mock_svg_reflect_fail = 0;
#endif

/**
 * @brief Advances `*ptr` past ASCII whitespace and comma delimiters.
 * @param[in,out] ptr Non-NULL pointer to current SVG path/attribute cursor.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t skip_whitespace_and_commas(const char **ptr) {
  if (!ptr || !*ptr) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_svg_skip_ws_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  while (**ptr && (isspace((unsigned char)**ptr) || **ptr == ',')) {
    (*ptr)++;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Parses a single floating-point coordinate from `*ptr`.
 * @param[in,out] ptr Cursor pointer.
 * @param[out] out_val Receives parsed float value.
 * @return UI_ERROR_NONE on success, or error code on parse failure.
 */
static ui_error_t parse_float(const char **ptr, float *out_val) {
  char *end;
  ui_error_t rc;

  if (!ptr || !*ptr || !out_val) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = skip_whitespace_and_commas(ptr);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (!**ptr) {
    return UI_ERROR_PARSE_FAILED;
  }
  *out_val = (float)strtod(*ptr, &end);
  if (*ptr == end) {
    return UI_ERROR_PARSE_FAILED;
  }
  *ptr = end;
  return UI_ERROR_NONE;
}

/**
 * @brief Ensures capacity for at least one additional command in `path`.
 * @param[in,out] path Target SVG path command array.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t ensure_capacity(struct ui_svg_path *path) {
  if (path->count >= path->capacity) {
    ui_uint32 new_cap = path->capacity == 0 ? 16 : path->capacity * 2;
    struct ui_svg_command *new_cmds =
        (struct ui_svg_command *)C_MULTIPLATFORM_REALLOC(
            path->commands, (size_t)new_cap * sizeof(struct ui_svg_command));
    if (!new_cmds) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    path->commands = new_cmds;
    path->capacity = new_cap;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Reflects control point `p` across reference pivot `ref`.
 * @param[out] out_p Output reflected point.
 * @param[in] p Source control point.
 * @param[in] ref Pivot point.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t reflect_point(struct ui_svg_point *out_p,
                                const struct ui_svg_point *p,
                                const struct ui_svg_point *ref) {
  if (!out_p || !p || !ref) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_svg_reflect_fail != 0) {
    if (g_mock_svg_reflect_fail > 1) {
      g_mock_svg_reflect_fail--;
    } else {
      g_mock_svg_reflect_fail = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
#endif
  out_p->x = ref->x * 2.0f - p->x;
  out_p->y = ref->y * 2.0f - p->y;
  return UI_ERROR_NONE;
}

/**
 * @brief Parses an SVG path `d` attribute string into normalized commands.
 * @param[in,out] path Initialized SVG path receiving parsed commands.
 * @param[in] d_attr Null-terminated SVG path data string.
 * @return UI_ERROR_NONE on success, or error code on parse/OOM failure.
 */
ui_error_t ui_svg_path_parse(struct ui_svg_path *path, const char *d_attr) {
  const char *ptr;
  char cmd;
  char last_cmd;
  float cx;
  float cy;
  float start_x;
  float start_y;
  struct ui_svg_point last_cp;
  ui_error_t rc = UI_ERROR_NONE;

  if (!path || !d_attr) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ptr = d_attr;
  cmd = '\0';
  last_cmd = '\0';
  cx = 0.0f;
  cy = 0.0f;
  start_x = 0.0f;
  start_y = 0.0f;
  last_cp.x = 0.0f;
  last_cp.y = 0.0f;

  while (*ptr) {
    rc = skip_whitespace_and_commas(&ptr);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    if (!*ptr) {
      break;
    }

    if (isalpha((unsigned char)*ptr)) {
      cmd = *ptr++;
    } else {
      if (cmd == 'M') {
        cmd = 'L';
      } else if (cmd == 'm') {
        cmd = 'l';
      } else if (cmd == '\0') {
        rc = UI_ERROR_PARSE_FAILED;
        goto cleanup;
      }
    }

    {
      struct ui_svg_command new_cmd;
      float args[7];
      int i;
      int expected_args;
      int is_relative;
      char upper_cmd;

      memset(&new_cmd, 0, sizeof(new_cmd));
      is_relative = islower((unsigned char)cmd) ? 1 : 0;
      upper_cmd = (char)toupper((unsigned char)cmd);

      switch (upper_cmd) {
      case 'Z':
        expected_args = 0;
        break;
      case 'H':
      case 'V':
        expected_args = 1;
        break;
      case 'M':
      case 'L':
      case 'T':
        expected_args = 2;
        break;
      case 'S':
      case 'Q':
        expected_args = 4;
        break;
      case 'C':
        expected_args = 6;
        break;
      case 'A':
        expected_args = 7;
        break;
      default:
        rc = UI_ERROR_PARSE_FAILED;
        goto cleanup;
      }

      for (i = 0; i < expected_args; i++) {
        rc = parse_float(&ptr, &args[i]);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
      }

      rc = ensure_capacity(path);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }

      if (upper_cmd == 'M') {
        new_cmd.type = UI_SVG_CMD_MOVE_TO;
        new_cmd.data.move_to.p.x = is_relative ? cx + args[0] : args[0];
        new_cmd.data.move_to.p.y = is_relative ? cy + args[1] : args[1];
        start_x = new_cmd.data.move_to.p.x;
        start_y = new_cmd.data.move_to.p.y;
        cx = start_x;
        cy = start_y;
        last_cp.x = cx;
        last_cp.y = cy;
      } else if (upper_cmd == 'L') {
        new_cmd.type = UI_SVG_CMD_LINE_TO;
        new_cmd.data.line_to.p.x = is_relative ? cx + args[0] : args[0];
        new_cmd.data.line_to.p.y = is_relative ? cy + args[1] : args[1];
        cx = new_cmd.data.line_to.p.x;
        cy = new_cmd.data.line_to.p.y;
        last_cp.x = cx;
        last_cp.y = cy;
      } else if (upper_cmd == 'H') {
        new_cmd.type = UI_SVG_CMD_LINE_TO;
        new_cmd.data.line_to.p.x = is_relative ? cx + args[0] : args[0];
        new_cmd.data.line_to.p.y = cy;
        cx = new_cmd.data.line_to.p.x;
        last_cp.x = cx;
        last_cp.y = cy;
      } else if (upper_cmd == 'V') {
        new_cmd.type = UI_SVG_CMD_LINE_TO;
        new_cmd.data.line_to.p.x = cx;
        new_cmd.data.line_to.p.y = is_relative ? cy + args[0] : args[0];
        cy = new_cmd.data.line_to.p.y;
        last_cp.x = cx;
        last_cp.y = cy;
      } else if (upper_cmd == 'C' || upper_cmd == 'S') {
        new_cmd.type = UI_SVG_CMD_CUBIC_BEZIER;
        if (upper_cmd == 'C') {
          new_cmd.data.cubic_bezier.cp1.x =
              is_relative ? cx + args[0] : args[0];
          new_cmd.data.cubic_bezier.cp1.y =
              is_relative ? cy + args[1] : args[1];
          new_cmd.data.cubic_bezier.cp2.x =
              is_relative ? cx + args[2] : args[2];
          new_cmd.data.cubic_bezier.cp2.y =
              is_relative ? cy + args[3] : args[3];
          new_cmd.data.cubic_bezier.p.x = is_relative ? cx + args[4] : args[4];
          new_cmd.data.cubic_bezier.p.y = is_relative ? cy + args[5] : args[5];
        } else {
          if (last_cmd == 'c' || last_cmd == 'C') {
            struct ui_svg_point current_p;
            current_p.x = cx;
            current_p.y = cy;
            rc = reflect_point(&new_cmd.data.cubic_bezier.cp1, &last_cp,
                               &current_p);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
          } else if (last_cmd == 's' || last_cmd == 'S') {
            struct ui_svg_point current_p;
            current_p.x = cx;
            current_p.y = cy;
            rc = reflect_point(&new_cmd.data.cubic_bezier.cp1, &last_cp,
                               &current_p);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
          } else {
            new_cmd.data.cubic_bezier.cp1.x = cx;
            new_cmd.data.cubic_bezier.cp1.y = cy;
          }
          new_cmd.data.cubic_bezier.cp2.x =
              is_relative ? cx + args[0] : args[0];
          new_cmd.data.cubic_bezier.cp2.y =
              is_relative ? cy + args[1] : args[1];
          new_cmd.data.cubic_bezier.p.x = is_relative ? cx + args[2] : args[2];
          new_cmd.data.cubic_bezier.p.y = is_relative ? cy + args[3] : args[3];
        }
        cx = new_cmd.data.cubic_bezier.p.x;
        cy = new_cmd.data.cubic_bezier.p.y;
        last_cp = new_cmd.data.cubic_bezier.cp2;
      } else if (upper_cmd == 'Q' || upper_cmd == 'T') {
        new_cmd.type = UI_SVG_CMD_QUADRATIC_BEZIER;
        if (upper_cmd == 'Q') {
          new_cmd.data.quadratic_bezier.cp.x =
              is_relative ? cx + args[0] : args[0];
          new_cmd.data.quadratic_bezier.cp.y =
              is_relative ? cy + args[1] : args[1];
          new_cmd.data.quadratic_bezier.p.x =
              is_relative ? cx + args[2] : args[2];
          new_cmd.data.quadratic_bezier.p.y =
              is_relative ? cy + args[3] : args[3];
        } else {
          if (last_cmd == 'q' || last_cmd == 'Q') {
            struct ui_svg_point current_p;
            current_p.x = cx;
            current_p.y = cy;
            rc = reflect_point(&new_cmd.data.quadratic_bezier.cp, &last_cp,
                               &current_p);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
          } else if (last_cmd == 't' || last_cmd == 'T') {
            struct ui_svg_point current_p;
            current_p.x = cx;
            current_p.y = cy;
            rc = reflect_point(&new_cmd.data.quadratic_bezier.cp, &last_cp,
                               &current_p);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
          } else {
            new_cmd.data.quadratic_bezier.cp.x = cx;
            new_cmd.data.quadratic_bezier.cp.y = cy;
          }
          new_cmd.data.quadratic_bezier.p.x =
              is_relative ? cx + args[0] : args[0];
          new_cmd.data.quadratic_bezier.p.y =
              is_relative ? cy + args[1] : args[1];
        }
        cx = new_cmd.data.quadratic_bezier.p.x;
        cy = new_cmd.data.quadratic_bezier.p.y;
        last_cp = new_cmd.data.quadratic_bezier.cp;
      } else if (upper_cmd == 'A') {
        new_cmd.type = UI_SVG_CMD_ARC;
        new_cmd.data.arc.rx = args[0];
        new_cmd.data.arc.ry = args[1];
        new_cmd.data.arc.x_axis_rotation = args[2];
        new_cmd.data.arc.large_arc_flag = args[3] != 0.0f ? 1 : 0;
        new_cmd.data.arc.sweep_flag = args[4] != 0.0f ? 1 : 0;
        new_cmd.data.arc.p.x = is_relative ? cx + args[5] : args[5];
        new_cmd.data.arc.p.y = is_relative ? cy + args[6] : args[6];
        cx = new_cmd.data.arc.p.x;
        cy = new_cmd.data.arc.p.y;
        last_cp.x = cx;
        last_cp.y = cy;
      } else {
        new_cmd.type = UI_SVG_CMD_CLOSE_PATH;
        cx = start_x;
        cy = start_y;
        last_cp.x = cx;
        last_cp.y = cy;
      }

      path->commands[path->count++] = new_cmd;
      last_cmd = cmd;
    }
  }

cleanup:
  if (rc != UI_ERROR_NONE) {
    if (path->commands) {
      C_MULTIPLATFORM_FREE(path->commands);
      path->commands = NULL;
    }
    path->count = 0;
    path->capacity = 0;
  }
  return rc;
}

/**
 * @brief Appends a new empty subpath to `path`.
 * @param[in,out] path Target flattened path container.
 * @param[out] out_subpath Receives pointer to the appended subpath.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t append_subpath(struct ui_svg_flattened_path *path,
                                 struct ui_svg_subpath **out_subpath) {
  if (path->count >= path->capacity) {
    ui_uint32 new_cap = path->capacity + 4;
    struct ui_svg_subpath *new_arr;

    new_arr = (struct ui_svg_subpath *)C_MULTIPLATFORM_REALLOC(
        path->subpaths, (size_t)new_cap * sizeof(struct ui_svg_subpath));
    if (!new_arr) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    path->subpaths = new_arr;
    path->capacity = new_cap;
  }
  path->subpaths[path->count].points = NULL;
  path->subpaths[path->count].count = 0;
  path->subpaths[path->count].capacity = 0;
  path->subpaths[path->count].closed = 0;
  *out_subpath = &path->subpaths[path->count];
  path->count++;
  return UI_ERROR_NONE;
}

/**
 * @brief Appends a 2D point to `subpath`, deduplicating adjacent identical
 * points.
 * @param[in,out] subpath Target subpath.
 * @param[in] x X coordinate.
 * @param[in] y Y coordinate.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t append_point(struct ui_svg_subpath *subpath, float x,
                               float y) {
  if (subpath->count >= subpath->capacity) {
    ui_uint32 new_cap = subpath->capacity == 0 ? 16 : subpath->capacity * 2;
    struct ui_svg_point *new_arr =
        (struct ui_svg_point *)C_MULTIPLATFORM_REALLOC(
            subpath->points, (size_t)new_cap * sizeof(struct ui_svg_point));
    if (!new_arr) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    subpath->points = new_arr;
    subpath->capacity = new_cap;
  }
  if (subpath->count > 0) {
    struct ui_svg_point last = subpath->points[subpath->count - 1];
    if (fabs(last.x - x) < 1e-5f && fabs(last.y - y) < 1e-5f) {
      return UI_ERROR_NONE;
    }
  }
  subpath->points[subpath->count].x = x;
  subpath->points[subpath->count].y = y;
  subpath->count++;
  return UI_ERROR_NONE;
}

/**
 * @brief Recursively subdivides a cubic Bezier curve using De Casteljau's
 * algorithm.
 * @param[in,out] subpath Target subpath.
 * @param[in] p0 Start point.
 * @param[in] p1 First control point.
 * @param[in] p2 Second control point.
 * @param[in] p3 End point.
 * @param[in] tolerance_sq Squared flatness tolerance.
 * @param[in] depth Current recursion depth.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t
flatten_cubic_recursive(struct ui_svg_subpath *subpath, struct ui_svg_point p0,
                        struct ui_svg_point p1, struct ui_svg_point p2,
                        struct ui_svg_point p3, float tolerance_sq, int depth) {
  float dx = p3.x - p0.x;
  float dy = p3.y - p0.y;
  float d1 = (float)fabs((p1.x - p3.x) * dy - (p1.y - p3.y) * dx);
  float d2 = (float)fabs((p2.x - p3.x) * dy - (p2.y - p3.y) * dx);
  ui_error_t rc;

  if (depth > 10) {
    return append_point(subpath, p3.x, p3.y);
  }
  if ((d1 + d2) * (d1 + d2) < tolerance_sq * (dx * dx + dy * dy)) {
    return append_point(subpath, p3.x, p3.y);
  }

  {
    struct ui_svg_point p01, p12, p23, p012, p123, p0123;
    p01.x = (p0.x + p1.x) * 0.5f;
    p01.y = (p0.y + p1.y) * 0.5f;
    p12.x = (p1.x + p2.x) * 0.5f;
    p12.y = (p1.y + p2.y) * 0.5f;
    p23.x = (p2.x + p3.x) * 0.5f;
    p23.y = (p2.y + p3.y) * 0.5f;
    p012.x = (p01.x + p12.x) * 0.5f;
    p012.y = (p01.y + p12.y) * 0.5f;
    p123.x = (p12.x + p23.x) * 0.5f;
    p123.y = (p12.y + p23.y) * 0.5f;
    p0123.x = (p012.x + p123.x) * 0.5f;
    p0123.y = (p012.y + p123.y) * 0.5f;

    rc = flatten_cubic_recursive(subpath, p0, p01, p012, p0123, tolerance_sq,
                                 depth + 1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return flatten_cubic_recursive(subpath, p0123, p123, p23, p3, tolerance_sq,
                                   depth + 1);
  }
}

/**
 * @brief Recursively subdivides a quadratic Bezier curve.
 * @param[in,out] subpath Target subpath.
 * @param[in] p0 Start point.
 * @param[in] p1 Control point.
 * @param[in] p2 End point.
 * @param[in] tolerance_sq Squared flatness tolerance.
 * @param[in] depth Current recursion depth.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t flatten_quadratic_recursive(struct ui_svg_subpath *subpath,
                                              struct ui_svg_point p0,
                                              struct ui_svg_point p1,
                                              struct ui_svg_point p2,
                                              float tolerance_sq, int depth) {
  float dx = p2.x - p0.x;
  float dy = p2.y - p0.y;
  float d = (float)fabs((p1.x - p2.x) * dy - (p1.y - p2.y) * dx);
  ui_error_t rc;

  if (depth > 10) {
    return append_point(subpath, p2.x, p2.y);
  }
  if (d * d < tolerance_sq * (dx * dx + dy * dy)) {
    return append_point(subpath, p2.x, p2.y);
  }

  {
    struct ui_svg_point p01, p12, p012;
    p01.x = (p0.x + p1.x) * 0.5f;
    p01.y = (p0.y + p1.y) * 0.5f;
    p12.x = (p1.x + p2.x) * 0.5f;
    p12.y = (p1.y + p2.y) * 0.5f;
    p012.x = (p01.x + p12.x) * 0.5f;
    p012.y = (p01.y + p12.y) * 0.5f;

    rc = flatten_quadratic_recursive(subpath, p0, p01, p012, tolerance_sq,
                                     depth + 1);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return flatten_quadratic_recursive(subpath, p012, p12, p2, tolerance_sq,
                                       depth + 1);
  }
}

/**
 * @brief Approximates an SVG elliptical arc with polyline segments.
 * @param[in,out] subpath Target subpath.
 * @param[in] p0 Start point.
 * @param[in] rx X radius.
 * @param[in] ry Y radius.
 * @param[in] x_axis_rotation X-axis rotation in degrees.
 * @param[in] large_arc_flag Large-arc flag.
 * @param[in] sweep_flag Sweep-direction flag.
 * @param[in] p End point.
 * @param[in] tolerance Approximation tolerance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t arc_to_lines(struct ui_svg_subpath *subpath,
                               struct ui_svg_point p0, float rx, float ry,
                               float x_axis_rotation, int large_arc_flag,
                               int sweep_flag, struct ui_svg_point p,
                               float tolerance) {
  float pi = 3.14159265358979323846f;
  float rad = x_axis_rotation * pi / 180.0f;
  float cos_rad = (float)cos(rad);
  float sin_rad = (float)sin(rad);
  float dx2 = (p0.x - p.x) / 2.0f;
  float dy2 = (p0.y - p.y) / 2.0f;
  float x1p = cos_rad * dx2 + sin_rad * dy2;
  float y1p = -sin_rad * dx2 + cos_rad * dy2;
  float rx_sq, ry_sq, x1p_sq, y1p_sq, rad_chk;
  float sign, sq, coef, cxp, cyp, cx, cy;
  float ux, uy, vx, vy, start_angle, angle_extent;
  int segments, i;
  ui_error_t rc;
  float unused_tolerance;

  unused_tolerance = tolerance;
  tolerance = unused_tolerance;

  rx = UI_SVG_ABS(rx);
  ry = UI_SVG_ABS(ry);

  if (rx < 1e-5f || ry < 1e-5f) {
    return append_point(subpath, p.x, p.y);
  }

  rx_sq = rx * rx;
  ry_sq = ry * ry;
  x1p_sq = x1p * x1p;
  y1p_sq = y1p * y1p;

  rad_chk = x1p_sq / rx_sq + y1p_sq / ry_sq;
  if (rad_chk > 1.0f) {
    rx *= (float)sqrt(rad_chk);
    ry *= (float)sqrt(rad_chk);
    rx_sq = rx * rx;
    ry_sq = ry * ry;
  }

  sign = (large_arc_flag == sweep_flag) ? -1.0f : 1.0f;
  sq = ((rx_sq * ry_sq) - (rx_sq * y1p_sq) - (ry_sq * x1p_sq)) /
       ((rx_sq * y1p_sq) + (ry_sq * x1p_sq));
  coef = sign * (float)sqrt(sq);
  cxp = coef * ((rx * y1p) / ry);
  cyp = coef * (-(ry * x1p) / rx);

  cx = cos_rad * cxp - sin_rad * cyp + (p0.x + p.x) / 2.0f;
  cy = sin_rad * cxp + cos_rad * cyp + (p0.y + p.y) / 2.0f;

  ux = (x1p - cxp) / rx;
  uy = (y1p - cyp) / ry;
  vx = (-x1p - cxp) / rx;
  vy = (-y1p - cyp) / ry;

  {
    float n = (float)sqrt(ux * ux + uy * uy);
    float p_val = ux;
    float angle = (float)acos(p_val / n);
    start_angle = (uy < 0.0f) ? -angle : angle;
  }

  {
    float n = (float)sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
    float p_val = ux * vx + uy * vy;
    float d = p_val / n;
    float angle;
    angle = (float)acos(d);
    angle_extent = (ux * vy - uy * vx < 0.0f) ? -angle : angle;
  }

  if (!sweep_flag && angle_extent > 0.0f) {
    angle_extent -= 2.0f * pi;
  } else if (sweep_flag && angle_extent < 0.0f) {
    angle_extent += 2.0f * pi;
  }

  segments = (int)ceil((float)fabs(angle_extent) / (pi / 8.0f));

  for (i = 1; i <= segments; i++) {
    float angle = start_angle + angle_extent * ((float)i / (float)segments);
    float x = cos_rad * rx * (float)cos(angle) -
              sin_rad * ry * (float)sin(angle) + cx;
    float y = sin_rad * rx * (float)cos(angle) +
              cos_rad * ry * (float)sin(angle) + cy;
    rc = append_point(subpath, x, y);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return append_point(subpath, p.x, p.y);
}

/**
 * @brief Flattens an SVG command path into polylines within `tolerance`.
 * @param[in,out] flattened Output flattened path container.
 * @param[in] path Source parsed SVG command path.
 * @param[in] tolerance Maximum curve deviation tolerance.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_svg_path_flatten(struct ui_svg_flattened_path *flattened,
                               const struct ui_svg_path *path,
                               float tolerance) {
  ui_uint32 i;
  struct ui_svg_subpath *current_subpath = NULL;
  struct ui_svg_point current_point;
  struct ui_svg_point start_point;
  ui_error_t rc = UI_ERROR_NONE;
  float tolerance_sq = tolerance * tolerance;

  if (!flattened || !path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  current_point.x = 0.0f;
  current_point.y = 0.0f;
  start_point.x = 0.0f;
  start_point.y = 0.0f;

  for (i = 0; i < path->count; i++) {
    const struct ui_svg_command *cmd = &path->commands[i];

    if (cmd->type == UI_SVG_CMD_MOVE_TO) {
      rc = append_subpath(flattened, &current_subpath);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_point(current_subpath, cmd->data.move_to.p.x,
                        cmd->data.move_to.p.y);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      current_point = cmd->data.move_to.p;
      start_point = current_point;
    } else if (current_subpath == NULL) {
      rc = append_subpath(flattened, &current_subpath);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_point(current_subpath, 0.0f, 0.0f);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }

    if (cmd->type == UI_SVG_CMD_LINE_TO) {
      rc = append_point(current_subpath, cmd->data.line_to.p.x,
                        cmd->data.line_to.p.y);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      current_point = cmd->data.line_to.p;
    } else if (cmd->type == UI_SVG_CMD_CUBIC_BEZIER) {
      rc = flatten_cubic_recursive(current_subpath, current_point,
                                   cmd->data.cubic_bezier.cp1,
                                   cmd->data.cubic_bezier.cp2,
                                   cmd->data.cubic_bezier.p, tolerance_sq, 0);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      current_point = cmd->data.cubic_bezier.p;
    } else if (cmd->type == UI_SVG_CMD_QUADRATIC_BEZIER) {
      rc = flatten_quadratic_recursive(
          current_subpath, current_point, cmd->data.quadratic_bezier.cp,
          cmd->data.quadratic_bezier.p, tolerance_sq, 0);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      current_point = cmd->data.quadratic_bezier.p;
    } else if (cmd->type == UI_SVG_CMD_ARC) {
      rc = arc_to_lines(current_subpath, current_point, cmd->data.arc.rx,
                        cmd->data.arc.ry, cmd->data.arc.x_axis_rotation,
                        cmd->data.arc.large_arc_flag, cmd->data.arc.sweep_flag,
                        cmd->data.arc.p, tolerance);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      current_point = cmd->data.arc.p;
    } else if (cmd->type == UI_SVG_CMD_CLOSE_PATH) {
      rc = append_point(current_subpath, start_point.x, start_point.y);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      current_subpath->closed = 1;
      current_point = start_point;
      current_subpath = NULL;
    }
  }

cleanup:
  if (rc != UI_ERROR_NONE) {
    rc =
        ui_error_coalesce_destroy(rc, ui_svg_flattened_path_destroy(flattened));
  }
  return rc;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Test wrapper implementation for skip_whitespace_and_commas.
 * @param[in,out] ptr Pointer to current string cursor.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_skip_ws(const char **ptr) {
  return skip_whitespace_and_commas(ptr);
}

/**
 * @brief Test wrapper implementation for parse_float.
 * @param[in,out] ptr Pointer to current string cursor.
 * @param[out] out_val Output float value.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_parse_float(const char **ptr, float *out_val) {
  return parse_float(ptr, out_val);
}

/**
 * @brief Test wrapper implementation for reflect_point.
 * @param[out] out_p Output reflected point.
 * @param[in] p Control point to reflect.
 * @param[in] ref Reference pivot point.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_reflect_point(struct ui_svg_point *out_p,
                                     const struct ui_svg_point *p,
                                     const struct ui_svg_point *ref) {
  return reflect_point(out_p, p, ref);
}
#endif
