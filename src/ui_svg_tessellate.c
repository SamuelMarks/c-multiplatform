/**
 * @file ui_svg_tessellate.c
 * @brief Polygon ear-clipping triangulation and polyline stroke expansion.
 */

/* clang-format off */
#include "ui_svg_internal.h"
#include <math.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_svg_triangle_area_fail = 0;
int g_mock_svg_point_in_triangle_fail = 0;
#endif

/**
 * @brief Appends a 2D vertex to `geom` and returns its vertex index.
 * @param[in,out] geom Target geometry mesh.
 * @param[in] p Vertex position.
 * @param[out] out_index Receives vertex index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t append_vertex(struct ui_svg_geometry *geom,
                                struct ui_svg_point p, ui_uint32 *out_index) {
  if (geom->vertex_count >= geom->vertex_capacity) {
    ui_uint32 new_cap =
        geom->vertex_capacity == 0 ? 64 : geom->vertex_capacity * 2;
    struct ui_svg_point *new_arr =
        (struct ui_svg_point *)C_MULTIPLATFORM_REALLOC(
            geom->vertices, (size_t)new_cap * sizeof(struct ui_svg_point));
    if (!new_arr) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    geom->vertices = new_arr;
    geom->vertex_capacity = new_cap;
  }
  geom->vertices[geom->vertex_count] = p;
  *out_index = geom->vertex_count;
  geom->vertex_count++;
  return UI_ERROR_NONE;
}

/**
 * @brief Appends a vertex index to `geom`.
 * @param[in,out] geom Target geometry mesh.
 * @param[in] index Vertex index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t append_index(struct ui_svg_geometry *geom, ui_uint32 index) {
  if (geom->index_count >= geom->index_capacity) {
    ui_uint32 new_cap =
        geom->index_capacity == 0 ? 128 : geom->index_capacity * 2;
    ui_uint32 *new_arr = (ui_uint32 *)C_MULTIPLATFORM_REALLOC(
        geom->indices, (size_t)new_cap * sizeof(ui_uint32));
    if (!new_arr) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    geom->indices = new_arr;
    geom->index_capacity = new_cap;
  }
  geom->indices[geom->index_count] = index;
  geom->index_count++;
  return UI_ERROR_NONE;
}

/**
 * @brief Computes twice the signed area of triangle `(a, b, c)`.
 * @param[in] a First vertex.
 * @param[in] b Second vertex.
 * @param[in] c Third vertex.
 * @param[out] out_area Receives signed double-area.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t triangle_area(struct ui_svg_point a, struct ui_svg_point b,
                                struct ui_svg_point c, float *out_area) {
  if (!out_area) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_svg_triangle_area_fail != 0) {
    if (g_mock_svg_triangle_area_fail > 1) {
      g_mock_svg_triangle_area_fail--;
    } else {
      g_mock_svg_triangle_area_fail = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
#endif
  *out_area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
  return UI_ERROR_NONE;
}

/**
 * @brief Tests whether point `p` lies inside or on triangle `(a, b, c)`.
 * @param[in] p Point to test.
 * @param[in] a First triangle vertex.
 * @param[in] b Second triangle vertex.
 * @param[in] c Third triangle vertex.
 * @param[out] out_match Receives 1 if inside/on boundary, 0 otherwise.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t is_point_in_triangle(struct ui_svg_point p,
                                       struct ui_svg_point a,
                                       struct ui_svg_point b,
                                       struct ui_svg_point c, int *out_match) {
  float area = 0.0f;
  float w1 = 0.0f, w2 = 0.0f, w3 = 0.0f;
  ui_error_t rc;

  if (!out_match) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_svg_point_in_triangle_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif

  *out_match = 0;
  rc = triangle_area(a, b, c, &area);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = triangle_area(b, c, p, &w1);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  w1 /= area;
  rc = triangle_area(c, a, p, &w2);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  w2 /= area;
  rc = triangle_area(a, b, p, &w3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  w3 /= area;
  if (w1 >= 0.0f) {
    if (w2 >= 0.0f) {
      if (w3 >= 0.0f) {
        *out_match = 1;
      }
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Tessellates a flattened SVG path into triangle fill geometry.
 * @param[in,out] geom Output geometry receiving vertices and triangle indices.
 * @param[in] flattened Flattened path to tessellate.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t
ui_svg_tessellate_fill(struct ui_svg_geometry *geom,
                       const struct ui_svg_flattened_path *flattened) {
  ui_uint32 i;
  ui_uint32 *linked = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!geom || !flattened) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < flattened->count; i++) {
    struct ui_svg_subpath *subpath = &flattened->subpaths[i];
    ui_uint32 n = subpath->count;
    ui_uint32 j, prev, curr, next;
    int ears_found;

    if (n > 1) {
      if (UI_SVG_ABS(subpath->points[0].x - subpath->points[n - 1].x) < 1e-5f) {
        if (UI_SVG_ABS(subpath->points[0].y - subpath->points[n - 1].y) <
            1e-5f) {
          n--;
        }
      }
    }

    if (n < 3) {
      continue;
    }

    linked = (ui_uint32 *)C_MULTIPLATFORM_MALLOC((size_t)n * sizeof(ui_uint32));
    if (!linked) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }

    {
      float total_area = 0.0f;
      int reverse = 0;
      for (j = 0; j < n; j++) {
        struct ui_svg_point p1 = subpath->points[j];
        struct ui_svg_point p2 = subpath->points[(j + 1) % n];
        total_area += (p1.x * p2.y - p2.x * p1.y);
      }
      if (total_area < 0.0f) {
        reverse = 1;
      } else {
        reverse = 0;
      }

      if (reverse) {
        for (j = 0; j < n; j++) {
          linked[j] = (j == 0) ? n - 1 : j - 1;
        }
      } else {
        for (j = 0; j < n; j++) {
          linked[j] = (j + 1) % n;
        }
      }
    }

    curr = 0;
    ears_found = 1;
    while (n > 2 && ears_found) {
      ui_uint32 start = curr;
      ears_found = 0;
      do {
        float area = 0.0f;
        prev = linked[curr];
        while (linked[prev] != curr) {
          prev = linked[prev];
        }
        next = linked[curr];
        rc = triangle_area(subpath->points[prev], subpath->points[curr],
                           subpath->points[next], &area);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        if (area > 0.0f) {
          int is_ear = 1;
          ui_uint32 test_pt = linked[next];
          while (test_pt != prev) {
            int is_in = 0;
            rc = is_point_in_triangle(
                subpath->points[test_pt], subpath->points[prev],
                subpath->points[curr], subpath->points[next], &is_in);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
            if (is_in) {
              is_ear = 0;
              break;
            }
            test_pt = linked[test_pt];
          }

          if (is_ear) {
            ui_uint32 i1, i2, i3;
            rc = append_vertex(geom, subpath->points[prev], &i1);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
            rc = append_vertex(geom, subpath->points[curr], &i2);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
            rc = append_vertex(geom, subpath->points[next], &i3);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }

            rc = append_index(geom, i1);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
            rc = append_index(geom, i2);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
            rc = append_index(geom, i3);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }

            linked[prev] = next;
            linked[curr] = (ui_uint32)-1;
            curr = next;
            n--;
            ears_found = 1;
            break;
          }
        }
        curr = linked[curr];
      } while (curr != start);
    }
    C_MULTIPLATFORM_FREE(linked);
    linked = NULL;
  }

cleanup:
  if (linked) {
    C_MULTIPLATFORM_FREE(linked);
  }
  if (rc != UI_ERROR_NONE) {
    rc = ui_error_coalesce_destroy(rc, ui_svg_geometry_destroy(geom));
  }
  return rc;
}

/**
 * @brief Tessellates a flattened SVG path into stroke quad geometry.
 * @param[in,out] geom Output geometry receiving vertices and triangle indices.
 * @param[in] flattened Flattened path to stroke.
 * @param[in] stroke_width Stroke width in pixels.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t
ui_svg_tessellate_stroke(struct ui_svg_geometry *geom,
                         const struct ui_svg_flattened_path *flattened,
                         float stroke_width) {
  ui_uint32 i, j;
  ui_error_t rc = UI_ERROR_NONE;
  float half_width = stroke_width * 0.5f;

  if (!geom || !flattened) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < flattened->count; i++) {
    struct ui_svg_subpath *subpath = &flattened->subpaths[i];
    if (subpath->count < 2) {
      continue;
    }

    for (j = 0; j < subpath->count - 1; j++) {
      struct ui_svg_point p1 = subpath->points[j];
      struct ui_svg_point p2 = subpath->points[j + 1];
      float dx = p2.x - p1.x;
      float dy = p2.y - p1.y;
      float len = (float)sqrt(dx * dx + dy * dy);
      float nx, ny;
      ui_uint32 i1, i2, i3, i4;
      struct ui_svg_point v1, v2, v3, v4;

      if (len < 1e-5f) {
        continue;
      }

      nx = -dy / len * half_width;
      ny = dx / len * half_width;

      v1.x = p1.x + nx;
      v1.y = p1.y + ny;
      v2.x = p1.x - nx;
      v2.y = p1.y - ny;
      v3.x = p2.x + nx;
      v3.y = p2.y + ny;
      v4.x = p2.x - nx;
      v4.y = p2.y - ny;

      rc = append_vertex(geom, v1, &i1);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_vertex(geom, v2, &i2);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_vertex(geom, v3, &i3);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_vertex(geom, v4, &i4);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }

      rc = append_index(geom, i1);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_index(geom, i2);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_index(geom, i3);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }

      rc = append_index(geom, i2);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_index(geom, i4);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = append_index(geom, i3);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
  }

cleanup:
  if (rc != UI_ERROR_NONE) {
    rc = ui_error_coalesce_destroy(rc, ui_svg_geometry_destroy(geom));
  }
  return rc;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Test wrapper implementation for triangle_area.
 * @param[in] a First triangle vertex.
 * @param[in] b Second triangle vertex.
 * @param[in] c Third triangle vertex.
 * @param[out] out_area Output signed double-area value.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_triangle_area(struct ui_svg_point a,
                                     struct ui_svg_point b,
                                     struct ui_svg_point c, float *out_area) {
  return triangle_area(a, b, c, out_area);
}

/**
 * @brief Test wrapper implementation for is_point_in_triangle.
 * @param[in] p Point to test.
 * @param[in] a First triangle vertex.
 * @param[in] b Second triangle vertex.
 * @param[in] c Third triangle vertex.
 * @param[out] out_match Output 1 if inside, 0 otherwise.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_is_point_in_triangle(struct ui_svg_point p,
                                            struct ui_svg_point a,
                                            struct ui_svg_point b,
                                            struct ui_svg_point c,
                                            int *out_match) {
  return is_point_in_triangle(p, a, b, c, out_match);
}
#endif
