/**
 * @file sampler_home.c
 * @brief Implementation of sampler home screen.
 */

/* clang-format off */
#include "sampler/sampler_home.h"
#include "sampler/sampler_top_app_bar.h"
#include "sampler/sampler_models.h"
#include "ui_card_base.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @struct sampler_home
 * @brief Material 3 Catalog Home Screen state and owned widgets.
 */
struct sampler_home {
  struct ui_dom_node *root_node;    /**< Root screen DOM node. */
  struct ui_dom_node *top_bar_node; /**< Top app bar DOM node. */
  struct ui_dom_node *grid_node;    /**< Grid container DOM node. */
  struct md3_card **cards;          /**< Array of Material 3 component cards. */
  size_t num_cards;                 /**< Number of cards in the cards array. */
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
 * @brief Creates a Material 3 outlined card representing a catalog component
 * and appends its DOM subtree to the parent grid.
 *
 * @param engine UI engine instance.
 * @param comp_model Catalog component metadata.
 * @param parent_grid Parent grid DOM node.
 * @param out_card Pointer receiving the created M3 card wrapper.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t create_component_card(
    struct ui_engine *engine, const struct sampler_component *comp_model,
    struct ui_dom_node *parent_grid, struct md3_card **out_card) {
  struct md3_card *card = NULL;
  struct ui_card_base *card_base = NULL;
  struct ui_component *comp = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  rc = sampler_from_ui_error(md3_card_create(engine, MD3_CARD_OUTLINED, &card),
                             SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(md3_card_set_title(card, comp_model->name),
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
      ui_dom_node_append_child(parent_grid, comp->shadow_root),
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
 * @brief Creates the Material 3 Catalog Home Screen.
 *
 * @param engine UI engine instance.
 * @param nav Navigation router instance.
 * @param out_screen Pointer receiving the allocated screen.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sampler_home_create(struct ui_engine *engine,
                                    struct sampler_nav *nav,
                                    struct sampler_home **out_screen) {
  struct sampler_home *screen = NULL;
  struct sampler_top_app_bar_config top_bar_config;
  const struct sampler_component *const *components = NULL;
  size_t num_components = 0;
  size_t i;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (engine == NULL || nav == NULL || out_screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  rc = sampler_catalog_get_components(&components, &num_components);
  if (rc != SAMPLER_SUCCESS) {
    return rc;
  }

  screen = (struct sampler_home *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct sampler_home));
  if (screen == NULL) {
    return SAMPLER_ERROR_OUT_OF_MEMORY;
  }
  memset(screen, 0, sizeof(*screen));

  /* 1. Create root container */
  rc = sampler_from_ui_error(
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &screen->root_node),
      SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(ui_dom_node_set_tag_name(screen->root_node, "div"),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_set_attribute(screen->root_node, "class",
                                "m3-catalog-screen m3-home-screen"),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 2. Top App Bar */
  memset(&top_bar_config, 0, sizeof(top_bar_config));
  top_bar_config.title = "Compose Material 3";
  top_bar_config.show_back_button = 0;
  top_bar_config.show_search_field = 1;
  top_bar_config.show_favorite_pin = 1;
  top_bar_config.is_favorite_pinned = 0;
  top_bar_config.show_theme_button = 1;
  top_bar_config.show_more_menu = 1;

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

  /* 3. Grid: Adaptive vertical grid hosting md3_card */
  rc = sampler_from_ui_error(
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &screen->grid_node),
      SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc =
      sampler_from_ui_error(ui_dom_node_set_tag_name(screen->grid_node, "main"),
                            SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_set_attribute(screen->grid_node, "class", "m3-home-grid"),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      ui_dom_node_append_child(screen->root_node, screen->grid_node),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  screen->num_cards = num_components;
  screen->cards = (struct md3_card **)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_card *) * num_components);
  if (screen->cards == NULL) {
    rc = SAMPLER_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  memset(screen->cards, 0, sizeof(struct md3_card *) * num_components);

  for (i = 0; i < num_components; i++) {
    rc = create_component_card(engine, components[i], screen->grid_node,
                               &screen->cards[i]);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
  }

  *out_screen = screen;
  screen = NULL;

cleanup:
  if (screen != NULL) {
    rc = sampler_error_coalesce_destroy(rc, sampler_home_destroy(&screen));
  }
  return rc;
}

/**
 * @brief Retrieves the root DOM node of the Material 3 home screen.
 *
 * @param screen M3 home screen instance.
 * @param out_root Pointer receiving the root DOM node.
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER.
 */
sampler_error_t sampler_home_get_root(const struct sampler_home *screen,
                                      struct ui_dom_node **out_root) {
  if (screen == NULL || out_root == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  *out_root = screen->root_node;
  return SAMPLER_SUCCESS;
}

/**
 * @brief Destroys the Material 3 home screen and all owned widgets and DOM
 * nodes.
 *
 * @param screen Pointer to screen pointer (set to NULL on completion).
 * @return SAMPLER_SUCCESS on success, or the first teardown error code.
 */
sampler_error_t sampler_home_destroy(struct sampler_home **screen) {
  size_t i;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (screen == NULL || *screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if ((*screen)->cards != NULL) {
    for (i = 0; i < (*screen)->num_cards; i++) {
      if ((*screen)->cards[i] != NULL) {
        rc = sampler_error_coalesce_ui_destroy(
            rc, md3_card_destroy((*screen)->cards[i]),
            SAMPLER_ERROR_DOM_ATTACH_FAILED);
      }
    }
    C_MULTIPLATFORM_FREE((*screen)->cards);
  }

  if ((*screen)->grid_node != NULL && (*screen)->grid_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, ui_dom_node_destroy((*screen)->grid_node),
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
