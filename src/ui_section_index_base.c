/**
 * @file ui_section_index_base.c
 * @brief Implementation of the UI Section Index Base component.
 */
/* clang-format off */
#include "ui_section_index_base.h"
#include "ui_css_parser.h"
#include "ui_internal_mem.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection flag for setting default style. */
int g_section_index_mock_set_style_fail = 0;
/** @brief Fault-injection flag for component destruction. */
int g_section_index_mock_comp_destroy_fail = 0;
/** @brief Fault-injection countdown for append_child. */
int g_section_index_mock_append_fail = 0;
/** @brief Fault-injection countdown for remove_child. */
int g_section_index_mock_remove_child_fail = 0;

/**
 * @brief Mock wrapper for ui_dom_node_append_child supporting fault injection.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_section_index_append_child(struct ui_dom_node *parent,
                                                  struct ui_dom_node *child) {
  if (g_section_index_mock_append_fail > 0) {
    g_section_index_mock_append_fail--;
    if (g_section_index_mock_append_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_append_child)(parent, child);
}
#undef ui_dom_node_append_child
/** @cond */
#define ui_dom_node_append_child mock_section_index_append_child
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_remove_child supporting fault injection.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_section_index_remove_child(struct ui_dom_node *parent,
                                                  struct ui_dom_node *child) {
  if (g_section_index_mock_remove_child_fail > 0) {
    g_section_index_mock_remove_child_fail--;
    if (g_section_index_mock_remove_child_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_remove_child)(parent, child);
}
#undef ui_dom_node_remove_child
/** @cond */
#define ui_dom_node_remove_child mock_section_index_remove_child
/** @endcond */

/**
 * @brief Mock wrapper for ui_component_set_default_style supporting fault
 * injection.
 *
 * @param comp Component.
 * @param sheet Stylesheet.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t
mock_section_index_set_style(struct ui_component *comp,
                             struct ui_css_stylesheet *sheet) {
  if (g_section_index_mock_set_style_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_set_default_style)(comp, sheet);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_section_index_set_style
/** @endcond */

/**
 * @brief Mock wrapper for ui_component_destroy supporting fault injection.
 *
 * @param comp Component.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_section_index_comp_destroy(struct ui_component *comp) {
  ui_error_t rc = (ui_component_destroy)(comp);
  if (g_section_index_mock_comp_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_section_index_comp_destroy
/** @endcond */
#endif

/** @brief Default CSS stylesheet for the section index base. */
static const char *ui_section_index_default_css =
    "div.section-index { "
    "display: flex; "
    "flex-direction: column; "
    "align-items: center; "
    "justify-content: center; "
    "touch-action: none; "
    "}"
    "div.section-index-item { "
    "font-size: var(--section-index-font-size, 11px); "
    "color: var(--section-index-color, #000); "
    "user-select: none; "
    "}";

/**
 * @struct ui_section_index_base
 * @brief Internal structure representing a section index component.
 */
struct ui_section_index_base {
  struct ui_component *component;  /**< Underlying UI component. */
  struct ui_dom_node **item_nodes; /**< Array of child DOM nodes. */
  size_t count;                    /**< Number of items. */
  int active_idx;                  /**< Current active index. */
  struct ui_computed *data_signal; /**< Bound data signal. */
};

/**
 * @brief Detaches a single child DOM node from its parent during teardown.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node to remove.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
section_index_detach_child_destroy(struct ui_dom_node *parent,
                                   struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief Creates a new unstyled section index base component.
 *
 * @param out_index Pointer to receive the allocated section index base.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_section_index_base_create(struct ui_section_index_base **out_index) {
  struct ui_section_index_base *index = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_dom_node *root_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  index = (struct ui_section_index_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_section_index_base));
  if (!index) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(index, 0, sizeof(*index));
  index->active_idx = -1;

  rc = ui_component_create(&index->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(root_node, "div");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "class", "section-index");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_css_parse_stylesheet(ui_section_index_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_component_set_default_style(index->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  index->component->shadow_root = root_node;
  root_node = NULL;

  *out_index = index;
  index = NULL;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (index) {
    rc = ui_error_coalesce_destroy(rc, ui_section_index_base_destroy(index));
  }
  return rc;
}

/**
 * @brief Destroys a section index component and all owned item DOM nodes.
 *
 * @param index The section index to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_section_index_base_destroy(struct ui_section_index_base *index) {
  ui_error_t rc = UI_ERROR_NONE;
  size_t k = 0;

  if (!index) {
    return UI_ERROR_NONE;
  }

  if (index->item_nodes) {
    for (k = 0; k < index->count; ++k) {
      if (index->item_nodes[k]) {
        if (index->component && index->component->shadow_root &&
            index->item_nodes[k]->parent == index->component->shadow_root) {
          ui_error_t rm_err = section_index_detach_child_destroy(
              index->component->shadow_root, index->item_nodes[k]);
          if (rm_err == UI_ERROR_NONE) {
            rc = ui_error_coalesce_destroy(
                rc, ui_dom_node_destroy(index->item_nodes[k]));
          } else {
            rc = ui_error_coalesce_destroy(rc, rm_err);
          }
        } else if (!index->item_nodes[k]->parent) {
          rc = ui_error_coalesce_destroy(
              rc, ui_dom_node_destroy(index->item_nodes[k]));
        }
        index->item_nodes[k] = NULL;
      }
    }
    C_MULTIPLATFORM_FREE(index->item_nodes);
    index->item_nodes = NULL;
  }

  if (index->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(index->component));
    index->component = NULL;
  }
  C_MULTIPLATFORM_FREE(index);
  return rc;
}

/**
 * @brief Gets the underlying component instance for style injection and DOM
 * mounting.
 *
 * @param index The section index.
 * @param out_component Pointer to receive the underlying component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_section_index_base_get_component(struct ui_section_index_base *index,
                                    struct ui_component **out_component) {
  if (!index || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = index->component;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the sections (labels) for the index, destroying any replaced item
 * DOM nodes.
 *
 * @param index The section index.
 * @param sections Array of string labels (e.g., "A", "B").
 * @param count Number of sections in the array.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_section_index_base_set_sections(struct ui_section_index_base *index,
                                   const char **sections, size_t count) {
  size_t i = 0;
  size_t j = 0;
  struct ui_dom_node *node = NULL;
  struct ui_dom_node *text_node = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!index || (!sections && count > 0)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Clear and destroy existing items */
  if (index->item_nodes) {
    for (i = 0; i < index->count; ++i) {
      if (index->item_nodes[i]) {
        rc = ui_dom_node_remove_child(index->component->shadow_root,
                                      index->item_nodes[i]);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
        rc = ui_error_coalesce_destroy(
            rc, ui_dom_node_destroy(index->item_nodes[i]));
        index->item_nodes[i] = NULL;
      }
    }
    C_MULTIPLATFORM_FREE(index->item_nodes);
    index->item_nodes = NULL;
  }
  index->count = 0;
  index->active_idx = -1;

  if (count == 0) {
    return UI_ERROR_NONE;
  }

  index->item_nodes = (struct ui_dom_node **)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_dom_node *) * count);
  if (!index->item_nodes) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(index->item_nodes, 0, sizeof(struct ui_dom_node *) * count);

  for (i = 0; i < count; ++i) {
    node = NULL;
    text_node = NULL;

    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_set_tag_name(node, "div");
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_set_attribute(node, "class", "section-index-item");
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_set_text_content(text_node, sections[i]);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_append_child(node, text_node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    text_node = NULL;

    rc = ui_dom_node_append_child(index->component->shadow_root, node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }

    index->item_nodes[i] = node;
    node = NULL;
  }

  index->count = count;
  return UI_ERROR_NONE;

cleanup:
  if (text_node && !text_node->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(text_node));
  }
  if (node && !node->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(node));
  }
  if (index->item_nodes) {
    for (j = 0; j < i; ++j) {
      if (index->item_nodes[j]) {
        ui_error_t rm_err = section_index_detach_child_destroy(
            index->component->shadow_root, index->item_nodes[j]);
        if (rm_err == UI_ERROR_NONE) {
          rc = ui_error_coalesce_destroy(
              rc, ui_dom_node_destroy(index->item_nodes[j]));
        } else {
          rc = ui_error_coalesce_destroy(rc, rm_err);
        }
        index->item_nodes[j] = NULL;
      }
    }
    C_MULTIPLATFORM_FREE(index->item_nodes);
    index->item_nodes = NULL;
  }
  return rc;
}

/**
 * @brief Highlights the active section index visually.
 *
 * @param index The section index.
 * @param active_idx The index in the array to set active, or -1 to clear.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_section_index_base_set_active_section(struct ui_section_index_base *index,
                                         int active_idx) {
  if (!index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (active_idx >= (int)index->count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  if (index->active_idx >= 0) {
    ui_error_t rm_rc = ui_dom_node_remove_attribute(
        index->item_nodes[index->active_idx], "data-active");
    if (rm_rc != UI_ERROR_NONE) {
      return rm_rc;
    }
  }

  index->active_idx = active_idx;

  if (index->active_idx >= 0) {
    ui_error_t sa_rc = ui_dom_node_set_attribute(
        index->item_nodes[index->active_idx], "data-active", "true");
    if (sa_rc != UI_ERROR_NONE) {
      return sa_rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Binds the data property.
 *
 * @param widget The widget component.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_section_index_base_bind_data(struct ui_section_index_base *widget,
                                           struct ui_computed *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
