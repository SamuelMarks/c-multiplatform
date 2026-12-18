/**
 * @file md3_tree.h
 * @brief Material 3 & Expressive Hierarchical Tree component (wrapping
 * ui_tree_base).
 */

#ifndef MATERIAL3_MD3_TREE_H
#define MATERIAL3_MD3_TREE_H

/* clang-format off */
#include "ui_error.h"
#include "ui_tree_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/**
 * @struct md3_tree
 * @brief Material 3 Hierarchical Tree component wrapping ui_tree_base.
 */
struct md3_tree {
  struct ui_tree_base *base;         /**< Underlying tree base widget. */
  const struct ui_tree_model *model; /**< Active tree data model. */
  float indent_px;                   /**< Child indentation step in pixels. */
  int guide_lines_enabled;           /**< Non-zero for vertical guide lines. */
  int multi_select;                  /**< Non-zero for multi-selection mode. */
  int virtual_scroll_enabled;        /**< Non-zero for virtual scrolling. */
  int is_expressive;                 /**< Non-zero for Expressive animations. */
  void *expanded_nodes[128];         /**< Expanded node identifiers. */
  size_t expanded_count;             /**< Number of expanded nodes. */
  void *selected_nodes[128];         /**< Selected node identifiers. */
  size_t selected_count;             /**< Number of selected nodes. */
  void *checked_nodes[128];          /**< Checkbox-tracked node identifiers. */
  int checked_states[128];           /**< Tri-state values (0, 1, 2). */
  size_t checked_count;              /**< Number of checkbox-tracked nodes. */
};

/**
 * @brief Creates a Material 3 Hierarchical Tree.
 *
 * @param engine Pointer to ui_engine instance.
 * @param model Data model providing tree structure and rendering callbacks.
 * @param out_tree Pointer to receive allocated tree.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_create(struct ui_engine *engine, const struct ui_tree_model *model,
                struct md3_tree **out_tree);

/**
 * @brief Destroys a Material 3 Tree.
 *
 * @param tree Tree instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_destroy(struct md3_tree *tree);

/**
 * @brief Sets expansion state for a node in the tree.
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @param expanded 1 to expand, 0 to collapse.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_set_node_expanded(struct md3_tree *tree, void *node_id, int expanded);

/**
 * @brief Queries expansion state for a node in the tree.
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @param out_expanded Pointer to receive 1 if expanded, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_is_node_expanded(
    const struct md3_tree *tree, void *node_id, int *out_expanded);

/**
 * @brief Toggles expansion state for a node.
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_toggle_node_expanded(struct md3_tree *tree, void *node_id);

/**
 * @brief Configures child indentation step in pixels.
 *
 * @param tree Tree instance.
 * @param indent_px Indentation width in pixels.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_set_indent(struct md3_tree *tree, float indent_px);

/**
 * @brief Gets configured child indentation step.
 *
 * @param tree Tree instance.
 * @param out_indent_px Pointer to receive indentation width in pixels.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_get_indent(const struct md3_tree *tree, float *out_indent_px);

/**
 * @brief Enables or disables vertical indentation guide lines.
 *
 * @param tree Tree instance.
 * @param enabled 1 to enable guide lines, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_set_guide_lines(struct md3_tree *tree, int enabled);

/**
 * @brief Selects or deselects a node.
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @param selected 1 to select, 0 to deselect.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_select_node(struct md3_tree *tree, void *node_id, int selected);

/**
 * @brief Queries selection state for a node.
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @param out_selected Pointer to receive 1 if selected, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_is_node_selected(
    const struct md3_tree *tree, void *node_id, int *out_selected);

/**
 * @brief Configures single vs multi-selection mode.
 *
 * @param tree Tree instance.
 * @param multi_select 1 for multi-select, 0 for single-select.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_set_multi_select(struct md3_tree *tree, int multi_select);

/**
 * @brief Sets tri-state checkbox state for a tree node (0=unchecked, 1=checked,
 * 2=indeterminate).
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @param state Checked state.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_set_node_checked_state(
    struct md3_tree *tree, void *node_id, int state);

/**
 * @brief Queries tri-state checkbox state for a tree node.
 *
 * @param tree Tree instance.
 * @param node_id Opaque node identifier.
 * @param out_state Pointer to receive state (0=unchecked, 1=checked,
 * 2=indeterminate).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_tree_get_node_checked_state(
    const struct md3_tree *tree, void *node_id, int *out_state);

/**
 * @brief Enables or disables virtual scrolling for large tree hierarchies.
 *
 * @param tree Tree instance.
 * @param enabled 1 to enable virtual scrolling, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_set_virtual_scroll(struct md3_tree *tree, int enabled);

/**
 * @brief Enables or disables Expressive pill active highlights and accordion
 * animations.
 *
 * @param tree Tree instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_tree_set_expressive(struct md3_tree *tree, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_TREE_H */
