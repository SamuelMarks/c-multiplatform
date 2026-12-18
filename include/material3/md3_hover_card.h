/**
 * @file md3_hover_card.h
 * @brief Material 3 Hover Card component wrapping ui_hover_card_base.
 */

#ifndef MATERIAL3_MD3_HOVER_CARD_H
#define MATERIAL3_MD3_HOVER_CARD_H

/* clang-format off */
#include "ui_error.h"
#include "ui_hover_card_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_hover_card                                                            */
/* ========================================================================= */

/**
 * @struct md3_hover_card
 * @brief Material 3 Hover Card wrapping ui_hover_card_base.
 */
struct md3_hover_card {
  struct ui_hover_card_base *base; /**< base field. */
  struct ui_dom_node *anchor_node; /**< anchor_node field. */
  int is_visible;                  /**< is_visible field. */
  float open_delay_ms;             /**< open_delay_ms field. */
  float close_delay_ms;            /**< close_delay_ms field. */
};

/**
 * @brief Creates a Material 3 Hover Card.
 *
 * @param engine Pointer to ui_engine instance.
 * @param anchor_node DOM node anchor element.
 * @param out_hover_card Pointer to receive allocated hover card.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_hover_card_create(struct ui_engine *engine, struct ui_dom_node *anchor_node,
                      struct md3_hover_card **out_hover_card);

/**
 * @brief Destroys a Hover Card instance.
 *
 * @param hover_card Hover card to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_hover_card_destroy(struct md3_hover_card *hover_card);

/**
 * @brief Simulates mouse entering the trigger anchor.
 *
 * @param hover_card Hover card instance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_hover_card_show(struct md3_hover_card *hover_card);

/**
 * @brief Simulates mouse leaving the trigger anchor.
 *
 * @param hover_card Hover card instance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_hover_card_hide(struct md3_hover_card *hover_card);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_HOVER_CARD_H */
