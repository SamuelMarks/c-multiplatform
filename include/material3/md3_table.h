/**
 * @file md3_table.h
 * @brief Material 3 & Expressive Data Table component (wrapping ui_table_base
 * and ui_datagrid_base).
 */

#ifndef MATERIAL3_MD3_TABLE_H
#define MATERIAL3_MD3_TABLE_H

/* clang-format off */
#include "ui_datagrid_base.h"
#include "ui_error.h"
#include "ui_table_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/**
 * @enum md3_table_density
 * @brief Density metrics for Material 3 Table rows.
 */
enum md3_table_density {
  MD3_TABLE_DENSITY_DENSE = 0,  /**< 40dp row height */
  MD3_TABLE_DENSITY_NORMAL = 1, /**< 52dp row height */
  MD3_TABLE_DENSITY_RELAXED = 2 /**< 64dp row height */
};

/**
 * @struct md3_table
 * @brief Material 3 Data Table component wrapping ui_table_base and
 * ui_datagrid_base.
 */
struct md3_table {
  struct ui_table_base *table_base;       /**< Underlying table base widget. */
  struct ui_datagrid_base *datagrid_base; /**< Underlying datagrid base. */
  enum md3_table_density density;         /**< Row density setting. */
  int sticky_header;              /**< Non-zero when header is sticky. */
  int sticky_first_column;        /**< Non-zero when col 0 is sticky. */
  int sticky_last_column;         /**< Non-zero when last col sticky. */
  int is_selectable;              /**< Non-zero when rows selectable. */
  int glassmorphism_enabled;      /**< Non-zero for header blur. */
  int virtual_scroll_enabled;     /**< Non-zero for virtual scroll. */
  size_t virtual_viewport_height; /**< Viewport height in pixels. */
  int horizontal_scroll_enabled;  /**< Non-zero for horizontal scroll. */
  size_t hovered_row;             /**< Currently hovered row index. */
  int has_hovered_row;            /**< Non-zero when a row is hovered. */
  size_t selected_rows[64];       /**< Selected row indices. */
  size_t selected_count;          /**< Count of selected rows. */
  size_t expanded_rows[64];       /**< Expanded detail row indices. */
  size_t expanded_count;          /**< Count of expanded rows. */
  size_t total_rows;              /**< Total rows reported by model. */
};

/**
 * @brief Creates a Material 3 Data Table.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_table Pointer to receive allocated table.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_create(struct ui_engine *engine, struct md3_table **out_table);

/**
 * @brief Destroys a Material 3 Data Table.
 *
 * @param table Table instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_destroy(struct md3_table *table);

/**
 * @brief Configures row density metrics for the table.
 *
 * @param table Table instance.
 * @param density Target density (Dense, Normal, Relaxed).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_density(struct md3_table *table, enum md3_table_density density);

/**
 * @brief Retrieves row height in DP corresponding to current density.
 *
 * @param table Table instance.
 * @param out_height_dp Pointer to receive row height in DP.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_get_row_height(const struct md3_table *table, float *out_height_dp);

/**
 * @brief Sets the data model for the table.
 *
 * @param table Table instance.
 * @param model Data model supplying row/col counts and render callbacks.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_table_set_model(
    struct md3_table *table, const struct ui_table_model *model);

/**
 * @brief Enables or disables sticky column header behavior.
 *
 * @param table Table instance.
 * @param sticky 1 to enable sticky header, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_sticky_header(struct md3_table *table, int sticky);

/**
 * @brief Enables or disables sticky first column behavior.
 *
 * @param table Table instance.
 * @param sticky 1 to enable sticky first column, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_sticky_first_column(struct md3_table *table, int sticky);

/**
 * @brief Enables or disables sticky last column behavior.
 *
 * @param table Table instance.
 * @param sticky 1 to enable sticky last column, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_sticky_last_column(struct md3_table *table, int sticky);

/**
 * @brief Sets row selection mode on or off.
 *
 * @param table Table instance.
 * @param selectable 1 to enable selection checkboxes, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_selectable(struct md3_table *table, int selectable);

/**
 * @brief Selects or deselects a specific row index.
 *
 * @param table Table instance.
 * @param row_index Zero-based row index.
 * @param selected 1 to select, 0 to deselect.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_select_row(struct md3_table *table, size_t row_index, int selected);

/**
 * @brief Queries whether a specific row index is selected.
 *
 * @param table Table instance.
 * @param row_index Zero-based row index.
 * @param out_selected Pointer to receive 1 if selected, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_table_is_row_selected(
    const struct md3_table *table, size_t row_index, int *out_selected);

/**
 * @brief Selects or deselects all rows in the table.
 *
 * @param table Table instance.
 * @param selected 1 to select all, 0 to deselect all.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_select_all(struct md3_table *table, int selected);

/**
 * @brief Retrieves aggregate selection state (all selected vs indeterminate).
 *
 * @param table Table instance.
 * @param out_all_selected Pointer to receive 1 if all rows selected, 0
 * otherwise.
 * @param out_indeterminate Pointer to receive 1 if partially selected.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_get_selection_state(const struct md3_table *table,
                              int *out_all_selected, int *out_indeterminate);

/**
 * @brief Updates the actively hovered row for state layer highlight.
 *
 * @param table Table instance.
 * @param row_index Zero-based row index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_hovered_row(struct md3_table *table, size_t row_index);

/**
 * @brief Configures virtual scroll mode for large row sets.
 *
 * @param table Table instance.
 * @param enabled 1 to enable virtual scrolling, 0 to disable.
 * @param viewport_height Height in pixels of visible viewport.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_table_set_virtual_scroll(
    struct md3_table *table, int enabled, size_t viewport_height);

/**
 * @brief Enables or disables horizontal scrolling for overflow columns.
 *
 * @param table Table instance.
 * @param enabled 1 to enable horizontal scroll container, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_horizontal_scroll(struct md3_table *table, int enabled);

/**
 * @brief Enables or disables Expressive glassmorphism backdrop blur on sticky
 * header.
 *
 * @param table Table instance.
 * @param enabled 1 to enable glassmorphism blur, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_set_glassmorphism(struct md3_table *table, int enabled);

/**
 * @brief Toggles expandable detail row drawer for a given row index.
 *
 * @param table Table instance.
 * @param row_index Zero-based row index.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_table_toggle_row_expansion(struct md3_table *table, size_t row_index);

/**
 * @brief Queries whether a specific row index has its detail drawer expanded.
 *
 * @param table Table instance.
 * @param row_index Zero-based row index.
 * @param out_expanded Pointer to receive 1 if expanded, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_table_is_row_expanded(
    const struct md3_table *table, size_t row_index, int *out_expanded);

/**
 * @brief Interactively resizes a column width with spring settle snap.
 *
 * @param table Table instance.
 * @param col_index Column index to resize.
 * @param new_width Target width in pixels.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_table_resize_column(
    struct md3_table *table, size_t col_index, float new_width);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_TABLE_H */
