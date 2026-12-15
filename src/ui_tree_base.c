/**
 * @file ui_tree_base.c
 * @brief Implementation of the tree base component.
 */

/* clang-format off */
#include "ui_tree_base.h"
#include "ui_internal_mem.h"
#include "ui_dom_node.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#ifdef UI_TEST_MOCK_ALLOC
int g_tree_base_mock_fail = 0;

/** @brief Countdown flag for failing mock_tree_dom_node_append_child. */
int g_tree_append_countdown = -1;

/**
 * @brief Mock dom node append child for error injection.
 * @param parent Parent node.
 * @param child Child node.
 * @return Return value.
 */
static ui_error_t mock_tree_dom_node_append_child(struct ui_dom_node *parent,
                                                  struct ui_dom_node *child) {
  if (g_tree_base_mock_fail == 311) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_tree_append_countdown == 0) {
    g_tree_append_countdown = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_tree_append_countdown > 0) {
    g_tree_append_countdown--;
  }
  return ui_dom_node_append_child(parent, child);
}
/** @cond */
#define ui_dom_node_append_child mock_tree_dom_node_append_child
/** @endcond */

/**
 * @brief Mock selection model is selected for error injection.
 * @param model Selection model.
 * @param id Item ID.
 * @param out_is_selected Output pointer.
 * @return Return value.
 */
static ui_error_t
mock_tree_selection_model_is_selected(const struct ui_selection_model *model,
                                      void *id, int *out_is_selected) {
  if (g_tree_base_mock_fail == 411) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_selection_model_is_selected(model, id, out_is_selected);
}
/** @cond */
#define ui_selection_model_is_selected mock_tree_selection_model_is_selected
/** @endcond */

/**
 * @brief Mock is_expanded internal wrapper.
 * @param tree Tree pointer.
 * @param node_id Node identifier.
 * @param out_is_expanded Output is_expanded flag.
 * @return Return value.
 */
static ui_error_t
tree_base_is_expanded_internal(const struct ui_tree_base *tree, void *node_id,
                               int *out_is_expanded) {
  if (g_tree_base_mock_fail == 101) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_tree_base_is_expanded(tree, node_id, out_is_expanded);
}

/**
 * @brief Mock set_expanded internal wrapper.
 * @param tree Tree pointer.
 * @param node_id Node identifier.
 * @param expanded Expanded flag.
 * @return Return value.
 */
static ui_error_t tree_base_set_expanded_internal(struct ui_tree_base *tree,
                                                  void *node_id, int expanded) {
  if (g_tree_base_mock_fail == 102) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_tree_base_set_expanded(tree, node_id, expanded);
}

/**
 * @brief Mock get_node_index internal wrapper.
 * @param tree Tree pointer.
 * @param parent Parent node.
 * @param node Node identifier.
 * @param out_index Output index pointer.
 * @return Return value.
 */
static ui_error_t tree_base_get_node_index_internal(struct ui_tree_base *tree,
                                                    void *parent, void *node,
                                                    size_t *out_index);

/**
 * @brief Mock get_next_visible_node internal wrapper.
 * @param tree Tree pointer.
 * @param node Node identifier.
 * @param out_next Output next node pointer.
 * @return Return value.
 */
static ui_error_t
tree_base_get_next_visible_node_internal(struct ui_tree_base *tree, void *node,
                                         void **out_next);

/**
 * @brief Mock get_prev_visible_node internal wrapper.
 * @param tree Tree pointer.
 * @param node Node identifier.
 * @param out_prev Output prev node pointer.
 * @return Return value.
 */
static ui_error_t
tree_base_get_prev_visible_node_internal(struct ui_tree_base *tree, void *node,
                                         void **out_prev);
#else
/** @brief tree_base_is_expanded_internal macro definition. */
#define tree_base_is_expanded_internal ui_tree_base_is_expanded
/** @brief tree_base_set_expanded_internal macro definition. */
#define tree_base_set_expanded_internal ui_tree_base_set_expanded
/** @brief tree_base_get_node_index_internal macro definition. */
#define tree_base_get_node_index_internal get_node_index
/** @brief tree_base_get_next_visible_node_internal macro definition. */
#define tree_base_get_next_visible_node_internal get_next_visible_node
/** @brief tree_base_get_prev_visible_node_internal macro definition. */
#define tree_base_get_prev_visible_node_internal get_prev_visible_node
#endif

