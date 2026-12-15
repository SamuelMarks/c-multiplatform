/**
 * @file md2_card.c
 * @brief Implementation of Material Design 2 Card component wrapping
 * ui_card_base.
 */

/* clang-format off */
#include "material2/md2_card.h"
#include "ui_component.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure flag for ui_card_base_get_component. */
int g_md2_card_mock_get_comp_fail = 0;

/** @brief Mock wrapper for ui_card_base_get_component. */
static ui_error_t
mock_md2_card_base_get_component(struct ui_card_base *card,
                                 struct ui_component **out_comp) {
  if (g_md2_card_mock_get_comp_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_card_base_get_component)(card, out_comp);
}
#undef ui_card_base_get_component
/** @cond */
#define ui_card_base_get_component mock_md2_card_base_get_component
/** @endcond */
#endif

/** @brief md2_card structure. */
struct md2_card {
  struct ui_card_base *base;     /**< base field. */
  enum md2_card_variant variant; /**< variant field. */
  char title[64];                /**< title[64] field. */
  char subtitle[64];             /**< subtitle[64] field. */
};

/** @brief md2_card_create function. */
ui_error_t md2_card_create(struct ui_engine *engine,
                           enum md2_card_variant variant,
                           struct md2_card **out_card) {
  struct md2_card *card = NULL;
  struct ui_component *comp = NULL;
  const char *cls = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (engine == NULL || out_card == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  card = (struct md2_card *)C_MULTIPLATFORM_MALLOC(sizeof(struct md2_card));
  if (card == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(card, 0, sizeof(*card));

  card->variant = variant;

  rc = ui_card_base_create(&card->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_card_base_get_component(card->base, &comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  cls = (variant == MD2_CARD_OUTLINED) ? "md2-card md2-card-outlined"
                                       : "md2-card md2-card-elevated";
  rc = ui_dom_node_set_attribute(comp->shadow_root, "class", cls);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_card = card;
  card = NULL;

cleanup:
  if (card != NULL) {
    md2_card_destroy(card);
  }
  return rc;
}

/** @brief md2_card_destroy function. */
ui_error_t md2_card_destroy(struct md2_card *card) {
  ui_error_t rc = UI_ERROR_NONE;

  if (card == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (card->base != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_card_base_destroy(card->base));
    card->base = NULL;
  }

  C_MULTIPLATFORM_FREE(card);
  return rc;
}

/** @brief md2_card_get_base function. */
ui_error_t md2_card_get_base(struct md2_card *card,
                             struct ui_card_base **out_base) {
  if (card == NULL || out_base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = card->base;
  return UI_ERROR_NONE;
}

/** @brief md2_card_set_title function. */
ui_error_t md2_card_set_title(struct md2_card *card, const char *title) {
  ui_error_t rc = UI_ERROR_NONE;

  if (card == NULL || title == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_card_base_set_title(card->base, title);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(card->title, sizeof(card->title), title, _TRUNCATE);
#else
  strncpy(card->title, title, sizeof(card->title) - 1);
  card->title[sizeof(card->title) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md2_card_set_subtitle function. */
ui_error_t md2_card_set_subtitle(struct md2_card *card, const char *subtitle) {
  ui_error_t rc = UI_ERROR_NONE;

  if (card == NULL || subtitle == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_card_base_set_subtitle(card->base, subtitle);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(card->subtitle, sizeof(card->subtitle), subtitle, _TRUNCATE);
#else
  strncpy(card->subtitle, subtitle, sizeof(card->subtitle) - 1);
  card->subtitle[sizeof(card->subtitle) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}
