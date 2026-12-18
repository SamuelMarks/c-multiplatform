/**
 * @file md3_tree.c
 * @brief Implementation of Material 3 Hierarchical Tree component.
 */

/* clang-format off */
#include "material3/md3_tree.h"
#include "material3/md3_data_hierarchy_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_tree_base_create.
 * @param out Output tree pointer.
 * @param m Tree model.
 * @return ui_error_t result code.
 */
static ui_error_t mock_tree_base_create(struct ui_tree_base **out,
                                        const struct ui_tree_model *m) {
  if (g_md3_data_hierarchy_mock_fail == 19) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_tree_base_create(out, m);
}

/**
 * @brief Mock for ui_tree_base_destroy.
 * @param b Tree pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_tree_base_destroy(struct ui_tree_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_data_hierarchy_mock_fail == 20) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_tree_base_destroy)(b));
}

/** @cond */
#undef ui_tree_base_create
#define ui_tree_base_create mock_tree_base_create
#undef ui_tree_base_destroy
#define ui_tree_base_destroy mock_tree_base_destroy
/** @endcond */

/** @brief Global default tree model instance for mock tests. */
struct ui_tree_model g_default_tree_model;
/** @cond */
#define s_default_tree_model g_default_tree_model
/** @endcond */
#else
/** @brief Default fallback tree model when partial or NULL model supplied. */
static struct ui_tree_model s_default_tree_model;
#endif

/**
 * @brief Default tree root count callback returning 0.
 * @param user_data Optional user context.
 * @return Always 0.
 */
static size_t get_md3_default_tree_root_count(void *user_data) {
  if (user_data != NULL) {
    return 0;
  }
  return 0;
}

/**
 * @brief Default tree root node lookup callback returning NULL.
 * @param index Root node index.
 * @param user_data Optional user context.
 * @return Always NULL.
 */
static void *get_md3_default_tree_root_node(size_t index, void *user_data) {
  if (index > 0 || user_data != NULL) {
    return NULL;
  }
  return NULL;
}

/**
 * @brief Default tree parent lookup callback returning NULL.
 * @param node Child node pointer.
 * @param user_data Optional user context.
 * @return Always NULL.
 */
static void *get_md3_default_tree_parent(void *node, void *user_data) {
  if (node != NULL || user_data != NULL) {
    return NULL;
  }
  return NULL;
}

/**
 * @brief Default tree child count callback returning 0.
 * @param node Parent node pointer.
 * @param user_data Optional user context.
 * @return Always 0.
 */
static size_t get_md3_default_tree_child_count(void *node, void *user_data) {
  if (node != NULL || user_data != NULL) {
    return 0;
  }
  return 0;
}

/**
 * @brief Default tree child lookup callback returning NULL.
 * @param node Parent node pointer.
 * @param index Zero-based child index.
 * @param user_data Optional user context.
 * @return Always NULL.
 */
static void *get_md3_default_tree_child(void *node, size_t index,
                                        void *user_data) {
  if (node != NULL || index > 0 || user_data != NULL) {
    return NULL;
  }
  return NULL;
}

/**
 * @brief Default tree node DOM renderer callback.
 * @param node Tree node identifier.
 * @param dom_node Target DOM node.
 * @param user_data Optional user context.
 * @return UI_ERROR_NONE.
 */
