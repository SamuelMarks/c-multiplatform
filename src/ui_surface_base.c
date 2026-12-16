/**
 * @file ui_surface_base.c
 * @brief Surface base component implementation.
 */
/* clang-format off */
#include "ui_surface_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for surface unit tests. */
int g_surface_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_component_destroy supporting fault injection.
 *
 * @param comp Component to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_surface_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_surface_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_surface_component_destroy
/** @endcond */
/**
 * @brief Mock wrapper for ui_dom_node_destroy supporting fault injection.
 *
 * @param node DOM node to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_surface_dom_node_destroy(struct ui_dom_node *node) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_surface_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_dom_node_destroy)(node));
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_surface_dom_node_destroy
/** @endcond */
#endif

/*
 * @brief Destroys an unstyled surface base component.
 *
 * @param surface The surface component to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_surface_base_destroy(struct ui_surface_base *surface) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!surface) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (surface->base.shadow_root) {
    rc = ui_error_coalesce_destroy(
        rc, ui_dom_node_destroy(surface->base.shadow_root));
    surface->base.shadow_root = NULL;
  }

  rc = ui_error_coalesce_destroy(rc, ui_component_destroy(&surface->base));
  return rc;
}

/**
 * @brief Creates a new unstyled surface base component.
 *
 * @param out_surface Pointer to output the initialized surface.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_surface_base_create(struct ui_surface_base **out_surface) {
  struct ui_surface_base *surface = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_surface) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  surface = (struct ui_surface_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_surface_base));
  if (!surface) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(surface, 0, sizeof(*surface));

  surface->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  surface->elevation = UI_ELEVATION_LEVEL_0;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &surface->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(surface->base.shadow_root, "ui-surface");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_surface = surface;
  surface = NULL;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (surface) {
    rc = ui_error_coalesce_destroy(rc, ui_surface_base_destroy(surface));
  }
  return rc;
}

/**
 * @brief Sets the elevation level of the surface.
 *
 * @param surface The surface component.
 * @param level The new elevation level.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_surface_base_set_elevation(struct ui_surface_base *surface,
                                         enum ui_elevation_level level) {
  char level_str[16];

  if (!surface) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  surface->elevation = level;

#if defined(_MSC_VER)
  sprintf_s(level_str, sizeof(level_str), "%d", (int)level);
#else
  sprintf(level_str, "%d", (int)level);
#endif

  return ui_dom_node_set_attribute(surface->base.shadow_root, "data-elevation",
                                   level_str);
}

/**
 * @brief Binds the data property.
 *
 * @param widget The surface widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_surface_base_bind_data(struct ui_surface_base *widget,
                                     struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
