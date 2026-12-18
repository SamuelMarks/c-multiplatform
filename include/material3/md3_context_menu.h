/**
 * @file md3_context_menu.h
 * @brief Material 3 Context Menu component wrapping ui_context_menu_base.
 */

#ifndef MATERIAL3_MD3_CONTEXT_MENU_H
#define MATERIAL3_MD3_CONTEXT_MENU_H

/* clang-format off */
#include "ui_context_menu_base.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_context_menu                                                          */
/* ========================================================================= */

/**
 * @struct md3_context_menu
 * @brief Material 3 Context Menu wrapping ui_context_menu_base.
 */
struct md3_context_menu {
  struct ui_context_menu_base *base; /**< base field. */
  int is_open;                       /**< is_open field. */
  int current_x;                     /**< current_x field. */
  int current_y;                     /**< current_y field. */
};

/**
 * @brief Creates a Material 3 Context Menu.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_context_menu Pointer to receive allocated context menu.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_context_menu_create(
    struct ui_engine *engine, struct md3_context_menu **out_context_menu);

/**
 * @brief Destroys a Context Menu instance.
 *
 * @param menu Context menu to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_context_menu_destroy(struct md3_context_menu *menu);

/**
 * @brief Opens the context menu at target coordinates with viewport collision
 * clamping.
 *
 * @param menu Context menu instance.
 * @param x Screen X coordinate.
 * @param y Screen Y coordinate.
 * @param viewport_w Viewport width.
 * @param viewport_h Viewport height.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_context_menu_open_at(struct md3_context_menu *menu, int x, int y,
                         int viewport_w, int viewport_h);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_CONTEXT_MENU_H */
