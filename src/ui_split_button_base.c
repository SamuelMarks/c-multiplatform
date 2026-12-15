/**
 * @file ui_split_button_base.c
 * @brief Split button base component implementation.
 */
/* clang-format off */
#include "ui_split_button_base.h"
#include "ui_css_parser.h"
#include "ui_internal_mem.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection flag for component destroy. */
int g_split_button_mock_destroy_fail = 0;
/** @brief Fault-injection flag for child button destroy. */
int g_split_button_mock_btn_destroy_fail = 0;
/** @brief Fault-injection countdown for child button get_component. */
int g_split_button_mock_get_comp_fail = 0;
/** @brief Fault-injection countdown for append_child. */
int g_split_button_mock_append_fail = 0;
/** @brief Fault-injection flag for DOM node destroy. */
int g_split_button_mock_node_destroy_fail = 0;
/** @brief Fault-injection flag for CSS stylesheet parsing. */
int g_split_button_mock_parse_css_fail = 0;
/** @brief Fault-injection flag for setting default component style. */
int g_split_button_mock_set_style_fail = 0;

/**
 * @brief Mock wrapper for ui_css_parse_stylesheet supporting fault injection.
 *
 * @param css CSS source string.
 * @param out_sheet Output stylesheet pointer.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real parser status.
 */
static ui_error_t
mock_split_button_parse_css(const char *css,
                            struct ui_css_stylesheet **out_sheet) {
  if (g_split_button_mock_parse_css_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_css_parse_stylesheet)(css, out_sheet);
}
#undef ui_css_parse_stylesheet
/** @cond */
#define ui_css_parse_stylesheet mock_split_button_parse_css
/** @endcond */

/**
 * @brief Mock wrapper for ui_component_set_default_style supporting fault
 * injection.
 *
 * @param comp Component pointer.
 * @param sheet Stylesheet pointer.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t
mock_split_button_set_default_style(struct ui_component *comp,
                                    struct ui_css_stylesheet *sheet) {
  if (g_split_button_mock_set_style_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_set_default_style)(comp, sheet);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_split_button_set_default_style
/** @endcond */

/**
 * @brief Mock wrapper for ui_component_destroy supporting fault injection.
 *
 * @param comp Component to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t
mock_split_button_component_destroy(struct ui_component *comp) {
  ui_error_t rc = (ui_component_destroy)(comp);
  if (g_split_button_mock_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_split_button_component_destroy
/** @endcond */

/**
 * @brief Mock wrapper for ui_button_base_destroy supporting fault injection.
 *
 * @param btn Button to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_split_button_btn_destroy(struct ui_button_base *btn) {
  ui_error_t rc = (ui_button_base_destroy)(btn);
  if (g_split_button_mock_btn_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_button_base_destroy
/** @cond */
#define ui_button_base_destroy mock_split_button_btn_destroy
/** @endcond */

