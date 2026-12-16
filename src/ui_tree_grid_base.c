/**
 * @file ui_tree_grid_base.c
 * @brief Implementation of the tree grid base component.
 */

/* clang-format off */
#include "ui_tree_grid_base.h"
#include "ui_component.h"
#include "ui_dom_node.h"
#include <stdlib.h>
#include <string.h>
#include "ui_internal_mem.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_tree_grid_mock_fail = 0;

/**
 * @brief mock_tree_grid_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t mock_tree_grid_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_tree_grid_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_tree_grid_component_destroy
/** @endcond */
#endif

/** @brief internal */
#define MAX_EXPANDED_NODES 256

/**
 * @struct ui_tree_grid_base
 * @struct ui_tree_grid_base
 * @brief Internal state for the tree grid base component.
 */
struct ui_tree_grid_base {
  struct ui_component *component;  /**< component */
  struct ui_tree_grid_model model; /**< model */

  void *expanded_nodes[MAX_EXPANDED_NODES]; /**< expanded_nodes */
  size_t expanded_count;                    /**< expanded_count */

  void *active_node; /**< active_node */
  size_t active_col; /**< active_col */
};

/** @brief ui_tree_grid_base_create function. */
ui_error_t ui_tree_grid_base_create(struct ui_tree_grid_base **out_tree_grid,
                                    const struct ui_tree_grid_model *model) {
  struct ui_tree_grid_base *tree_grid = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_tree_grid || !model) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tree_grid = (struct ui_tree_grid_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_tree_grid_base));
  if (!tree_grid) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(tree_grid, 0, sizeof(struct ui_tree_grid_base));
  tree_grid->model = *model;

  rc = ui_component_create(&tree_grid->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_tree_grid = tree_grid;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(tree_grid);
  return rc;
}

/** @brief ui_tree_grid_base_destroy function. */
ui_error_t ui_tree_grid_base_destroy(struct ui_tree_grid_base *tree_grid) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!tree_grid) {
    return UI_ERROR_NONE;
  }
  tree_grid->active_node = NULL;
  tree_grid->expanded_count = 0;
  if (tree_grid->component) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_component_destroy(tree_grid->component));
  }
  C_MULTIPLATFORM_FREE(tree_grid);
  return rc;
}

/** @brief ui_tree_grid_base_get_component function. */
ui_error_t
ui_tree_grid_base_get_component(struct ui_tree_grid_base *tree_grid,
                                struct ui_component **out_component) {
  if (!tree_grid || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = tree_grid->component;
  return UI_ERROR_NONE;
}

/** @brief ui_tree_grid_base_is_expanded function. */
ui_error_t
ui_tree_grid_base_is_expanded(const struct ui_tree_grid_base *tree_grid,
                              void *node_id, int *out_is_expanded) {
  size_t i;

#ifdef UI_TEST_MOCK_ALLOC
  if (g_tree_grid_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
#endif

  if (!tree_grid || !out_is_expanded) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_is_expanded = 0;
  for (i = 0; i < tree_grid->expanded_count; i++) {
    if (tree_grid->expanded_nodes[i] == node_id) {
      *out_is_expanded = 1;
      break;
    }
  }

  return UI_ERROR_NONE;
}

/** @brief ui_tree_grid_base_set_expanded function. */
ui_error_t ui_tree_grid_base_set_expanded(struct ui_tree_grid_base *tree_grid,
                                          void *node_id, int expanded) {
  int currently_expanded = 0;
  size_t i;
  ui_error_t rc;

  if (!tree_grid || !node_id) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_tree_grid_base_is_expanded(tree_grid, node_id, &currently_expanded);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (expanded && !currently_expanded) {
    if (tree_grid->expanded_count < MAX_EXPANDED_NODES) {
      tree_grid->expanded_nodes[tree_grid->expanded_count++] = node_id;
    } else {
      return UI_ERROR_OUT_OF_BOUNDS;
    }
  } else if (!expanded && currently_expanded) {
    size_t new_count = 0;
    for (i = 0; i < tree_grid->expanded_count; i++) {
      if (tree_grid->expanded_nodes[i] != node_id) {
        tree_grid->expanded_nodes[new_count++] = tree_grid->expanded_nodes[i];
      }
    }
    tree_grid->expanded_count = new_count;
  }

  return UI_ERROR_NONE;
}

/** @brief ui_tree_grid_base_toggle_node function. */
ui_error_t ui_tree_grid_base_toggle_node(struct ui_tree_grid_base *tree_grid,
                                         void *node_id) {
  int expanded = 0;
  ui_error_t rc;

  rc = ui_tree_grid_base_is_expanded(tree_grid, node_id, &expanded);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_tree_grid_base_set_expanded(tree_grid, node_id, !expanded);
}

/** @brief ui_tree_grid_base_handle_key_event function. */
ui_error_t
ui_tree_grid_base_handle_key_event(struct ui_tree_grid_base *tree_grid,
                                   const struct ui_keyboard_event *event) {
  ui_error_t rc;

  if (!tree_grid || !event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Real navigation logic would locate the node in the flattened visible list
   * and move 2D focus based on active_col and active_node. */

  if (event->key_code == UI_KEY_RIGHT) {
    if (tree_grid->active_node) {
      int expanded = 0;
      rc = ui_tree_grid_base_is_expanded(tree_grid, tree_grid->active_node,
                                         &expanded);
      if (rc != UI_ERROR_NONE)
        return rc;
      if (!expanded) {
        return ui_tree_grid_base_set_expanded(tree_grid, tree_grid->active_node,
                                              1);
      } else {
        /* If already expanded, might move focus to first child or next column
         */
        tree_grid->active_col++;
      }
    }
  } else if (event->key_code == UI_KEY_LEFT) {
    if (tree_grid->active_node) {
      int expanded = 0;
      rc = ui_tree_grid_base_is_expanded(tree_grid, tree_grid->active_node,
                                         &expanded);
      if (rc != UI_ERROR_NONE)
        return rc;
      if (expanded) {
        return ui_tree_grid_base_set_expanded(tree_grid, tree_grid->active_node,
                                              0);
      } else {
        /* Move focus to parent or prev col */
        if (tree_grid->active_col > 0)
          tree_grid->active_col--;
      }
    }
  }

  return UI_ERROR_NONE;
}

/** @brief ui_tree_grid_base_render function. */
ui_error_t ui_tree_grid_base_render(struct ui_tree_grid_base *tree_grid,
                                    struct ui_dom_node *container) {
  if (!tree_grid || !container) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Rendering recursion would go here. */

  return ui_dom_node_set_attribute(container, "role", "treegrid");
}
