/**
 * @file ui_page_control_base.c
 * @brief Base page control component implementation.
 */
/* clang-format off */
#include "ui_page_control_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for page control unit tests. */
int g_page_control_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_component_destroy supporting fault injection.
 *
 * @param comp Component to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t
mock_page_control_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_page_control_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_page_control_component_destroy
/** @endcond */
/**
 * @brief Mock wrapper for ui_dom_node_destroy supporting fault injection.
 *
 * @param node DOM node to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_page_control_dom_node_destroy(struct ui_dom_node *node) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_page_control_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_dom_node_destroy)(node));
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_page_control_dom_node_destroy
/** @endcond */
#endif

/**
 * @brief Creates a new base page control component.
 *
 * @param out_control Pointer to output the initialized page control.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_page_control_base_create(struct ui_page_control_base **out_control) {
  struct ui_page_control_base *control = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  control = (struct ui_page_control_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_page_control_base));
  if (!control) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(control, 0, sizeof(*control));

  control->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  control->current_page = 0;
  control->number_of_pages = 0;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &control->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(control->base.shadow_root, "ui-page-control");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_control = control;
  control = NULL;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (control) {
    rc = ui_error_coalesce_destroy(rc, ui_page_control_base_destroy(control));
  }
  return rc;
}

/*
 * @brief Destroys a base page control component and all owned base component
 * resources.
 *
 * @param control The page control component.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_page_control_base_destroy(struct ui_page_control_base *control) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (control->base.shadow_root) {
    rc = ui_error_coalesce_destroy(
        rc, ui_dom_node_destroy(control->base.shadow_root));
    control->base.shadow_root = NULL;
  }

  rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&control->base));
  return rc;
}

/**
 * @brief Synchronizes page count and current page attributes onto the shadow
 * root DOM node.
 *
 * @param control The page control component.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
update_page_control_dom(struct ui_page_control_base *control) {
  char buf[32];
  ui_error_t attr_rc = UI_ERROR_NONE;

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%d", control->number_of_pages);
#else
  sprintf(buf, "%d", control->number_of_pages);
#endif
  attr_rc = ui_dom_node_set_attribute(control->base.shadow_root,
                                      "data-total-pages", buf);
  if (attr_rc != UI_ERROR_NONE) {
    return attr_rc;
  }

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%d", control->current_page);
#else
  sprintf(buf, "%d", control->current_page);
#endif
  attr_rc = ui_dom_node_set_attribute(control->base.shadow_root,
                                      "data-current-page", buf);
  if (attr_rc != UI_ERROR_NONE) {
    return attr_rc;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Sets the total number of pages.
 *
 * @param control The page control component.
 * @param count The number of pages.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_page_control_base_set_number_of_pages(struct ui_page_control_base *control,
                                         int count) {
  if (!control || count < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  control->number_of_pages = count;
  return update_page_control_dom(control);
}

/**
 * @brief Sets the currently active page.
 *
 * @param control The page control component.
 * @param page The index of the active page (0-based).
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_page_control_base_set_current_page(struct ui_page_control_base *control,
                                      int page) {
  if (!control || page < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  control->current_page = page;
  return update_page_control_dom(control);
}

/**
 * @brief Binds the active state/index to a signal.
 *
 * @param widget The widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_page_control_base_bind_current_page(struct ui_page_control_base *widget,
                                       struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->current_page_signal = signal;
  return UI_ERROR_NONE;
}