/**
 * @brief Mock wrapper for ui_button_base_get_component supporting fault
 * injection.
 *
 * @param btn Button instance.
 * @param comp Output component pointer.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_split_button_get_component(struct ui_button_base *btn,
                                                  struct ui_component **comp) {
  if (g_split_button_mock_get_comp_fail > 0) {
    g_split_button_mock_get_comp_fail--;
    if (g_split_button_mock_get_comp_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_button_base_get_component)(btn, comp);
}
#undef ui_button_base_get_component
/** @cond */
#define ui_button_base_get_component mock_split_button_get_component
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_append_child supporting fault injection.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_split_button_append_child(struct ui_dom_node *parent,
                                                 struct ui_dom_node *child) {
  if (g_split_button_mock_append_fail > 0) {
    g_split_button_mock_append_fail--;
    if (g_split_button_mock_append_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_append_child)(parent, child);
}
#undef ui_dom_node_append_child
/** @cond */
#define ui_dom_node_append_child mock_split_button_append_child
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_destroy supporting fault injection.
 *
 * @param node DOM node to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_split_button_node_destroy(struct ui_dom_node *node) {
  ui_error_t rc = (ui_dom_node_destroy)(node);
  if (g_split_button_mock_node_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_split_button_node_destroy
/** @endcond */
#endif

/** @brief Default CSS stylesheet for split button base. */
static const char *ui_split_button_base_default_css =
    "div.split-button { "
    "display: flex; "
    "flex-direction: row; "
    "align-items: stretch; "
    "gap: var(--split-btn-gap, 1px); "
    "background: var(--split-btn-bg, transparent); "
    "}";

/**
 * @struct ui_split_button_base
 * @brief Internal state for the split button base component.
 */
struct ui_split_button_base {
  struct ui_component *component;        /**< Container UI component. */
  struct ui_button_base *main_button;    /**< Owned primary action button. */
  struct ui_button_base *trigger_button; /**< Owned dropdown trigger button. */
  struct ui_signal *disabled_signal;     /**< Bound disabled signal. */
  struct ui_signal *text_signal;         /**< Bound text signal. */
};

/**
 * @brief Detaches a single child DOM node from its parent during teardown.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node to remove.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t split_button_remove_child_destroy(struct ui_dom_node *parent,
                                                    struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief Detaches a child button's shadow root from parent_node if attached.
 *
 * @param parent_node Parent DOM node, or NULL.
 * @param btn Child button base instance, or NULL.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
split_button_child_detach_destroy(struct ui_dom_node *parent_node,
                                  struct ui_button_base *btn) {
  struct ui_component *tmp_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!parent_node || !btn) {
    return UI_ERROR_NONE;
  }
  rc = ui_button_base_get_component(btn, &tmp_comp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (tmp_comp && tmp_comp->shadow_root &&
      tmp_comp->shadow_root->parent == parent_node) {
    return split_button_remove_child_destroy(parent_node,
                                             tmp_comp->shadow_root);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Detaches both child button shadow roots from `root_node`, severing
 * any remaining child links if detachment fails so `root_node` can be
 * destroyed safely without double-freeing child button shadow roots.
 *
 * @param root_node Container root DOM node, or NULL.
 * @param trigger_btn Owned trigger button, or NULL.
 * @param main_btn Owned primary button, or NULL.
 * @return First non-zero error encountered, or UI_ERROR_NONE.
 */
static ui_error_t
split_button_detach_all_destroy(struct ui_dom_node *root_node,
                                struct ui_button_base *trigger_btn,
                                struct ui_button_base *main_btn) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!root_node) {
    return UI_ERROR_NONE;
  }

  rc = ui_error_coalesce_destroy(
      rc, split_button_child_detach_destroy(root_node, trigger_btn));
  rc = ui_error_coalesce_destroy(
      rc, split_button_child_detach_destroy(root_node, main_btn));

  if (root_node->first_child || root_node->last_child) {
    struct ui_dom_node *child = root_node->first_child;
    while (child) {
      struct ui_dom_node *next = child->next_sibling;
      child->parent = NULL;
      child->previous_sibling = NULL;
      child->next_sibling = NULL;
      child = next;
    }
    root_node->first_child = NULL;
    root_node->last_child = NULL;
  }

  return rc;
}

/**
 * @brief Creates a new split button base component.
 *
 * @param out_split_button Pointer to store the component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_split_button_base_create(struct ui_split_button_base **out_split_button) {
  struct ui_split_button_base *split_btn = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_component *tmp_comp = NULL;
  struct ui_dom_node *root_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_split_button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  split_btn = (struct ui_split_button_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_split_button_base));
  if (!split_btn) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(split_btn, 0, sizeof(*split_btn));

  rc = ui_component_create(&split_btn->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_button_base_create(&split_btn->main_button);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_button_base_create(&split_btn->trigger_button);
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

  rc = ui_dom_node_set_attribute(root_node, "class", "split-button");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* Mount child components to the root node */
  rc = ui_button_base_get_component(split_btn->main_button, &tmp_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_append_child(root_node, tmp_comp->shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_button_base_get_component(split_btn->trigger_button, &tmp_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_append_child(root_node, tmp_comp->shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc =
      ui_css_parse_stylesheet(ui_split_button_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_component_set_default_style(split_btn->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  split_btn->component->shadow_root = root_node;
  root_node = NULL;

  *out_split_button = split_btn;
  split_btn = NULL;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (root_node) {
    rc = ui_error_coalesce_destroy(
        rc, split_button_detach_all_destroy(
                root_node, split_btn ? split_btn->trigger_button : NULL,
                split_btn ? split_btn->main_button : NULL));
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (split_btn) {
    rc = ui_error_coalesce_destroy(rc, ui_split_button_base_destroy(split_btn));
  }
  return rc;
}

/**
 * @brief Destroys a split button base component and all owned sub-components.
 *
 * @param split_button The component to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t
ui_split_button_base_destroy(struct ui_split_button_base *split_button) {
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_dom_node *root_node = NULL;

  if (!split_button) {
    return UI_ERROR_NONE;
  }

  root_node =
      split_button->component ? split_button->component->shadow_root : NULL;

  rc = ui_error_coalesce_destroy(
      rc,
      split_button_detach_all_destroy(root_node, split_button->trigger_button,
                                      split_button->main_button));

  if (split_button->component) {
    rc = ui_error_coalesce_destroy(
        rc, ui_component_destroy(split_button->component));
    split_button->component = NULL;
  }

  if (split_button->trigger_button) {
    rc = ui_error_coalesce_destroy(
        rc, ui_button_base_destroy(split_button->trigger_button));
    split_button->trigger_button = NULL;
  }

  if (split_button->main_button) {
    rc = ui_error_coalesce_destroy(
        rc, ui_button_base_destroy(split_button->main_button));
    split_button->main_button = NULL;
  }

  C_MULTIPLATFORM_FREE(split_button);
  return rc;
}

/**
 * @brief Sets the disabled state of both buttons in the split button.
 *
 * @param split_button The split button component.
 * @param disabled 1 to disable, 0 to enable.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_split_button_base_set_disabled(struct ui_split_button_base *split_button,
                                  int disabled) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!split_button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_button_base_set_disabled(split_button->main_button, disabled);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_button_base_set_disabled(split_button->trigger_button, disabled);
}

/**
 * @brief Gets the primary action button.
 *
 * @param split_button The split button component.
 * @param out_main_btn Pointer to store the primary button.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_split_button_base_get_main_button(struct ui_split_button_base *split_button,
                                     struct ui_button_base **out_main_btn) {
  if (!split_button || !out_main_btn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_main_btn = split_button->main_button;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the dropdown trigger button.
 *
 * @param split_button The split button component.
 * @param out_trigger_btn Pointer to store the trigger button.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_split_button_base_get_trigger_button(
    struct ui_split_button_base *split_button,
    struct ui_button_base **out_trigger_btn) {
  if (!split_button || !out_trigger_btn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_trigger_btn = split_button->trigger_button;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the base container component for the split button.
 *
 * @param split_button The split button component.
 * @param out_comp Pointer to store the component.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_split_button_base_get_component(struct ui_split_button_base *split_button,
                                   struct ui_component **out_comp) {
  if (!split_button || !out_comp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_comp = split_button->component;
  return UI_ERROR_NONE;
}

/**
 * @brief Binds the disabled state to a signal.
 *
 * @param widget The split button component.
 * @param disabled_signal The signal to bind.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_split_button_base_bind_disabled(struct ui_split_button_base *widget,
                                   struct ui_signal *disabled_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->disabled_signal = disabled_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Binds the text state to a signal.
 *
 * @param widget The split button component.
 * @param text_signal The signal to bind.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_split_button_base_bind_text(struct ui_split_button_base *widget,
                                          struct ui_signal *text_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->text_signal = text_signal;
  return UI_ERROR_NONE;
}
