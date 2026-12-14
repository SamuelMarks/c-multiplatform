/**
 * @file ui_surface_base.c
 * @brief ui_surface_base.c implementation.
 */
/* clang-format off */
#include "ui_surface_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_surface_mock_fail = 0;

/**
 * @brief mock_surface_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t mock_surface_component_destroy(struct ui_component *comp) {
  if (g_surface_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_destroy)(comp);
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_surface_component_destroy
/** @endcond */

/**
 * @brief mock_surface_dom_node_destroy.
 * @param node Parameter node.
 * @return Return value.
 */
static ui_error_t mock_surface_dom_node_destroy(struct ui_dom_node *node) {
  if (g_surface_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_destroy)(node);
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_surface_dom_node_destroy
/** @endcond */
#endif

/**
 * @brief ui_surface_base_create.
 * @param out_surface Parameter out_surface.
 * @return Return value.
 */
ui_error_t ui_surface_base_create(struct ui_surface_base **out_surface) {
  struct ui_surface_base *surface;
  struct ui_component *base_comp;
  ui_error_t err;
  ui_error_t rc_cleanup;

  if (!out_surface) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_component_create(&base_comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  surface = (struct ui_surface_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_surface_base));
  if (!surface) {
    rc_cleanup = ui_component_destroy(base_comp);
    if (rc_cleanup != UI_ERROR_NONE) {
      return rc_cleanup;
    }
    return UI_ERROR_OUT_OF_MEMORY;
  }

  surface->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);

  surface->elevation = UI_ELEVATION_LEVEL_0;

  err =
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &surface->base.shadow_root);
  if (err != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(surface);
    return err;
  }

  err = ui_dom_node_set_tag_name(surface->base.shadow_root, "ui-surface");
  if (err != UI_ERROR_NONE) {
    rc_cleanup = ui_dom_node_destroy(surface->base.shadow_root);
    C_MULTIPLATFORM_FREE(surface);
    if (rc_cleanup != UI_ERROR_NONE) {
      return rc_cleanup;
    }
    return err;
  }

  *out_surface = surface;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_surface_base_set_elevation.
 * @param surface Parameter surface.
 * @param level Parameter level.
 * @return Return value.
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
 * @brief ui_surface_base_bind_data.
 * @param widget Parameter widget.
 * @param signal Parameter signal.
 * @return Return value.
 */
ui_error_t ui_surface_base_bind_data(struct ui_surface_base *widget,
                                     struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
