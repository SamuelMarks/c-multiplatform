/**
 * @file sampler_component_screen.c
 * @brief Implementation of component details screen.
 */

/* clang-format off */
#include "sampler/sampler_component_screen.h"
#include "sampler/sampler_top_app_bar.h"
#include "material3/md3_card.h"
#include "ui_card_base.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @struct sampler_component_screen
 * @brief Component details screen state and owned widgets.
 */
struct sampler_component_screen {
  struct ui_dom_node *root_node;    /**< Root screen DOM node. */
  struct ui_dom_node *top_bar_node; /**< Top app bar DOM node. */
  struct ui_dom_node *content_node; /**< Main content container DOM node. */
  struct md3_card **example_cards;  /**< Array of example M3 cards. */
  size_t num_examples;              /**< Number of example cards. */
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
 * @brief Creates an M3 elevated card representing a component example and
 * appends its DOM subtree to the parent content node.
 *
 * @param engine UI engine instance.
 * @param example_model Example metadata model.
 * @param parent_content Parent content DOM node.
 * @param out_card Pointer receiving the created M3 card wrapper.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t create_example_card(
    struct ui_engine *engine, const struct sampler_example *example_model,
    struct ui_dom_node *parent_content, struct md3_card **out_card) {
  struct md3_card *card = NULL;
  struct ui_card_base *card_base = NULL;
  struct ui_component *comp = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  rc = sampler_from_ui_error(md3_card_create(engine, MD3_CARD_ELEVATED, &card),
                             SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(md3_card_set_title(card, example_model->name),
                             SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(md3_card_get_base(card, &card_base),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  if (card_base != NULL) {
    rc = sampler_from_ui_error(ui_card_base_get_component(card_base, &comp),
                               SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
  }

  if (comp == NULL || comp->shadow_root == NULL) {
    rc = SAMPLER_ERROR_DOM_ATTACH_FAILED;
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(parent_content, comp->shadow_root),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  comp->shadow_root = NULL;

  *out_card = card;
  card = NULL;

cleanup:
  if (card != NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, md3_card_destroy(card),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  return rc;
}

/**
 * @brief Creates a component details screen displaying examples.
 *
 * @param engine UI engine instance.
 * @param nav Navigation router instance.
 * @param component Component catalog metadata.
 * @param out_screen Pointer receiving the allocated screen.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_component_screen_create(struct ui_engine *engine,
                                struct sampler_nav *nav,
                                const struct sampler_component *component,
                                struct sampler_component_screen **out_screen) {
  struct sampler_component_screen *screen = NULL;
  struct sampler_top_app_bar_config top_bar_config;
  struct ui_dom_node *hero_node = NULL;
  struct ui_dom_node *icon_node = NULL;
  struct ui_dom_node *desc_node = NULL;
  struct ui_dom_node *examples_header = NULL;
  size_t i;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (engine == NULL || nav == NULL || component == NULL ||
      out_screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  screen = (struct sampler_component_screen *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct sampler_component_screen));
  if (screen == NULL) {
    return SAMPLER_ERROR_OUT_OF_MEMORY;
  }
  memset(screen, 0, sizeof(*screen));

  /* 1. Create root screen container */
  rc = sampler_create_element_with_class(
      "div", "m3-catalog-screen m3-component-screen", &screen->root_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 2. Instantiate Material 3 Top App Bar */
  memset(&top_bar_config, 0, sizeof(top_bar_config));
  top_bar_config.title = component->name;
  top_bar_config.show_back_button = 1;
  top_bar_config.show_search_field = 0;
  top_bar_config.show_favorite_pin = 0;
  top_bar_config.show_theme_button = 0;
  top_bar_config.show_more_menu = 0;

  rc = sampler_top_app_bar_create(engine, &top_bar_config,
                                  &screen->top_bar_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->root_node, screen->top_bar_node),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 3. Create content area */
  rc = sampler_create_element_with_class("main", "m3-component-content",
                                         &screen->content_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->root_node, screen->content_node),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 4. Hero icon */
  rc =
      sampler_create_element_with_class("div", "m3-component-hero", &hero_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->content_node, hero_node),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_create_element_with_class(
      "i", "material-symbols-outlined m3-hero-icon", &icon_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_create_text_child(icon_node, "widgets");
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  rc = sampler_from_ui_error(ui_dom_node_append_child(hero_node, icon_node),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 5. Description */
  rc = sampler_create_element_with_class("p", "m3-component-description",
                                         &desc_node);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_create_text_child(desc_node, component->description);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->content_node, desc_node),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 6. Examples list */
  if (component->examples_count > 0) {
    rc = sampler_create_element_with_class("h2", "m3-examples-heading",
                                           &examples_header);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    rc = sampler_create_text_child(examples_header, "Examples");
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    rc = sampler_from_ui_error(
        ui_dom_node_append_child(screen->content_node, examples_header),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }

    screen->num_examples = component->examples_count;
    screen->example_cards = (struct md3_card **)C_MULTIPLATFORM_MALLOC(
        sizeof(struct md3_card *) * component->examples_count);
    if (screen->example_cards == NULL) {
      rc = SAMPLER_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }

    memset(screen->example_cards, 0,
           sizeof(struct md3_card *) * component->examples_count);

    for (i = 0; i < component->examples_count; i++) {
      rc = create_example_card(engine, &component->examples[i],
                               screen->content_node, &screen->example_cards[i]);
      if (rc != SAMPLER_SUCCESS) {
        goto cleanup;
      }
    }
  }

  *out_screen = screen;
  screen = NULL;

cleanup:
  if (examples_header != NULL && examples_header->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc,
                                           ui_dom_node_destroy(examples_header),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if (desc_node != NULL && desc_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(desc_node),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if (icon_node != NULL && icon_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(icon_node),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if (hero_node != NULL && hero_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, ui_dom_node_destroy(hero_node),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  if (screen != NULL) {
    rc = sampler_error_coalesce_destroy(
        rc, sampler_component_screen_destroy(&screen));
  }
  return rc;
}

/**
 * @brief Retrieves the root DOM node of the component details screen.
 *
 * @param screen Component details screen instance.
 * @param out_root Pointer receiving the root DOM node.
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER.
 */
sampler_error_t
sampler_component_screen_get_root(const struct sampler_component_screen *screen,
                                  struct ui_dom_node **out_root) {
  if (screen == NULL || out_root == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  *out_root = screen->root_node;
  return SAMPLER_SUCCESS;
}

/**
 * @brief Destroys the component details screen and all owned widgets and DOM
 * nodes.
 *
 * @param screen Pointer to screen pointer (set to NULL on completion).
 * @return SAMPLER_SUCCESS on success, or the first teardown error code.
 */
sampler_error_t
sampler_component_screen_destroy(struct sampler_component_screen **screen) {
  size_t i;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (screen == NULL || *screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if ((*screen)->example_cards != NULL) {
    for (i = 0; i < (*screen)->num_examples; i++) {
      if ((*screen)->example_cards[i] != NULL) {
        rc = sampler_error_coalesce_ui_destroy(
            rc, md3_card_destroy((*screen)->example_cards[i]),
            SAMPLER_ERROR_DOM_ATTACH_FAILED);
      }
    }
    C_MULTIPLATFORM_FREE((*screen)->example_cards);
  }

  if ((*screen)->content_node != NULL &&
      (*screen)->content_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, ui_dom_node_destroy((*screen)->content_node),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }

  if ((*screen)->top_bar_node != NULL &&
      (*screen)->top_bar_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, ui_dom_node_destroy((*screen)->top_bar_node),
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
