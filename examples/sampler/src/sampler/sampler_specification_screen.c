/**
 * @file sampler_specification_screen.c
 * @brief Implementation of specification screen strictly composing
 * md3_top_app_bar and md3_card.
 */

/* clang-format off */
#include "sampler/sampler_specification_screen.h"
#include "ui_card_base.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @struct sampler_specification_screen
 * @brief Specification selector screen composing M3 Top App Bar and Cards.
 */
struct sampler_specification_screen {
  struct md3_top_app_bar *top_bar; /**< Material 3 top app bar widget. */
  struct md3_card *m2_card;      /**< Card navigating to Material 2 catalog. */
  struct md3_card *m3_card;      /**< Card navigating to Material 3 catalog. */
  struct ui_dom_node *root_node; /**< Root screen DOM node. */
};

/**
 * @brief Maps a UI engine error code to a sampler error code.
 *
 * @param u_rc UI engine error code.
 * @param fallback Fallback sampler error code.
 * @return Mapped sampler error code.
 */
static sampler_error_t sampler_from_ui_error(ui_error_t u_rc,
                                             sampler_error_t fallback) {
  if (u_rc == UI_ERROR_NONE) {
    return SAMPLER_SUCCESS;
  }
  return (u_rc == UI_ERROR_OUT_OF_MEMORY) ? SAMPLER_ERROR_OUT_OF_MEMORY
                                          : fallback;
}