/**
 * @struct ui_tree_base
 * @struct ui_tree_base
 * @brief Internal state for the tree base component.
 */
struct ui_tree_base {
  struct ui_tree_model model;                 /**< model */
  void **expanded_nodes;                      /**< expanded_nodes */
  size_t num_expanded;                        /**< num_expanded */
  size_t expanded_cap;                        /**< expanded_cap */
  void *active_node;                          /**< active_node */
  struct ui_selection_model *selection_model; /**< selection_model */
  struct ui_computed *data_signal;            /**< data_signal */
};

/** @brief ui_tree_base_create function. */
ui_error_t ui_tree_base_create(struct ui_tree_base **out_tree,
                               const struct ui_tree_model *model) {
  struct ui_tree_base *tree = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_tree || !model || !model->get_root_count || !model->get_root_node ||
      !model->get_parent || !model->get_child_count || !model->get_child ||
      !model->render_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tree = (struct ui_tree_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_tree_base));
  if (!tree)
    return UI_ERROR_OUT_OF_MEMORY;

  memset(tree, 0, sizeof(struct ui_tree_base));
  tree->model = *model;

  rc = ui_selection_model_create(&tree->selection_model);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_tree = tree;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(tree);
  return rc;
}

/** @brief ui_tree_base_destroy function. */
ui_error_t ui_tree_base_destroy(struct ui_tree_base *tree) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!tree)
    return UI_ERROR_NONE;

  tree->active_node = NULL;
  tree->data_signal = NULL;

  if (tree->selection_model) {
    rc = ui_error_coalesce_destroy(
        rc, ui_selection_model_destroy(tree->selection_model));
  }
  if (tree->expanded_nodes) {
    C_MULTIPLATFORM_FREE(tree->expanded_nodes);
  }
  C_MULTIPLATFORM_FREE(tree);
  return rc;
}

/** @brief ui_tree_base_get_selection_model function. */
ui_error_t
ui_tree_base_get_selection_model(struct ui_tree_base *tree,
                                 struct ui_selection_model **out_model) {
  if (!tree || !out_model) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_model = tree->selection_model;
  return UI_ERROR_NONE;
}

/** @brief ui_tree_base_is_expanded function. */
ui_error_t ui_tree_base_is_expanded(const struct ui_tree_base *tree,
                                    void *node_id, int *out_is_expanded) {
  size_t i;
  if (!tree || !node_id || !out_is_expanded)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_is_expanded = 0;
  for (i = 0; i < tree->num_expanded; i++) {
    if (tree->expanded_nodes[i] == node_id) {
      *out_is_expanded = 1;
      return UI_ERROR_NONE;
    }
  }
  return UI_ERROR_NONE;
}

/** @brief ui_tree_base_set_expanded function. */
ui_error_t ui_tree_base_set_expanded(struct ui_tree_base *tree, void *node_id,
                                     int expanded) {
  size_t i;
  int currently_expanded;
  ui_error_t rc;

  if (!tree || !node_id)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = tree_base_is_expanded_internal(tree, node_id, &currently_expanded);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (expanded) {
    if (!currently_expanded) {
      if (tree->num_expanded >= tree->expanded_cap) {
        size_t new_cap = tree->expanded_cap == 0 ? 8 : tree->expanded_cap * 2;
        void **new_arr = (void **)C_MULTIPLATFORM_REALLOC(
            tree->expanded_nodes, (size_t)new_cap * sizeof(void *));
        if (!new_arr)
          return UI_ERROR_OUT_OF_MEMORY;
        tree->expanded_nodes = new_arr;
        tree->expanded_cap = new_cap;
      }
      tree->expanded_nodes[tree->num_expanded++] = node_id;
    }
  } else {
    if (currently_expanded) {
      for (i = 0;; i++) {
        if (tree->expanded_nodes[i] == node_id) {
          tree->expanded_nodes[i] =
              tree->expanded_nodes[tree->num_expanded - 1];
          tree->num_expanded--;
          break;
        }
      }
    }
  }

  return UI_ERROR_NONE;
}

/** @brief ui_tree_base_toggle_node function. */
ui_error_t ui_tree_base_toggle_node(struct ui_tree_base *tree, void *node_id) {
  int is_expanded = 0;
  ui_error_t rc;

  if (!tree || !node_id)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = tree_base_is_expanded_internal(tree, node_id, &is_expanded);
  if (rc != UI_ERROR_NONE)
    return rc;

  return tree_base_set_expanded_internal(tree, node_id, !is_expanded);
}

