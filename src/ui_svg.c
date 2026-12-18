/**
 * @file ui_svg.c
 * @brief SVG path, flattened path, and geometry container lifecycle management.
 */

/* clang-format off */
#include "ui_svg_internal.h"
/* clang-format on */

/**
 * @brief Initializes an SVG path command container.
 * @param[out] path Path structure to initialize.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
ui_error_t ui_svg_path_init(struct ui_svg_path *path) {
  if (!path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  path->commands = NULL;
  path->count = 0;
  path->capacity = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys an SVG path command container and frees its command array.
 * @param[in,out] path Path structure to destroy.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_svg_path_destroy(struct ui_svg_path *path) {
  if (path) {
    if (path->commands) {
      C_MULTIPLATFORM_FREE(path->commands);
    }
    path->commands = NULL;
    path->count = 0;
    path->capacity = 0;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Initializes a flattened SVG subpath container.
 * @param[out] path Flattened path structure to initialize.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
ui_error_t ui_svg_flattened_path_init(struct ui_svg_flattened_path *path) {
  if (!path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  path->subpaths = NULL;
  path->count = 0;
  path->capacity = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a flattened SVG subpath container and frees all point arrays.
 * @param[in,out] path Flattened path structure to destroy.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_svg_flattened_path_destroy(struct ui_svg_flattened_path *path) {
  ui_uint32 i;
  if (!path) {
    return UI_ERROR_NONE;
  }
  for (i = 0; i < path->count; i++) {
    if (path->subpaths[i].points) {
      C_MULTIPLATFORM_FREE(path->subpaths[i].points);
    }
  }
  if (path->subpaths) {
    C_MULTIPLATFORM_FREE(path->subpaths);
  }
  path->subpaths = NULL;
  path->count = 0;
  path->capacity = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Initializes a tessellated SVG triangle mesh geometry container.
 * @param[out] geom Geometry structure to initialize.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
ui_error_t ui_svg_geometry_init(struct ui_svg_geometry *geom) {
  if (!geom) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  geom->vertices = NULL;
  geom->vertex_count = 0;
  geom->vertex_capacity = 0;
  geom->indices = NULL;
  geom->index_count = 0;
  geom->index_capacity = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a tessellated SVG geometry container and frees buffers.
 * @param[in,out] geom Geometry structure to destroy.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_svg_geometry_destroy(struct ui_svg_geometry *geom) {
  if (!geom) {
    return UI_ERROR_NONE;
  }
  if (geom->vertices) {
    C_MULTIPLATFORM_FREE(geom->vertices);
  }
  if (geom->indices) {
    C_MULTIPLATFORM_FREE(geom->indices);
  }
  geom->vertices = NULL;
  geom->indices = NULL;
  geom->vertex_count = 0;
  geom->vertex_capacity = 0;
  geom->index_count = 0;
  geom->index_capacity = 0;
  return UI_ERROR_NONE;
}
