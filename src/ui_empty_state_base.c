/**
 * @file ui_empty_state_base.c
 * @brief ui_empty_state_base.c implementation.
 */
/* clang-format off */
#include "ui_empty_state_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for empty state tests. */
int g_empty_state_mock_fail = 0;

/**
 * @brief mock_empty_state_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t
mock_empty_state_component_destroy(struct ui_component *comp) {
  if (g_empty_state_mock_fail == 1) {
    (ui_component_destroy)(comp);
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_destroy)(comp);
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_empty_state_component_destroy
/** @endcond */

/**
 * @brief mock_empty_state_dom_node_destroy.
 * @param node Parameter node.
 * @return Return value.
 */
static ui_error_t mock_empty_state_dom_node_destroy(struct ui_dom_node *node) {
  if (g_empty_state_mock_fail == 2) {
    (ui_dom_node_destroy)(node);
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_destroy)(node);
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_empty_state_dom_node_destroy
/** @endcond */
#endif

/**
 * @brief ui_empty_state_base_create.
 * @param out_state Parameter out_state.
 * @return Return value.
 */
ui_error_t ui_empty_state_base_create(struct ui_empty_state_base **out_state) {
  struct ui_empty_state_base *state = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  state = (struct ui_empty_state_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_empty_state_base));
  if (!state) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  memset(state, 0, sizeof(*state));
  state->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &state->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(state->base.shadow_root, "ui-empty-state");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_state = state;
  return UI_ERROR_NONE;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (state) {
    if (state->base.shadow_root) {
      rc = ui_error_coalesce_destroy(
          rc, ui_dom_node_destroy(state->base.shadow_root));
      state->base.shadow_root = NULL;
    }
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&state->base));
  }
  return rc;
}

/**
 * @brief Destroys a base empty state component.
 * @param state Pointer to the empty state component to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_empty_state_base_destroy(struct ui_empty_state_base *state) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (state->base.shadow_root) {
    rc = ui_error_coalesce_destroy(
        rc, ui_dom_node_destroy(state->base.shadow_root));
    state->base.shadow_root = NULL;
  }

  rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&state->base));
  return rc;
}

/**
 * @brief ui_empty_state_base_set_title.
 * @param state Parameter state.
 * @param text Parameter text.
 * @return Return value.
 */
ui_error_t ui_empty_state_base_set_title(struct ui_empty_state_base *state,
                                         const char *text) {
  if (!state || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dom_node_set_attribute(state->base.shadow_root, "data-title", text);
}

/**
 * @brief ui_empty_state_base_set_description.
 * @param state Parameter state.
 * @param text Parameter text.
 * @return Return value.
 */
ui_error_t
ui_empty_state_base_set_description(struct ui_empty_state_base *state,
                                    const char *text) {
  if (!state || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dom_node_set_attribute(state->base.shadow_root, "data-description",
                                   text);
}

/**
 * @brief ui_empty_state_base_bind_data.
 * @param widget Parameter widget.
 * @param signal Parameter signal.
 * @return Return value.
 */
ui_error_t ui_empty_state_base_bind_data(struct ui_empty_state_base *widget,
                                         struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
