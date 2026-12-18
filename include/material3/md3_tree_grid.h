/**
 * @file md3_tree_grid.h
 * @brief Material 3 & Expressive Hierarchical Tree Grid component (wrapping
 * ui_tree_grid_base and ui_datagrid_base).
 */

#ifndef MATERIAL3_MD3_TREE_GRID_H
#define MATERIAL3_MD3_TREE_GRID_H

/* clang-format off */
#include "ui_datagrid_base.h"
#include "ui_error.h"
#include "ui_tree_base.h"
#include "ui_tree_grid_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/**
 * @struct md3_tree_grid
 * @brief Material 3 Hierarchical Data Grid wrapping ui_tree_grid_base and
 * ui_datagrid_base.
 */
struct md3_tree_grid {
  struct ui_tree_grid_base *base;    /**< Optional tree grid base handle. */
  struct ui_datagrid_base *datagrid; /**< Underlying datagrid base handle. */
  const struct ui_tree_model *model; /**< Active tree data model. */
  size_t column_count;               /**< Total number of grid columns. */
  float indent_px;                   /**< Branch indentation step in pixels. */
  int sticky_headers;                /**< Non-zero when headers are sticky. */
  int zebra_shading;                 /**< Non-zero for alternating row tint. */
  int is_expressive;                 /**< Non-zero for Expressive animations. */
  void *expanded_nodes[128];         /**< Expanded branch node identifiers. */
  size_t expanded_count;             /**< Count of expanded branch nodes. */
  void *selected_rows[128];          /**< Selected row node identifiers. */
  size_t selected_count;             /**< Count of selected rows. */
};

/**
 * @brief Creates a Material 3 Tree Grid.
 *
 * @param engine Pointer to ui_engine instance.
 * @param model Data model supplying tree hierarchy and rendering.
 * @param out_tree_grid Pointer to receive allocated tree grid.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_grid_create(
    struct ui_engine *engine, const struct ui_tree_model *model,
    struct md3_tree_grid **out_tree_grid);

/**
 * @brief Destroys a Material 3 Tree Grid.
 *
 * @param tg Tree grid instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_destroy(struct md3_tree_grid *tg);

/**
 * @brief Sets total column count for the tree grid.
 *
 * @param tg Tree grid instance.
 * @param count Number of columns.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_set_column_count(struct md3_tree_grid *tg, size_t count);

/**
 * @brief Sets node expansion state in the tree grid.
 *
 * @param tg Tree grid instance.
 * @param node_id Opaque node identifier.
 * @param expanded 1 to expand, 0 to collapse.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_grid_set_node_expanded(
    struct md3_tree_grid *tg, void *node_id, int expanded);

/**
 * @brief Queries node expansion state in the tree grid.
 *
 * @param tg Tree grid instance.
 * @param node_id Opaque node identifier.
 * @param out_expanded Pointer to receive 1 if expanded, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_grid_is_node_expanded(
    const struct md3_tree_grid *tg, void *node_id, int *out_expanded);

/**
 * @brief Selects or deselects a row in the tree grid.
 *
 * @param tg Tree grid instance.
 * @param node_id Opaque node identifier.
 * @param selected 1 to select, 0 to deselect.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_select_row(struct md3_tree_grid *tg, void *node_id, int selected);

/**
 * @brief Queries row selection state in the tree grid.
 *
 * @param tg Tree grid instance.
 * @param node_id Opaque node identifier.
 * @param out_selected Pointer to receive 1 if selected, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_grid_is_row_selected(
    const struct md3_tree_grid *tg, void *node_id, int *out_selected);

/**
 * @brief Sets hierarchical indentation width in pixels.
 *
 * @param tg Tree grid instance.
 * @param indent_px Indentation step in pixels.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_set_indent(struct md3_tree_grid *tg, float indent_px);

/**
 * @brief Enables or disables sticky column headers.
 *
 * @param tg Tree grid instance.
 * @param sticky 1 to enable sticky headers, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_set_sticky_headers(struct md3_tree_grid *tg, int sticky);

/**
 * @brief Enables or disables alternating zebra row shading.
 *
 * @param tg Tree grid instance.
 * @param enabled 1 to enable zebra shading, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_set_zebra_shading(struct md3_tree_grid *tg, int enabled);

/**
 * @brief Enables or disables Expressive spring branch expansion.
 *
 * @param tg Tree grid instance.
 * @param enabled 1 to enable Expressive animations, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_grid_set_expressive(struct md3_tree_grid *tg, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_TREE_GRID_H */
