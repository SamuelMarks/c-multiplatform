/**
 * @file md3_action_sheet.h
 * @brief Material 3 Action Sheet component wrapping ui_action_sheet_base.
 */

#ifndef MATERIAL3_MD3_ACTION_SHEET_H
#define MATERIAL3_MD3_ACTION_SHEET_H

/* clang-format off */
#include "ui_action_sheet_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_action_sheet                                                          */
/* ========================================================================= */

/**
 * @struct md3_action_sheet_item
 * @brief Stacked action item inside an action sheet.
 */
struct md3_action_sheet_item {
  char label[64]; /**< label[64] field. */
  char icon[32];  /**< icon[32] field. */
};

/**
 * @struct md3_action_sheet
 * @brief Material 3 Action Sheet wrapping ui_action_sheet_base.
 */
struct md3_action_sheet {
  struct ui_action_sheet_base *base;        /**< base field. */
  struct md3_action_sheet_item actions[16]; /**< actions[16] field. */
  size_t action_count;                      /**< action_count field. */
  char cancel_label[64];                    /**< cancel_label[64] field. */
  int is_open;                              /**< is_open field. */
};

/**
 * @brief Creates a Material 3 Action Sheet.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_sheet Pointer to receive allocated action sheet.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_action_sheet_create(
    struct ui_engine *engine, struct md3_action_sheet **out_sheet);

/**
 * @brief Destroys an Action Sheet instance.
 *
 * @param sheet Action sheet to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_action_sheet_destroy(struct md3_action_sheet *sheet);

/**
 * @brief Appends an action button option to the action sheet.
 *
 * @param sheet Action sheet instance.
 * @param label Action button label text.
 * @param icon Optional Material Symbols icon name.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_action_sheet_add_action(
    struct md3_action_sheet *sheet, const char *label, const char *icon);

/**
 * @brief Sets dedicated cancel action button label separated by an 8dp gap.
 *
 * @param sheet Action sheet instance.
 * @param cancel_label Cancel button text label.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_action_sheet_set_cancel_action(
    struct md3_action_sheet *sheet, const char *cancel_label);

/**
 * @brief Toggles action sheet open/close state.
 *
 * @param sheet Action sheet instance.
 * @param is_open 1 to open sheet, 0 to close.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_action_sheet_set_open(struct md3_action_sheet *sheet, int is_open);

/**
 * @brief Checks if action sheet is currently open.
 *
 * @param sheet Action sheet instance.
 * @param out_is_open Pointer to receive 1 if open, 0 if closed.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_action_sheet_is_open(
    const struct md3_action_sheet *sheet, int *out_is_open);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_ACTION_SHEET_H */
