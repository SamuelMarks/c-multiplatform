/**
 * @file md3_grid_list.h
 * @brief Material 3 Grid List and Grid Tile components wrapping
 * ui_grid_list_base.
 */

#ifndef MATERIAL3_MD3_GRID_LIST_H
#define MATERIAL3_MD3_GRID_LIST_H

/* clang-format off */
#include "ui_error.h"
#include "ui_grid_list_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_grid_list & md3_grid_tile                                             */
/* ========================================================================= */

/**
 * @struct md3_grid_tile
 * @brief A single tile in a Material 3 Grid List.
 */
struct md3_grid_tile {
  int rowspan;    /**< rowspan field. */
  int colspan;    /**< colspan field. */
  char title[64]; /**< title[64] field. */
};

/**
 * @struct md3_grid_list
 * @brief Material 3 Grid List component.
 */
struct md3_grid_list {
  struct ui_grid_list_base *base; /**< base field. */
  int columns;                    /**< columns field. */
  float gutter;                   /**< gutter field. */
  struct md3_grid_tile tiles[64]; /**< tiles[64] field. */
  size_t tile_count;              /**< tile_count field. */
};

/**
 * @brief Creates a Material 3 Grid List component.
 *
 * @param engine The UI engine context.
 * @param columns Number of columns in the grid.
 * @param out_grid_list Pointer to receive the allocated grid list.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_grid_list_create(struct ui_engine *engine, int columns,
                     struct md3_grid_list **out_grid_list);

/**
 * @brief Destroys a Material 3 Grid List component.
 *
 * @param grid_list The grid list to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_grid_list_destroy(struct md3_grid_list *grid_list);

/**
 * @brief Adds a tile to the Material 3 Grid List.
 *
 * @param grid_list The grid list.
 * @param rowspan Row span of the tile (>= 1).
 * @param colspan Column span of the tile (>= 1).
 * @param title Tile title label.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_grid_list_add_tile(struct md3_grid_list *grid_list, int rowspan,
                       int colspan, const char *title);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_GRID_LIST_H */
