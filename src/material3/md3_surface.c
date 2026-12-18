/**
 * @file md3_surface.c
 * @brief Implementation of Material 3 Tonal Elevation Surface component
 * wrapping ui_surface_base.
 */

/* clang-format off */
#include "material3/md3_surface.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_surface_base_create. */
static ui_error_t mock_surface_base_create(struct ui_surface_base **out) {
  if (g_md3_containment_mock_fail == 10)
    return UI_ERROR_UNKNOWN;
  return (ui_surface_base_create)(out);
}
/** @brief Mock wrapper for ui_surface_base_set_elevation. */
static ui_error_t
mock_surface_base_set_elevation(struct ui_surface_base *b,
                                enum ui_elevation_level level) {
  if (g_md3_containment_mock_fail == 33)
    return UI_ERROR_UNKNOWN;
  return (ui_surface_base_set_elevation)(b, level);
}
/** @cond */
#undef ui_surface_base_create
#define ui_surface_base_create mock_surface_base_create
#undef ui_surface_base_set_elevation
#define ui_surface_base_set_elevation mock_surface_base_set_elevation
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_surface                                                               */
/* ========================================================================= */

/** @brief md3_surface_create function. */
ui_error_t md3_surface_create(struct ui_engine *engine,
                              enum md3_surface_role role, int elevation_level,
                              struct md3_surface **out_surface) {
  struct md3_surface *surf = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_surface || elevation_level < 0 || elevation_level > 5) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  surf =
      (struct md3_surface *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_surface));
  if (!surf) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(surf, 0, sizeof(struct md3_surface));

  rc = ui_surface_base_create(&surf->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  surf->role = role;
  surf->elevation_level = elevation_level;
  surf->corner_radius = 12.0f;
  surf->has_outline = 0;

  rc = ui_surface_base_set_elevation(surf->base,
                                     (enum ui_elevation_level)elevation_level);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_surface = surf;
  surf = NULL;

cleanup:
  if (surf) {
    md3_surface_destroy(surf);
  }
  return rc;
}

/** @brief md3_surface_destroy function. */
ui_error_t md3_surface_destroy(struct md3_surface *surface) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!surface) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (surface->base) {
    rc = ui_error_coalesce_destroy(rc, ui_surface_base_destroy(surface->base));
  }
  C_MULTIPLATFORM_FREE(surface);
  return rc;
}

/** @brief md3_surface_set_elevation function. */
ui_error_t md3_surface_set_elevation(struct md3_surface *surface,
                                     int elevation_level) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!surface || elevation_level < 0 || elevation_level > 5) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_surface_base_set_elevation(surface->base,
                                     (enum ui_elevation_level)elevation_level);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  surface->elevation_level = elevation_level;
  return UI_ERROR_NONE;
}