static ui_error_t md3_default_tree_render(void *node,
                                          struct ui_dom_node *dom_node,
                                          void *user_data) {
  if (node != NULL || dom_node != NULL || user_data != NULL) {
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_create(struct ui_engine *engine,
                           const struct ui_tree_model *model,
                           struct md3_tree **out_tree) {
  struct md3_tree *t;
  const struct ui_tree_model *effective_model = model;
  ui_error_t rc;

  if (engine == NULL || out_tree == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  t = (struct md3_tree *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_tree));
  if (t == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(t, 0, sizeof(struct md3_tree));

  if (model == NULL || !model->get_root_count || !model->get_root_node ||
      !model->get_parent || !model->get_child_count || !model->get_child ||
      !model->render_node) {
    s_default_tree_model.get_root_count = (model && model->get_root_count)
                                              ? model->get_root_count
                                              : get_md3_default_tree_root_count;
    s_default_tree_model.get_root_node = (model && model->get_root_node)
                                             ? model->get_root_node
                                             : get_md3_default_tree_root_node;
    s_default_tree_model.get_parent = (model && model->get_parent)
                                          ? model->get_parent
                                          : get_md3_default_tree_parent;
    s_default_tree_model.get_child_count =
        (model && model->get_child_count) ? model->get_child_count
                                          : get_md3_default_tree_child_count;
    s_default_tree_model.get_child = (model && model->get_child)
                                         ? model->get_child
                                         : get_md3_default_tree_child;
    s_default_tree_model.render_node = (model && model->render_node)
                                           ? model->render_node
                                           : md3_default_tree_render;
    s_default_tree_model.user_data = model ? model->user_data : NULL;
    effective_model = &s_default_tree_model;
  }

  rc = ui_tree_base_create(&t->base, effective_model);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(t);
    return rc;
  }

  t->model = effective_model;
  t->indent_px = 24.0f;
  t->guide_lines_enabled = 1;
  t->multi_select = 0;
  t->virtual_scroll_enabled = 0;
  t->is_expressive = 0;
  t->expanded_count = 0;
  t->selected_count = 0;
  t->checked_count = 0;

  *out_tree = t;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_destroy(struct md3_tree *tree) {
  ui_error_t rc = UI_ERROR_NONE;

  if (tree == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (tree->base != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_tree_base_destroy(tree->base));
    tree->base = NULL;
  }

  C_MULTIPLATFORM_FREE(tree);
  return rc;
}

ui_error_t md3_tree_set_node_expanded(struct md3_tree *tree, void *node_id,
                                      int expanded) {
  size_t i;
  int found = 0;
  size_t found_idx = 0;

  if (tree == NULL || node_id == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < tree->expanded_count; ++i) {
    if (tree->expanded_nodes[i] == node_id) {
      found = 1;
      found_idx = i;
      break;
    }
  }

  if (expanded && !found) {
    if (tree->expanded_count < 128) {
      tree->expanded_nodes[tree->expanded_count++] = node_id;
    }
  } else if (!expanded && found) {
    for (i = found_idx; i + 1 < tree->expanded_count; ++i) {
      tree->expanded_nodes[i] = tree->expanded_nodes[i + 1];
    }
    tree->expanded_count--;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_is_node_expanded(const struct md3_tree *tree, void *node_id,
                                     int *out_expanded) {
  size_t i;

  if (tree == NULL || node_id == NULL || out_expanded == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_expanded = 0;
  for (i = 0; i < tree->expanded_count; ++i) {
    if (tree->expanded_nodes[i] == node_id) {
      *out_expanded = 1;
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_toggle_node_expanded(struct md3_tree *tree, void *node_id) {
  int is_exp = 0;
  ui_error_t rc;

  rc = md3_tree_is_node_expanded(tree, node_id, &is_exp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return md3_tree_set_node_expanded(tree, node_id, is_exp ? 0 : 1);
}

ui_error_t md3_tree_set_indent(struct md3_tree *tree, float indent_px) {
  if (tree == NULL || indent_px < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tree->indent_px = indent_px;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_get_indent(const struct md3_tree *tree,
                               float *out_indent_px) {
  if (tree == NULL || out_indent_px == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_indent_px = tree->indent_px;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_set_guide_lines(struct md3_tree *tree, int enabled) {
  if (tree == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tree->guide_lines_enabled = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_select_node(struct md3_tree *tree, void *node_id,
                                int selected) {
  size_t i;
  int found = 0;
  size_t found_idx = 0;

  if (tree == NULL || node_id == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < tree->selected_count; ++i) {
    if (tree->selected_nodes[i] == node_id) {
      found = 1;
      found_idx = i;
      break;
    }
  }

  if (selected && !found) {
    if (!tree->multi_select) {
      tree->selected_count = 0;
    }
    if (tree->selected_count < 128) {
      tree->selected_nodes[tree->selected_count++] = node_id;
    }
  } else if (!selected && found) {
    for (i = found_idx; i + 1 < tree->selected_count; ++i) {
      tree->selected_nodes[i] = tree->selected_nodes[i + 1];
    }
    tree->selected_count--;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_is_node_selected(const struct md3_tree *tree, void *node_id,
                                     int *out_selected) {
  size_t i;

  if (tree == NULL || node_id == NULL || out_selected == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_selected = 0;
  for (i = 0; i < tree->selected_count; ++i) {
    if (tree->selected_nodes[i] == node_id) {
      *out_selected = 1;
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_set_multi_select(struct md3_tree *tree, int multi_select) {
  if (tree == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tree->multi_select = multi_select ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_set_node_checked_state(struct md3_tree *tree, void *node_id,
                                           int state) {
  size_t i;

  if (tree == NULL || node_id == NULL || state < 0 || state > 2) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < tree->checked_count; ++i) {
    if (tree->checked_nodes[i] == node_id) {
      tree->checked_states[i] = state;
      return UI_ERROR_NONE;
    }
  }

  if (tree->checked_count < 128) {
    tree->checked_nodes[tree->checked_count] = node_id;
    tree->checked_states[tree->checked_count] = state;
    tree->checked_count++;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_get_node_checked_state(const struct md3_tree *tree,
                                           void *node_id, int *out_state) {
  size_t i;

  if (tree == NULL || node_id == NULL || out_state == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_state = 0;
  for (i = 0; i < tree->checked_count; ++i) {
    if (tree->checked_nodes[i] == node_id) {
      *out_state = tree->checked_states[i];
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_set_virtual_scroll(struct md3_tree *tree, int enabled) {
  if (tree == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tree->virtual_scroll_enabled = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_set_expressive(struct md3_tree *tree, int enabled) {
  if (tree == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tree->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
