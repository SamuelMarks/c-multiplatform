/**
 * @file ui_button_group_base.c
 * @brief Implementation of ui_button_group_base.c.
 */
/* clang-format off */
#include "ui_button_group_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_button_group_mock_fail = 0;

/**
 * @brief mock_button_group_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t
mock_button_group_component_destroy(struct ui_component *comp) {
  if (g_button_group_mock_fail == 2) {
    (ui_component_destroy)(comp);
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_destroy)(comp);
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_button_group_component_destroy
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_remove_child.
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t mock_button_group_remove_child(struct ui_dom_node *parent,
                                                 struct ui_dom_node *child) {
  if (g_button_group_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_remove_child)(parent, child);
}
#undef ui_dom_node_remove_child
/** @cond */
#define ui_dom_node_remove_child mock_button_group_remove_child
/** @endcond */
#endif

/**
 * @brief Detaches a borrowed child DOM node from the button group shadow root.
 * @param parent Button group shadow root DOM node.
 * @param child Borrowed child button shadow root DOM node.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t button_group_detach_child_destroy(struct ui_dom_node *parent,
                                                    struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief ui_button_group_base_destroy.
 * @param group Parameter group.
 * @return Return value.
 */
ui_error_t ui_button_group_base_destroy(struct ui_button_group_base *group) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (group->base.shadow_root) {
    struct ui_dom_node *child = group->base.shadow_root->first_child;
    while (child) {
      struct ui_dom_node *next = child->next_sibling;
      ui_error_t detach_rc =
          button_group_detach_child_destroy(group->base.shadow_root, child);
      if (detach_rc != UI_ERROR_NONE) {
        rc = ui_error_coalesce_destroy(rc, detach_rc);
        child->parent = NULL;
        child->previous_sibling = NULL;
        child->next_sibling = NULL;
      }
      child = next;
    }
    group->base.shadow_root->first_child = NULL;
    group->base.shadow_root->last_child = NULL;
  }

  rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&group->base));
  return rc;
}

/**
 * @brief ui_button_group_base_create.
 * @param out_group Parameter out_group.
 * @return Return value.
 */
ui_error_t
ui_button_group_base_create(struct ui_button_group_base **out_group) {
  struct ui_button_group_base *group = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  group = (struct ui_button_group_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_button_group_base));
  if (!group) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  memset(group, 0, sizeof(*group));
  group->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  group->is_vertical = 0;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &group->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(group->base.shadow_root, "ui-button-group");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(group->base.shadow_root, "role", "group");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_attribute(group->base.shadow_root, "data-orientation",
                                 "horizontal");
#ifdef UI_TEST_MOCK_ALLOC
  if (g_button_group_mock_fail == 1)
    rc = UI_ERROR_UNKNOWN;
#endif
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_group = group;
  return UI_ERROR_NONE;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (group) {
    rc = ui_error_coalesce_destroy(rc, ui_button_group_base_destroy(group));
  }
  return rc;
}

/* \brief ui_error
 */
/**
 * @brief ui_button_group_base_set_orientation.
 * @param group Parameter group.
 * @param is_vertical Parameter is_vertical.
 * @return Return value.
 */
ui_error_t
ui_button_group_base_set_orientation(struct ui_button_group_base *group,
                                     int is_vertical) {
  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  group->is_vertical = is_vertical;

  if (is_vertical) {
    return ui_dom_node_set_attribute(group->base.shadow_root,
                                     "data-orientation", "vertical");
  } else {
    return ui_dom_node_set_attribute(group->base.shadow_root,
                                     "data-orientation", "horizontal");
  }
}

/* \brief ui_error
 */
/**
 * @brief ui_button_group_base_append_button.
 * @param group Parameter group.
 * @param child Parameter child.
 * @return Return value.
 */
ui_error_t
ui_button_group_base_append_button(struct ui_button_group_base *group,
                                   struct ui_component *child) {
  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!child) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Note: Normally components mount to host nodes, but since this is a
     structural stub, we just append the shadow root (or host node) directly. To
     keep it simple in this test layer, we append the shadow_root. In a real
     system, we'd mount the component properly. */
  return ui_dom_node_append_child(group->base.shadow_root, child->shadow_root);
}

/* \brief ui_error
 */
/**
 * @brief ui_button_group_base_bind_disabled.
 * @param widget Parameter widget.
 * @param disabled_signal Parameter disabled_signal.
 * @return Return value.
 */
ui_error_t
ui_button_group_base_bind_disabled(struct ui_button_group_base *widget,
                                   struct ui_signal *disabled_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->disabled_signal = disabled_signal;
  return UI_ERROR_NONE;
}

/* \brief ui_error
 */
/**
 * @brief ui_button_group_base_bind_text.
 * @param widget Parameter widget.
 * @param text_signal Parameter text_signal.
 * @return Return value.
 */
ui_error_t ui_button_group_base_bind_text(struct ui_button_group_base *widget,
                                          struct ui_signal *text_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->text_signal = text_signal;
  return UI_ERROR_NONE;
}
