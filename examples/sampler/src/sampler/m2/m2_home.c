/**
 * @file m2_home.c
 * @brief Implementation of Material 2 Catalog Home Screen.
 */

/* clang-format off */
#include "sampler/m2/m2_home.h"
#include "material2/md2_top_app_bar.h"
#include "material2/md2_card.h"
#include "sampler/sampler_models.h"
#include "ui_card_base.h"
#include "ui_top_app_bar_base.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @struct m2_home_screen
 * @brief Material 2 Catalog Home Screen state and owned widgets.
 */
struct m2_home_screen {
  struct ui_dom_node *root_node;   /**< Root screen DOM node. */
  struct md2_top_app_bar *top_bar; /**< Material 2 top app bar widget. */
  struct ui_dom_node *grid_node;   /**< Grid container DOM node. */
  struct md2_card **cards;         /**< Array of Material 2 component cards. */
  size_t num_cards;                /**< Number of cards in the cards array. */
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
 * @brief Creates a Material 2 component card and appends its DOM subtree to the
 * parent grid.
 *
 * @param engine UI engine instance.
 * @param comp_model Catalog component metadata.
 * @param parent_grid Parent grid DOM node.
 * @param out_card Pointer receiving the created M2 card wrapper.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t create_m2_component_card(
    struct ui_engine *engine, const struct sampler_component *comp_model,
    struct ui_dom_node *parent_grid, struct md2_card **out_card) {
  struct md2_card *card = NULL;
  struct ui_card_base *card_base = NULL;
  struct ui_component *comp = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  rc = sampler_from_ui_error(
      md2_card_create(engine, 0 /* MD2_CARD_ELEVATED */, &card),
      SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(md2_card_set_title(card, comp_model->name),
                             SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(md2_card_get_base(card, &card_base),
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
    rc = sampler_error_coalesce_ui_destroy(rc, md2_card_destroy(card),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  return rc;
}

/**
 * @brief Creates the Material 2 Catalog Home Screen.
 *
 * @param engine UI engine instance.
 * @param nav Navigation router instance.
 * @param out_screen Pointer receiving the allocated screen.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t m2_home_create(struct ui_engine *engine,
                               struct sampler_nav *nav,
                               struct m2_home_screen **out_screen) {
  struct m2_home_screen *screen = NULL;
  const struct sampler_component *const *components = NULL;
  struct ui_top_app_bar_base *base_bar = NULL;
  struct ui_component *base_comp = NULL;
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

  screen = (struct m2_home_screen *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct m2_home_screen));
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
                                "m2-catalog-screen m2-home-screen"),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  /* 2. M2 Top App Bar */
  rc = sampler_from_ui_error(
      md2_top_app_bar_create(engine, 0, "Material Design", &screen->top_bar),
      SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(
      md2_top_app_bar_get_base(screen->top_bar, &base_bar),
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

  /* 3. Grid: Adaptive vertical grid hosting md2_card */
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
      ui_dom_node_set_attribute(screen->grid_node, "class", "m2-home-grid"),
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
  screen->cards = (struct md2_card **)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md2_card *) * num_components);
  if (screen->cards == NULL) {
    rc = SAMPLER_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  memset(screen->cards, 0, sizeof(struct md2_card *) * num_components);

  for (i = 0; i < num_components; i++) {
    rc = create_m2_component_card(engine, components[i], screen->grid_node,
                                  &screen->cards[i]);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
  }

  *out_screen = screen;
  screen = NULL;

cleanup:
  if (screen != NULL) {
    rc = sampler_error_coalesce_destroy(rc, m2_home_destroy(&screen));
  }
  return rc;
}

/**
 * @brief Retrieves the root DOM node of the Material 2 home screen.
 *
 * @param screen M2 home screen instance.
 * @param out_root Pointer receiving the root DOM node.
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER.
 */
sampler_error_t m2_home_get_root(const struct m2_home_screen *screen,
                                 struct ui_dom_node **out_root) {
  if (screen == NULL || out_root == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  *out_root = screen->root_node;
  return SAMPLER_SUCCESS;
}

/**
 * @brief Destroys the Material 2 home screen and all owned widgets and DOM
 * nodes.
 *
 * @param screen Pointer to screen pointer (set to NULL on completion).
 * @return SAMPLER_SUCCESS on success, or the first teardown error code.
 */
sampler_error_t m2_home_destroy(struct m2_home_screen **screen) {
  size_t i;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (screen == NULL || *screen == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if ((*screen)->cards != NULL) {
    for (i = 0; i < (*screen)->num_cards; i++) {
      if ((*screen)->cards[i] != NULL) {
        rc = sampler_error_coalesce_ui_destroy(
            rc, md2_card_destroy((*screen)->cards[i]),
            SAMPLER_ERROR_DOM_ATTACH_FAILED);
      }
    }
    C_MULTIPLATFORM_FREE((*screen)->cards);
  }

  if ((*screen)->top_bar != NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, md2_top_app_bar_destroy((*screen)->top_bar),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }

  if ((*screen)->grid_node != NULL && (*screen)->grid_node->parent == NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, ui_dom_node_destroy((*screen)->grid_node),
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
