/**
 * @file ui_hover_card_base.c
 * @brief ui_hover_card_base.c implementation.
 */
/*
 * @file ui_hover_card_base.c
 * @brief Implementation of hover card base component.
 */
/* clang-format off */
#include "ui_hover_card_base.h"
#include "ui_internal_mem.h"
#include "ui_css_parser.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for hover card tests. */
int g_hover_card_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_component_set_default_style.
 * @param comp Target component.
 * @param style Default stylesheet.
 * @return UI_ERROR_NONE or simulated failure.
 */
static ui_error_t
mock_hover_card_component_set_default_style(struct ui_component *comp,
                                            struct ui_css_stylesheet *style) {
  if (g_hover_card_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_set_default_style)(comp, style);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style                                         \
  mock_hover_card_component_set_default_style
/** @endcond */
#endif

/** @brief Default CSS stylesheet for hover card base component */
static const char *ui_hover_card_base_default_css =
    ".hover-card-container { "
    "position: absolute; "
    "display: none; "
    "} "
    ".hover-card-container[data-state=\"open\"] { "
    "display: block; "
    "}";

/**
 * @struct ui_hover_card_base
 * @brief ui_hover_card_base
 */
struct ui_hover_card_base {
  struct ui_component *component;       /**< component */
  struct ui_signal *open_signal;        /**< open_signal */
  struct ui_computed *animating_signal; /**< animating_signal */
};

/**
 * @brief Creates a new hover card base component.
 * @param[out] out_hover_card Pointer to store the created hover card.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_hover_card_base_create(struct ui_hover_card_base **out_hover_card) {
  struct ui_hover_card_base *hover_card = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_dom_node *root_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  hover_card = (struct ui_hover_card_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_hover_card_base));
  if (!hover_card) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(hover_card, 0, sizeof(*hover_card));

  rc = ui_component_create(&hover_card->component);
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

  rc = ui_dom_node_set_attribute(root_node, "class", "hover-card-container");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "data-state", "closed");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_css_parse_stylesheet(ui_hover_card_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_component_set_default_style(hover_card->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  hover_card->component->shadow_root = root_node;
  root_node = NULL;

  *out_hover_card = hover_card;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (hover_card->component) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_component_destroy(hover_card->component));
  }
  C_MULTIPLATFORM_FREE(hover_card);
  return rc;
}

/**
 * @brief Destroys a hover card base component.
 * @param[in,out] hover_card The hover card to destroy.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_hover_card_base_destroy(struct ui_hover_card_base *hover_card) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!hover_card) {
    return UI_ERROR_NONE;
  }
  if (hover_card->component) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_component_destroy(hover_card->component));
  }
  C_MULTIPLATFORM_FREE(hover_card);
  return rc;
}

/**
 * @brief Retrieves the underlying DOM component of the hover card.
 * @param[in,out] hover_card The hover card component.
 * @param[out] out_component Pointer to store the DOM component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_hover_card_base_get_component(struct ui_hover_card_base *hover_card,
                                 struct ui_component **out_component) {
  if (!hover_card || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = hover_card->component;
  return UI_ERROR_NONE;
}

/**
 * @brief Handles mouse enter events to potentially open the hover card.
 * @param[in,out] hover_card The hover card component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_hover_card_base_on_mouse_enter(struct ui_hover_card_base *hover_card) {
  if (!hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  /* In a real implementation, start open delay timer. */
  if (hover_card->component && hover_card->component->shadow_root) {
    return ui_dom_node_set_attribute(hover_card->component->shadow_root,
                                     "data-state", "open");
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Handles mouse leave events to potentially close the hover card.
 * @param[in,out] hover_card The hover card component.
 * @param[in] cursor_x The X coordinate of the cursor.
 * @param[in] cursor_y The Y coordinate of the cursor.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_hover_card_base_on_mouse_leave(struct ui_hover_card_base *hover_card,
                                  float cursor_x, float cursor_y) {
  if (cursor_x > 0.0f || cursor_y > 0.0f) {
  }
  if (!hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  /* In a real implementation, check if cursor is in safe polygon (triangle
   * towards hover card). */
  /* If not, start close delay timer or close immediately. */
  if (hover_card->component && hover_card->component->shadow_root) {
    return ui_dom_node_set_attribute(hover_card->component->shadow_root,
                                     "data-state", "closed");
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Binds the open state of the hover card to a signal.
 * @param[in,out] widget The hover card component.
 * @param[in,out] open_signal The signal representing the open state.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_hover_card_base_bind_open(struct ui_hover_card_base *widget,
                                        struct ui_signal *open_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->open_signal = open_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the computed signal indicating if the hover card is currently
 * animating.
 * @param[in,out] widget The hover card component.
 * @param[out] out_animating Pointer to store the computed signal.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_hover_card_base_get_animating_signal(struct ui_hover_card_base *widget,
                                        struct ui_computed **out_animating) {
  if (!widget || !out_animating) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_animating = widget->animating_signal;
  return UI_ERROR_NONE;
}
