/**
 * @file ui_menubar_base.c
 * @brief Base menubar component implementation.
 */
/* clang-format off */
#include "ui_menubar_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for menubar unit tests. */
int g_menubar_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_component_destroy supporting fault injection.
 *
 * @param comp Component to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_menubar_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_menubar_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_menubar_component_destroy
/** @endcond */
#endif

/**
 * @brief Detaches a single child DOM node from its parent during teardown.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node to remove.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t menubar_detach_child_node_destroy(struct ui_dom_node *parent,
                                                    struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief Detaches all direct child DOM nodes from a container so caller-owned
 * menu item shadow roots are not destroyed with the menubar.
 *
 * @param container Parent container DOM node (may be NULL).
 * @return First non-zero error encountered, or UI_ERROR_NONE.
 */
static ui_error_t
menubar_detach_children_destroy(struct ui_dom_node *container) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!container) {
    return UI_ERROR_NONE;
  }

  while (container->first_child) {
    rc = ui_error_coalesce_destroy(rc, menubar_detach_child_node_destroy(
                                           container, container->first_child));
  }

  return rc;
}

/*
 * @brief Destroys a base menubar component after detaching borrowed item shadow
 * roots.
 *
 * @param menubar The menubar component to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_menubar_base_destroy(struct ui_menubar_base *menubar) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!menubar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(
      rc, menubar_detach_children_destroy(menubar->base.shadow_root));
  rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&menubar->base));
  return rc;
}

/**
 * @brief Creates a new base menubar component.
 *
 * @param out_menubar Pointer to output the initialized menubar.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_menubar_base_create(struct ui_menubar_base **out_menubar) {
  struct ui_menubar_base *menubar = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_menubar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  menubar = (struct ui_menubar_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_menubar_base));
  if (!menubar) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(menubar, 0, sizeof(*menubar));

  menubar->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &menubar->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(menubar->base.shadow_root, "ui-menubar");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(menubar->base.shadow_root, "role", "menubar");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(menubar->base.shadow_root, "tabindex", "0");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_menubar = menubar;
  menubar = NULL;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (menubar) {
    rc = ui_error_coalesce_destroy(rc, ui_menubar_base_destroy(menubar));
  }
  return rc;
}

/**
 * @brief Appends a top-level menu item to the menubar.
 *
 * @param menubar The menubar component.
 * @param item The menu item to append.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_menubar_base_append_item(struct ui_menubar_base *menubar,
                                       struct ui_component *item) {
  if (!menubar || !item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_dom_node_append_child(menubar->base.shadow_root, item->shadow_root);
}

/**
 * @brief Binds the active state/index to a signal.
 *
 * @param widget The widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_menubar_base_bind_active_index(struct ui_menubar_base *widget,
                                             struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->active_index_signal = signal;
  return UI_ERROR_NONE;
}
