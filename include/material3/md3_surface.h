/**
 * @file md3_surface.h
 * @brief Material 3 Tonal Elevation Surface component wrapping ui_surface_base.
 */

#ifndef MATERIAL3_MD3_SURFACE_H
#define MATERIAL3_MD3_SURFACE_H

/* clang-format off */
#include "ui_error.h"
#include "ui_surface_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_surface                                                               */
/* ========================================================================= */

/**
 * @enum md3_surface_role
 * @brief Surface tonal container roles in Material 3.
 */
enum md3_surface_role {
  MD3_SURFACE_ROLE_SURFACE,
  MD3_SURFACE_ROLE_SURFACE_CONTAINER_LOWEST,
  MD3_SURFACE_ROLE_SURFACE_CONTAINER_LOW,
  MD3_SURFACE_ROLE_SURFACE_CONTAINER,
  MD3_SURFACE_ROLE_SURFACE_CONTAINER_HIGH,
  MD3_SURFACE_ROLE_SURFACE_CONTAINER_HIGHEST,
  MD3_SURFACE_ROLE_SURFACE_DIM,
  MD3_SURFACE_ROLE_SURFACE_BRIGHT
};

/**
 * @struct md3_surface
 * @brief Material 3 Surface / Paper canvas container.
 */
struct md3_surface {
  struct ui_surface_base *base; /**< base field. */
  enum md3_surface_role role;   /**< role field. */
  int elevation_level;          /**< elevation_level field. */
  float corner_radius;          /**< corner_radius field. */
  int has_outline;              /**< has_outline field. */
};

/**
 * @brief Creates a Material 3 Surface component.
 *
 * @param engine The UI engine context.
 * @param role Tonal container role.
 * @param elevation_level Elevation level (0-5).
 * @param out_surface Pointer to receive the allocated surface.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_surface_create(struct ui_engine *engine, enum md3_surface_role role,
                   int elevation_level, struct md3_surface **out_surface);

/**
 * @brief Destroys a Material 3 Surface component.
 *
 * @param surface The surface to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_surface_destroy(struct md3_surface *surface);

/**
 * @brief Sets the elevation level of the surface.
 *
 * @param surface The surface.
 * @param elevation_level New elevation level (0-5).
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_surface_set_elevation(struct md3_surface *surface, int elevation_level);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SURFACE_H */
