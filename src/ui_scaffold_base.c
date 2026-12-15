/**
 * @file ui_scaffold_base.c
 * @brief Base scaffold component implementation.
 */
/* clang-format off */
#include "ui_scaffold_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for scaffold unit tests. */
int g_scaffold_mock_fail = 0;
/** @brief 1-based slot index to fail during scaffold creation tests. */
int g_scaffold_slot_fail_idx = 0;
/** @brief Running slot creation counter for fault injection. */
static int g_slot_counter = 0;

/**
 * @brief Mock wrapper for ui_dom_node_set_tag_name supporting fault injection.
 *
 * @param node DOM node.
 * @param tag Tag name string.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_scaffold_set_tag_name(struct ui_dom_node *node,
                                             const char *tag) {
  if (g_scaffold_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_scaffold_mock_fail == 2) {
    if (strcmp(tag, "div") == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_set_tag_name)(node, tag);
}
#undef ui_dom_node_set_tag_name
/** @cond */
#define ui_dom_node_set_tag_name mock_scaffold_set_tag_name
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_set_attribute supporting fault injection.
 *
 * @param node DOM node.
 * @param k Attribute key.
 * @param v Attribute value.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_scaffold_set_attribute(struct ui_dom_node *node,
                                              const char *k, const char *v) {
  if (g_scaffold_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_set_attribute)(node, k, v);
}
#undef ui_dom_node_set_attribute
/** @cond */
#define ui_dom_node_set_attribute mock_scaffold_set_attribute
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_append_child supporting fault injection.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_scaffold_append_child(struct ui_dom_node *parent,
                                             struct ui_dom_node *child) {
  if (g_scaffold_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_append_child)(parent, child);
}
#undef ui_dom_node_append_child
/** @cond */
#define ui_dom_node_append_child mock_scaffold_append_child
/** @endcond */
#endif

/**
 * @brief Detaches a single child DOM node from a slot during teardown.
 *
 * @param parent Parent slot DOM node.
 * @param child Child DOM node to remove.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
scaffold_detach_child_node_destroy(struct ui_dom_node *parent,
                                   struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief Detaches all direct child DOM nodes from a scaffold slot so borrowed
 * component shadow roots are never double-freed.
 *
 * @param slot Slot DOM node (may be NULL).
 * @return First non-zero error encountered, or UI_ERROR_NONE.
 */
static ui_error_t scaffold_detach_slot_destroy(struct ui_dom_node *slot) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!slot) {
    return UI_ERROR_NONE;
  }

  while (slot->first_child) {
    rc = ui_error_coalesce_destroy(
        rc, scaffold_detach_child_node_destroy(slot, slot->first_child));
  }

  return rc;
}

/**
 * @brief Creates and appends an internal slot element to the scaffold shadow
 * root.
 *
 * @param parent Scaffold shadow root node.
 * @param slot_name Value for the `data-slot` attribute.
 * @param out_slot Output pointer receiving the created slot node on success.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t create_slot(struct ui_dom_node *parent, const char *slot_name,
                              struct ui_dom_node **out_slot) {
  struct ui_dom_node *slot = NULL;
  ui_error_t rc = UI_ERROR_NONE;

#ifdef UI_TEST_MOCK_ALLOC
  g_slot_counter++;
  if (g_scaffold_slot_fail_idx > 0 &&
      g_slot_counter == g_scaffold_slot_fail_idx) {
    return UI_ERROR_UNKNOWN;
  }
#endif

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &slot);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(slot, "div");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(slot, "data-slot", slot_name);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_append_child(parent, slot);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_slot = slot;
  slot = NULL;

cleanup:
  if (slot && !slot->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(slot));
  }
  return rc;
}

/**
 * @brief Destroys a base scaffold component after detaching borrowed slot child
 * shadow roots.
 *
 * @param scaffold The scaffold component to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_scaffold_base_destroy(struct ui_scaffold_base *scaffold) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!scaffold) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(
      rc, scaffold_detach_slot_destroy(scaffold->slot_top_bar));
  rc = ui_error_coalesce_destroy(
      rc, scaffold_detach_slot_destroy(scaffold->slot_side_nav));
  rc = ui_error_coalesce_destroy(
      rc, scaffold_detach_slot_destroy(scaffold->slot_main_content));
  rc = ui_error_coalesce_destroy(
      rc, scaffold_detach_slot_destroy(scaffold->slot_bottom_bar));

  rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&scaffold->base));
  return rc;
}

/**
 * @brief Creates a new base scaffold component.
 *
 * @param out_scaffold Pointer to output the initialized scaffold.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_scaffold_base_create(struct ui_scaffold_base **out_scaffold) {
  struct ui_scaffold_base *scaffold = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_scaffold) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#ifdef UI_TEST_MOCK_ALLOC
  g_slot_counter = 0;
#endif

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  scaffold = (struct ui_scaffold_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_scaffold_base));
  if (!scaffold) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(scaffold, 0, sizeof(*scaffold));

  scaffold->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  rc =
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &scaffold->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(scaffold->base.shadow_root, "ui-scaffold");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = create_slot(scaffold->base.shadow_root, "top-bar",
                   &scaffold->slot_top_bar);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = create_slot(scaffold->base.shadow_root, "side-nav",
                   &scaffold->slot_side_nav);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = create_slot(scaffold->base.shadow_root, "main-content",
                   &scaffold->slot_main_content);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = create_slot(scaffold->base.shadow_root, "bottom-bar",
                   &scaffold->slot_bottom_bar);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_scaffold = scaffold;
  scaffold = NULL;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (scaffold) {
    rc = ui_error_coalesce_destroy(rc, ui_scaffold_base_destroy(scaffold));
  }
  return rc;
}

/**
 * @brief Sets the top app bar component of the scaffold, detaching any prior
 * slot occupant first.
 *
 * @param scaffold The scaffold component.
 * @param top_bar The top bar component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_scaffold_base_set_top_bar(struct ui_scaffold_base *scaffold,
                                        struct ui_component *top_bar) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!scaffold || !top_bar || !scaffold->slot_top_bar ||
      !top_bar->shadow_root) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(
      rc, scaffold_detach_slot_destroy(scaffold->slot_top_bar));
  return ui_error_coalesce_destroy(
      rc,
      ui_dom_node_append_child(scaffold->slot_top_bar, top_bar->shadow_root));
}

/**
 * @brief Sets the main content component of the scaffold, detaching any prior
 * slot occupant first.
 *
 * @param scaffold The scaffold component.
 * @param content The main content component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_scaffold_base_set_main_content(struct ui_scaffold_base *scaffold,
                                             struct ui_component *content) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!scaffold || !content || !scaffold->slot_main_content ||
      !content->shadow_root) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(
      rc, scaffold_detach_slot_destroy(scaffold->slot_main_content));
  return ui_error_coalesce_destroy(
      rc, ui_dom_node_append_child(scaffold->slot_main_content,
                                   content->shadow_root));
}

/**
 * @brief Binds the data property.
 *
 * @param widget The widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_scaffold_base_bind_data(struct ui_scaffold_base *widget,
                                      struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