/** @brief ui_tree_base_set_active_node function. */
ui_error_t ui_tree_base_set_active_node(struct ui_tree_base *tree,
                                        void *node_id) {
  if (!tree)
    return UI_ERROR_INVALID_ARGUMENT;
  tree->active_node = node_id;
  return UI_ERROR_NONE;
}

/** @brief ui_tree_base_get_active_node function. */
ui_error_t ui_tree_base_get_active_node(const struct ui_tree_base *tree,
                                        void **out_node) {
  if (!tree || !out_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_node = tree->active_node;
  return UI_ERROR_NONE;
}

/**
 * @brief Helper to find a node's index among its siblings.
 * @param tree The tree instance.
 * @param parent The parent node identifier.
 * @param node The node identifier to find.
 * @param out_index Pointer to receive the 0-based index of the node, or 0 if
 * not found.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t get_node_index(struct ui_tree_base *tree, void *parent,
                                 void *node, size_t *out_index) {
  size_t count;
  size_t i;

  *out_index = 0;
  count = parent ? tree->model.get_child_count(parent, tree->model.user_data)
                 : tree->model.get_root_count(tree->model.user_data);
  for (i = 0; i < count; i++) {
    void *sib = parent ? tree->model.get_child(parent, i, tree->model.user_data)
                       : tree->model.get_root_node(i, tree->model.user_data);
    if (sib == node) {
      *out_index = i;
      return UI_ERROR_NONE;
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the next visible node in a pre-order traversal.
 * @param tree The tree instance.
 * @param node The current node identifier.
 * @param out_next Pointer to receive the next visible node, or NULL if none.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t get_next_visible_node(struct ui_tree_base *tree, void *node,
                                        void **out_next) {
  void *parent;
  size_t idx, count;
  int is_expanded = 0;
  ui_error_t rc;

  *out_next = NULL;

  rc = tree_base_is_expanded_internal(tree, node, &is_expanded);
  if (rc != UI_ERROR_NONE)
    return rc;
  if (is_expanded &&
      tree->model.get_child_count(node, tree->model.user_data) > 0) {
    *out_next = tree->model.get_child(node, 0, tree->model.user_data);
    return UI_ERROR_NONE;
  }

  while (node) {
    parent = tree->model.get_parent(node, tree->model.user_data);
    rc = tree_base_get_node_index_internal(tree, parent, node, &idx);
    if (rc != UI_ERROR_NONE)
      return rc;
    count = parent ? tree->model.get_child_count(parent, tree->model.user_data)
                   : tree->model.get_root_count(tree->model.user_data);

    if (idx + 1 < count) {
      *out_next =
          parent ? tree->model.get_child(parent, idx + 1, tree->model.user_data)
                 : tree->model.get_root_node(idx + 1, tree->model.user_data);
      return UI_ERROR_NONE;
    }
    node = parent;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the previous visible node in a pre-order traversal.
 * @param tree The tree instance.
 * @param node The current node identifier.
 * @param out_prev Pointer to receive the previous visible node, or NULL if
 * none.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t get_prev_visible_node(struct ui_tree_base *tree, void *node,
                                        void **out_prev) {
  void *parent;
  size_t idx;
  ui_error_t rc;

  *out_prev = NULL;

  parent = tree->model.get_parent(node, tree->model.user_data);
  rc = tree_base_get_node_index_internal(tree, parent, node, &idx);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (idx > 0) {
    void *prev_sib =
        parent ? tree->model.get_child(parent, idx - 1, tree->model.user_data)
               : tree->model.get_root_node(idx - 1, tree->model.user_data);

    for (;;) {
      int is_expanded = 0;
      rc = tree_base_is_expanded_internal(tree, prev_sib, &is_expanded);
      if (rc != UI_ERROR_NONE)
        return rc;
      if (is_expanded &&
          tree->model.get_child_count(prev_sib, tree->model.user_data) > 0) {
        size_t count =
            tree->model.get_child_count(prev_sib, tree->model.user_data);
        prev_sib =
            tree->model.get_child(prev_sib, count - 1, tree->model.user_data);
      } else {
        break;
      }
    }
    *out_prev = prev_sib;
    return UI_ERROR_NONE;
  }
  *out_prev = parent;
  return UI_ERROR_NONE;
}

/** @brief ui_tree_base_handle_key_event function. */
ui_error_t
ui_tree_base_handle_key_event(struct ui_tree_base *tree,
                              const struct ui_keyboard_event *event) {
  void *next_node = NULL;
  ui_error_t rc;

  if (!tree || !event)
    return UI_ERROR_INVALID_ARGUMENT;

  if (!tree->active_node) {
    if (tree->model.get_root_count(tree->model.user_data) > 0) {
      tree->active_node = tree->model.get_root_node(0, tree->model.user_data);
    }
    return UI_ERROR_NONE;
  }

  switch (event->key_code) {
  case UI_KEY_DOWN:
    rc = tree_base_get_next_visible_node_internal(tree, tree->active_node,
                                                  &next_node);
    if (rc != UI_ERROR_NONE)
      return rc;
    if (next_node)
      tree->active_node = next_node;
    break;

  case UI_KEY_UP:
    rc = tree_base_get_prev_visible_node_internal(tree, tree->active_node,
                                                  &next_node);
    if (rc != UI_ERROR_NONE)
      return rc;
    if (next_node)
      tree->active_node = next_node;
    break;

  case UI_KEY_RIGHT:
    if (tree->model.get_child_count(tree->active_node, tree->model.user_data) >
        0) {
      int is_expanded = 0;
      rc =
          tree_base_is_expanded_internal(tree, tree->active_node, &is_expanded);
      if (rc != UI_ERROR_NONE)
        return rc;
      if (!is_expanded) {
        rc = tree_base_set_expanded_internal(tree, tree->active_node, 1);
        if (rc != UI_ERROR_NONE)
          return rc;
      } else {
        tree->active_node =
            tree->model.get_child(tree->active_node, 0, tree->model.user_data);
      }
    }
    break;

  case UI_KEY_LEFT: {
    int is_expanded = 0;
    rc = tree_base_is_expanded_internal(tree, tree->active_node, &is_expanded);
    if (rc != UI_ERROR_NONE)
      return rc;
    if (is_expanded) {
      rc = tree_base_set_expanded_internal(tree, tree->active_node, 0);
      if (rc != UI_ERROR_NONE)
        return rc;
    } else {
      void *parent =
          tree->model.get_parent(tree->active_node, tree->model.user_data);
      if (parent)
        tree->active_node = parent;
    }
  } break;

  case UI_KEY_ENTER:
  case UI_KEY_SPACE: {
    ui_error_t tog_rc;
    ui_error_t set_rc =
        ui_selection_model_toggle(tree->selection_model, tree->active_node);
    if (set_rc != UI_ERROR_NONE)
      return set_rc;
    tog_rc = ui_tree_base_toggle_node(tree, tree->active_node);
    if (tog_rc != UI_ERROR_NONE)
      return tog_rc;
  } break;

  default:
    break;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Recursively renders tree nodes to the DOM.
 * @param tree The tree instance.
 * @param node The current node identifier.
 * @param parent_container The parent DOM container to append to.
 * @param level The ARIA hierarchy level.
 * @param posinset The ARIA position in set.
 * @param setsize The ARIA set size.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t render_recursive(struct ui_tree_base *tree, void *node,
                                   struct ui_dom_node *parent_container,
                                   size_t level, size_t posinset,
                                   size_t setsize) {
  struct ui_dom_node *item = NULL;
  struct ui_dom_node *group = NULL;
  char buf[32];
  ui_error_t rc = UI_ERROR_NONE;
  size_t child_count, i;
  int is_selected = 0;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item);
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Appending eagerly limits dangling resources if deeper generation fails */
  rc = ui_dom_node_append_child(parent_container, item);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  /* Accessibility */
  rc = ui_dom_node_set_attribute(item, "role", "treeitem");
  if (rc != UI_ERROR_NONE)
    goto cleanup;

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%lu", (unsigned long)level);
#else
  sprintf(buf, "%lu", (unsigned long)level);
#endif
  rc = ui_dom_node_set_attribute(item, "aria-level", buf);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%lu", (unsigned long)posinset);
#else
  sprintf(buf, "%lu", (unsigned long)posinset);
#endif
  rc = ui_dom_node_set_attribute(item, "aria-posinset", buf);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%lu", (unsigned long)setsize);
#else
  sprintf(buf, "%lu", (unsigned long)setsize);
#endif
  rc = ui_dom_node_set_attribute(item, "aria-setsize", buf);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  if (tree->selection_model) {
    rc = ui_selection_model_is_selected(tree->selection_model, node,
                                        &is_selected);
    if (rc != UI_ERROR_NONE)
      goto cleanup;
  }
  if (is_selected) {
    rc = ui_dom_node_set_attribute(item, "aria-selected", "true");
    if (rc != UI_ERROR_NONE)
      goto cleanup;
  }

  rc = tree->model.render_node(node, item, tree->model.user_data);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  child_count = tree->model.get_child_count(node, tree->model.user_data);
  if (child_count > 0) {
    int expanded = 0;
    rc = tree_base_is_expanded_internal(tree, node, &expanded);
    if (rc != UI_ERROR_NONE)
      goto cleanup;
    rc = ui_dom_node_set_attribute(item, "aria-expanded",
                                   expanded ? "true" : "false");
    if (rc != UI_ERROR_NONE)
      goto cleanup;

    if (expanded) {
      rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &group);
      if (rc != UI_ERROR_NONE)
        goto cleanup;

      rc = ui_dom_node_append_child(item, group);
      if (rc != UI_ERROR_NONE)
        goto cleanup;
      rc = ui_dom_node_set_attribute(group, "role", "group");
      if (rc != UI_ERROR_NONE)
        goto cleanup;

      for (i = 0; i < child_count; i++) {
        void *child = tree->model.get_child(node, i, tree->model.user_data);
        rc =
            render_recursive(tree, child, group, level + 1, i + 1, child_count);
        if (rc != UI_ERROR_NONE)
          goto cleanup;
      }
    }
  }

  return UI_ERROR_NONE;

cleanup:
  if (group && !group->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(group));
  }
  if (item && !item->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(item));
  }
  return rc;
}

