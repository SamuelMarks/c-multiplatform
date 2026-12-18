/**
 * @file md3_hover_card.c
 * @brief Implementation of Material 3 Hover Card component wrapping
 * ui_hover_card_base.
 */

/* clang-format off */
#include "material3/md3_hover_card.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global flag to simulate failures in mocked dependencies. */
int g_md3_overlay_menus_mock_fail = 0;

/**
 * @brief Mock for ui_hover_card_base_create.
 * @param out Output hover card pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_hover_card_base_create(struct ui_hover_card_base **out) {
  if (g_md3_overlay_menus_mock_fail == 7) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_hover_card_base_create)(out);
}

/**
 * @brief Mock for ui_hover_card_base_destroy.
 * @param b Hover card pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_hover_card_base_destroy(struct ui_hover_card_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 8) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_hover_card_base_destroy)(b));
}

/**
 * @brief Mock for ui_hover_card_base_on_mouse_enter.
 * @param b Hover card pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_hover_card_base_on_mouse_enter(struct ui_hover_card_base *b) {
  if (g_md3_overlay_menus_mock_fail == 9) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_hover_card_base_on_mouse_enter(b);
}

/**
 * @brief Mock for ui_hover_card_base_on_mouse_leave.
 * @param b Hover card pointer.
 * @param x Mouse X coordinate.
 * @param y Mouse Y coordinate.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_hover_card_base_on_mouse_leave(struct ui_hover_card_base *b, float x,
                                    float y) {
  if (g_md3_overlay_menus_mock_fail == 10) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_hover_card_base_on_mouse_leave(b, x, y);
}
/** @cond */
#undef ui_hover_card_base_create
#define ui_hover_card_base_create mock_hover_card_base_create
#undef ui_hover_card_base_destroy
#define ui_hover_card_base_destroy mock_hover_card_base_destroy
#undef ui_hover_card_base_on_mouse_enter
#define ui_hover_card_base_on_mouse_enter mock_hover_card_base_on_mouse_enter
#undef ui_hover_card_base_on_mouse_leave
#define ui_hover_card_base_on_mouse_leave mock_hover_card_base_on_mouse_leave
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Hover Card Implementation                                                 */
/* ========================================================================= */

/** @brief md3_hover_card_create function. */
ui_error_t md3_hover_card_create(struct ui_engine *engine,
                                 struct ui_dom_node *anchor_node,
                                 struct md3_hover_card **out_hover_card) {
  struct md3_hover_card *hc;
  ui_error_t rc;

  if (!engine || !anchor_node || !out_hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  hc = (struct md3_hover_card *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_hover_card));
  if (!hc) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(hc, 0, sizeof(struct md3_hover_card));
  hc->anchor_node = anchor_node;
  hc->is_visible = 0;
  hc->open_delay_ms = 300.0f;
  hc->close_delay_ms = 200.0f;

  rc = ui_hover_card_base_create(&hc->base);
  if (rc != UI_ERROR_NONE) {
    md3_hover_card_destroy(hc);
    return rc;
  }

  *out_hover_card = hc;
  return UI_ERROR_NONE;
}

/** @brief md3_hover_card_destroy function. */
ui_error_t md3_hover_card_destroy(struct md3_hover_card *hover_card) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (hover_card->base) {
    rc = ui_error_coalesce_destroy(
        rc, ui_hover_card_base_destroy(hover_card->base));
  }

  C_MULTIPLATFORM_FREE(hover_card);
  return rc;
}

/** @brief md3_hover_card_show function. */
ui_error_t md3_hover_card_show(struct md3_hover_card *hover_card) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_hover_card_base_on_mouse_enter(hover_card->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  hover_card->is_visible = 1;

  return UI_ERROR_NONE;
}

/** @brief md3_hover_card_hide function. */
ui_error_t md3_hover_card_hide(struct md3_hover_card *hover_card) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!hover_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_hover_card_base_on_mouse_leave(hover_card->base, 0.0f, 0.0f);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  hover_card->is_visible = 0;

  return UI_ERROR_NONE;
}

/* ========================================================================= */