/**
 * @brief Creates a DOM element node with an optional CSS class attribute.
 *
 * @param tag HTML tag name.
 * @param class_name Optional CSS class attribute string.
 * @param out_node Pointer receiving the created DOM node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t
sampler_create_element_with_class(const char *tag, const char *class_name,
                                  struct ui_dom_node **out_node) {
  struct ui_dom_node *node = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  rc =
      sampler_from_ui_error(ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node),
                            SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(ui_dom_node_set_tag_name(node, tag),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  if (class_name != NULL) {
    rc = sampler_from_ui_error(
        ui_dom_node_set_attribute(node, "class", class_name),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
  }

  *out_node = node;
  node = NULL;

cleanup:
  if (node != NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(node),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  return rc;
}

/**
 * @brief Creates a DOM text node and appends it to a parent element.
 *
 * @param parent Parent DOM element node.
 * @param text Text content string.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t sampler_create_text_child(struct ui_dom_node *parent,
                                                 const char *text) {
  struct ui_dom_node *text_node = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  rc = sampler_from_ui_error(
      ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node),
      SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(ui_dom_node_set_text_content(text_node, text),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(ui_dom_node_append_child(parent, text_node),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  text_node = NULL;

cleanup:
  if (text_node != NULL && text_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(text_node),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  return rc;
}

/**
 * @brief Creates the specification selector screen.
 *
 * @param engine UI engine instance.
 * @param nav Navigation router instance.
 * @param out_screen Pointer receiving the allocated screen.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sampler_specification_screen_create(
    struct ui_engine *engine, struct sampler_nav *nav,
    struct sampler_specification_screen **out_screen) {
  struct sampler_specification_screen *screen = NULL;
  struct md3_top_app_bar_config top_bar_config;
  struct ui_dom_node *content = NULL;
  struct ui_dom_node *header = NULL;
  struct ui_top_app_bar_base *base_bar = NULL;
  struct ui_component *base_comp = NULL;
  struct ui_card_base *m2_base = NULL;
  struct ui_component *m2_comp = NULL;
  struct ui_card_base *m3_base = NULL;
  struct ui_component *m3_comp = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (out_screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }
  if (engine == NULL || nav == NULL) {
    return SAMPLER_ERROR_INVALID_ARGUMENT;
  }

  screen = (struct sampler_specification_screen *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct sampler_specification_screen));
  if (screen == NULL) {
    return SAMPLER_ERROR_OUT_OF_MEMORY;
  }
  memset(screen, 0, sizeof(*screen));

  /* 1. Create root screen container */
  rc = sampler_create_element_with_class(
      "div", "m3-catalog-screen m3-specification-screen", &screen->root_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 2. Instantiate Material 3 Top App Bar widget from material3 library */
  memset(&top_bar_config, 0, sizeof(top_bar_config));
  top_bar_config.variant = MD3_TOP_APP_BAR_SMALL;
  top_bar_config.title = "Compose Material Catalog";

  rc = sampler_from_ui_error(
      md3_top_app_bar_create(engine, &top_bar_config, &screen->top_bar),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      md3_top_app_bar_get_base(screen->top_bar, &base_bar),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  if (base_bar != NULL) {
    rc = sampler_from_ui_error(
        ui_top_app_bar_base_get_component(base_bar, &base_comp),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
  }
  if (base_comp == NULL || base_comp->shadow_root == NULL) {
    rc = SAMPLER_ERROR_DOM_ATTACH_FAILED;
    goto cleanup;
  }
  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->root_node, base_comp->shadow_root),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  base_comp->shadow_root = NULL;

  /* 3. Create content area */
  rc = sampler_create_element_with_class("main", "m3-specification-content",
                                         &content);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->root_node, content),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 4. Section heading: "Specifications" */
  rc = sampler_create_element_with_class("h2", "m3-specification-heading",
                                         &header);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_create_text_child(header, "Specifications");
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(ui_dom_node_append_child(content, header),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 5. Instantiate Material 3 Card widget for Material Design 2 specification
   */
  rc = sampler_from_ui_error(
      md3_card_create(engine, MD3_CARD_OUTLINED, &screen->m2_card),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(
      md3_card_set_title(screen->m2_card, "Material Design"),
      SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(
      md3_card_set_subtitle(screen->m2_card,
                            "Material Design 2 components and features"),
      SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(md3_card_get_base(screen->m2_card, &m2_base),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  if (m2_base != NULL) {
    rc = sampler_from_ui_error(ui_card_base_get_component(m2_base, &m2_comp),
                               SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    if (m2_comp != NULL && m2_comp->shadow_root != NULL) {
      rc = sampler_from_ui_error(
          ui_dom_node_append_child(content, m2_comp->shadow_root),
          SAMPLER_ERROR_DOM_ATTACH_FAILED);
      if (rc != SAMPLER_SUCCESS) {
        goto cleanup;
      }
      m2_comp->shadow_root = NULL;
    }
  }

  /* 6. Instantiate Material 3 Card widget for Material Design 3 specification
   */
  rc = sampler_from_ui_error(
      md3_card_create(engine, MD3_CARD_OUTLINED, &screen->m3_card),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(
      md3_card_set_title(screen->m3_card, "Material Design 3"),
      SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(
      md3_card_set_subtitle(screen->m3_card,
                            "Material Design 3 components and features"),
      SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(md3_card_get_base(screen->m3_card, &m3_base),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  if (m3_base != NULL) {
    rc = sampler_from_ui_error(ui_card_base_get_component(m3_base, &m3_comp),
                               SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    if (m3_comp != NULL && m3_comp->shadow_root != NULL) {
      rc = sampler_from_ui_error(
          ui_dom_node_append_child(content, m3_comp->shadow_root),
          SAMPLER_ERROR_DOM_ATTACH_FAILED);
      if (rc != SAMPLER_SUCCESS) {
        goto cleanup;
      }
      m3_comp->shadow_root = NULL;
    }
  }

  *out_screen = screen;
  screen = NULL;

cleanup:
  if (header != NULL && header->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(header),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if (content != NULL && content->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(content),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if (screen != NULL) {
    rc = sampler_error_coalesce_destroy(
        rc, sampler_specification_screen_destroy(&screen));
  }
  return rc;
}

/**
 * @brief Retrieves the root DOM node of the specification screen.
 *
 * @param screen Specification screen instance.
 * @param out_root Pointer receiving the root DOM node.
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER.
 */
sampler_error_t sampler_specification_screen_get_root(
    const struct sampler_specification_screen *screen,
    struct ui_dom_node **out_root) {
  if (screen == NULL || out_root == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  *out_root = screen->root_node;
  return SAMPLER_SUCCESS;
}

/**
 * @brief Destroys the specification screen and all owned widgets and DOM nodes.
 *
 * @param screen Pointer to screen pointer (set to NULL on completion).
 * @return SAMPLER_SUCCESS on success, or the first teardown error code.
 */
sampler_error_t sampler_specification_screen_destroy(
    struct sampler_specification_screen **screen) {
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (screen == NULL || *screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if ((*screen)->m3_card != NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc,
                                           md3_card_destroy((*screen)->m3_card),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if ((*screen)->m2_card != NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc,
                                           md3_card_destroy((*screen)->m2_card),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if ((*screen)->top_bar != NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, md3_top_app_bar_destroy((*screen)->top_bar),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if ((*screen)->root_node != NULL && (*screen)->root_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, ui_dom_node_destroy((*screen)->root_node),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }

  C_MULTIPLATFORM_FREE(*screen);
  *screen = NULL;

  return rc;
}
