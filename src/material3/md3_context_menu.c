/**
 * @file md3_context_menu.c
 * @brief Implementation of Material 3 Context Menu component wrapping
 * ui_context_menu_base.
 */

/* clang-format off */
#include "material3/md3_context_menu.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_context_menu_base_create.
 * @param out Output context menu pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_context_menu_base_create(struct ui_context_menu_base **out) {
  if (g_md3_overlay_menus_mock_fail == 26) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_context_menu_base_create(out);
}

/**
 * @brief Mock for ui_context_menu_base_destroy.
 * @param b Context menu pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_context_menu_base_destroy(struct ui_context_menu_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 27) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_context_menu_base_destroy)(b));
}
/** @cond */
#undef ui_context_menu_base_create
#define ui_context_menu_base_create mock_context_menu_base_create
#undef ui_context_menu_base_destroy
#define ui_context_menu_base_destroy mock_context_menu_base_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Context Menu Implementation                                               */
/* ========================================================================= */

/** @brief md3_context_menu_create function. */
ui_error_t md3_context_menu_create(struct ui_engine *engine,
                                   struct md3_context_menu **out_context_menu) {
  struct md3_context_menu *cm;
  ui_error_t rc;

  if (!engine || !out_context_menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cm = (struct md3_context_menu *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_context_menu));
  if (!cm) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(cm, 0, sizeof(struct md3_context_menu));

  rc = ui_context_menu_base_create(&cm->base);
  if (rc != UI_ERROR_NONE) {
    md3_context_menu_destroy(cm);
    return rc;
  }

  *out_context_menu = cm;
  return UI_ERROR_NONE;
}

/** @brief md3_context_menu_destroy function. */
ui_error_t md3_context_menu_destroy(struct md3_context_menu *menu) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (menu->base) {
    rc =
        ui_error_coalesce_destroy(rc, ui_context_menu_base_destroy(menu->base));
  }

  C_MULTIPLATFORM_FREE(menu);
  return rc;
}

/** @brief md3_context_menu_open_at function. */
ui_error_t md3_context_menu_open_at(struct md3_context_menu *menu, int x, int y,
                                    int viewport_w, int viewport_h) {
  if (!menu || x < 0 || y < 0 || viewport_w <= 0 || viewport_h <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  menu->current_x = (x + 200 > viewport_w) ? (viewport_w - 200) : x;
  menu->current_y = (y + 150 > viewport_h) ? (viewport_h - 150) : y;
  menu->is_open = 1;
  return UI_ERROR_NONE;
}

/* ========================================================================= */