/** @brief ui_tree_base_render function. */
ui_error_t ui_tree_base_render(struct ui_tree_base *tree,
                               struct ui_dom_node *container) {
  struct ui_dom_node *tree_root = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  size_t root_count, i;

  if (!tree || !container)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &tree_root);
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_dom_node_set_attribute(tree_root, "role", "tree");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  root_count = tree->model.get_root_count(tree->model.user_data);
  for (i = 0; i < root_count; i++) {
    void *root_node = tree->model.get_root_node(i, tree->model.user_data);
    rc = render_recursive(tree, root_node, tree_root, 1, i + 1, root_count);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  rc = ui_dom_node_append_child(container, tree_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  return UI_ERROR_NONE;

cleanup:
  if (tree_root && !tree_root->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(tree_root));
  }
  return rc;
}

/** @brief ui_tree_base_bind_data function. */
ui_error_t ui_tree_base_bind_data(struct ui_tree_base *widget,
                                  struct ui_computed *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock get_node_index internal wrapper implementation.
 * @param tree Tree pointer.
 * @param parent Parent node.
 * @param node Node identifier.
 * @param out_index Output index pointer.
 * @return Return value.
 */
static ui_error_t tree_base_get_node_index_internal(struct ui_tree_base *tree,
                                                    void *parent, void *node,
                                                    size_t *out_index) {
  if (g_tree_base_mock_fail == 103) {
    return UI_ERROR_UNKNOWN;
  }
  return get_node_index(tree, parent, node, out_index);
}

/**
 * @brief Mock get_next_visible_node internal wrapper implementation.
 * @param tree Tree pointer.
 * @param node Node identifier.
 * @param out_next Output next node pointer.
 * @return Return value.
 */
static ui_error_t
tree_base_get_next_visible_node_internal(struct ui_tree_base *tree, void *node,
                                         void **out_next) {
  if (g_tree_base_mock_fail == 104) {
    return UI_ERROR_UNKNOWN;
  }
  return get_next_visible_node(tree, node, out_next);
}

/**
 * @brief Mock get_prev_visible_node internal wrapper implementation.
 * @param tree Tree pointer.
 * @param node Node identifier.
 * @param out_prev Output prev node pointer.
 * @return Return value.
 */
static ui_error_t
tree_base_get_prev_visible_node_internal(struct ui_tree_base *tree, void *node,
                                         void **out_prev) {
  if (g_tree_base_mock_fail == 105) {
    return UI_ERROR_UNKNOWN;
  }
  return get_prev_visible_node(tree, node, out_prev);
}
#endif
