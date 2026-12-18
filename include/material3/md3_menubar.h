/**
 * @file md3_menubar.h
 * @brief Material 3 Menubar component wrapping ui_menubar_base.
 */

#ifndef MATERIAL3_MD3_MENUBAR_H
#define MATERIAL3_MD3_MENUBAR_H

/* clang-format off */
#include "ui_component.h"
#include "ui_error.h"
#include "ui_menubar_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_menubar                                                               */
/* ========================================================================= */

/**
 * @struct md3_menubar
 * @brief Material 3 Menubar wrapping ui_menubar_base.
 */
struct md3_menubar {
  struct ui_menubar_base *base; /**< base field. */
  size_t item_count;            /**< item_count field. */
};

/**
 * @brief Creates a Material 3 Menubar.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_menubar Pointer to receive allocated menubar.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_menubar_create(struct ui_engine *engine, struct md3_menubar **out_menubar);

/**
 * @brief Destroys a Menubar instance.
 *
 * @param menubar Menubar to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_menubar_destroy(struct md3_menubar *menubar);

/**
 * @brief Appends a top-level menu item to the menubar.
 *
 * @param menubar Menubar instance.
 * @param item Menu item component.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_menubar_append_item(struct md3_menubar *menubar, struct ui_component *item);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_MENUBAR_H */
