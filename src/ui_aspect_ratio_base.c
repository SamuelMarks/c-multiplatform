/**
 * @file ui_aspect_ratio_base.c
 * @brief Implementation of the aspect ratio container base component.
 */

/* clang-format off */
#include "ui_aspect_ratio_base.h"
#include "ui_internal_mem.h"
#include "ui_css_parser.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_aspect_ratio_mock_fail = 0;
/**
 * @brief Mock wrapper for ui_component_set_default_style.
 * @param component Target component.
 * @param style Default stylesheet.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t
mock_component_set_default_style(struct ui_component *component,
                                 struct ui_css_stylesheet *style) {
  if (g_aspect_ratio_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_set_default_style)(component, style);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_component_set_default_style
/** @endcond */
/**
 * @brief Mock wrapper for ui_component_destroy.
 * @param comp Target component.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t
mock_aspect_ratio_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_aspect_ratio_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_aspect_ratio_component_destroy
/** @endcond */
#endif

/** @brief Default CSS stylesheet for aspect ratio base component */
static const char *ui_aspect_ratio_base_default_css =
    ".aspect-ratio-container { "
    "position: relative; "
    "width: 100%; "
    "} "
    ".aspect-ratio-container::before { "
    "content: ''; "
    "display: block; "
    "padding-bottom: var(--aspect-ratio-padding, 100%); "
    "} "
    ".aspect-ratio-content { "
    "position: absolute; "
    "top: 0; "
    "left: 0; "
    "width: 100%; "
    "height: 100%; "
    "}";

/**
 * @struct ui_aspect_ratio_base
 * @struct ui_aspect_ratio_base
 * @brief Internal representation of an aspect ratio container.
 */
struct ui_aspect_ratio_base {
  struct ui_component *component; /**< The core UI component */
  float ratio;                    /**< The defined width/height ratio */
  struct ui_signal *ratio_signal; /**< Optional signal for binding the ratio */
};

/*
 * @brief Creates a new aspect ratio container base component.
 * @param out_aspect_ratio Output pointer receiving the created container.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t
ui_aspect_ratio_base_create(struct ui_aspect_ratio_base **out_aspect_ratio) {
  struct ui_aspect_ratio_base *ar = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_dom_node *root_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_aspect_ratio) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ar = (struct ui_aspect_ratio_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_aspect_ratio_base));
  if (!ar) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ar, 0, sizeof(*ar));
  ar->ratio = 1.0f; /* Default 1:1 */

  rc = ui_component_create(&ar->component);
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

  rc = ui_dom_node_set_attribute(root_node, "class", "aspect-ratio-container");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc =
      ui_css_parse_stylesheet(ui_aspect_ratio_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_component_set_default_style(ar->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  ar->component->shadow_root = root_node;
  root_node = NULL;

  *out_aspect_ratio = ar;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (ar->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(ar->component));
  }
  C_MULTIPLATFORM_FREE(ar);
  return rc;
}

/*
 * @brief Destroys an aspect ratio container base component.
 * @param aspect_ratio Container instance to destroy.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t
ui_aspect_ratio_base_destroy(struct ui_aspect_ratio_base *aspect_ratio) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!aspect_ratio) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_error_coalesce_destroy(rc,
                                 ui_component_destroy(aspect_ratio->component));
  C_MULTIPLATFORM_FREE(aspect_ratio);
  return rc;
}

/*
 * @brief Sets the width-to-height aspect ratio on the container.
 * @param aspect_ratio Container instance.
 * @param ratio Positive width/height ratio.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t
ui_aspect_ratio_base_set_ratio(struct ui_aspect_ratio_base *aspect_ratio,
                               float ratio) {
  char buffer[64]; /**< buffer */
  float padding_bottom;
  ui_error_t rc;

  if (!aspect_ratio) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (ratio <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  aspect_ratio->ratio = ratio;
  padding_bottom = (1.0f / ratio) * 100.0f;

#if defined(_MSC_VER)
  sprintf_s(buffer, sizeof(buffer), "%.2f%%", padding_bottom);
#else
  sprintf(buffer, "%.2f%%", padding_bottom);
#endif

  rc = ui_component_set_property(aspect_ratio->component,
                                 "--aspect-ratio-padding", buffer);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

/** @brief ui_aspect_ratio_base_get_component function. */
ui_error_t
ui_aspect_ratio_base_get_component(struct ui_aspect_ratio_base *aspect_ratio,
                                   struct ui_component **out_component) {
  if (!aspect_ratio || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = aspect_ratio->component;
  return UI_ERROR_NONE;
}

/** @brief ui_aspect_ratio_base_bind_ratio function. */
ui_error_t ui_aspect_ratio_base_bind_ratio(struct ui_aspect_ratio_base *widget,
                                           struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->ratio_signal = signal;
  return UI_ERROR_NONE;
}
