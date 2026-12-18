/**
 * @file md3_command_palette.h
 * @brief Material 3 Command Palette component wrapping ui_command_palette_base.
 */

#ifndef MATERIAL3_MD3_COMMAND_PALETTE_H
#define MATERIAL3_MD3_COMMAND_PALETTE_H

/* clang-format off */
#include "ui_command_palette_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_command_palette                                                       */
/* ========================================================================= */

/**
 * @struct md3_command_item
 * @brief Action entry in a command palette.
 */
struct md3_command_item {
  char category[64]; /**< category[64] field. */
  char title[128];   /**< title[128] field. */
  char shortcut[32]; /**< shortcut[32] field. */
};

/**
 * @struct md3_command_palette
 * @brief Material 3 Command Palette wrapping ui_command_palette_base.
 */
struct md3_command_palette {
  struct ui_command_palette_base base;  /**< base field. */
  struct md3_command_item commands[64]; /**< commands[64] field. */
  size_t command_count;                 /**< command_count field. */
  int is_open;                          /**< is_open field. */
};

/**
 * @brief Creates a Material 3 Command Palette.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_palette Pointer to receive allocated command palette.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_command_palette_create(
    struct ui_engine *engine, struct md3_command_palette **out_palette);

/**
 * @brief Destroys a Command Palette instance.
 *
 * @param palette Command palette to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_command_palette_destroy(struct md3_command_palette *palette);

/**
 * @brief Registers a command destination or hotkey action.
 *
 * @param palette Command palette instance.
 * @param category Category section header.
 * @param title Action display text.
 * @param shortcut Optional keyboard shortcut accelerator tag.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_command_palette_add_action(
    struct md3_command_palette *palette, const char *category,
    const char *title, const char *shortcut);

/**
 * @brief Opens the modal command palette overlay.
 *
 * @param palette Command palette instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_command_palette_open(struct md3_command_palette *palette);

/**
 * @brief Closes the modal command palette overlay.
 *
 * @param palette Command palette instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_command_palette_close(struct md3_command_palette *palette);

/**
 * @brief Checks if command palette is open.
 *
 * @param palette Command palette instance.
 * @param out_is_open Pointer to receive 1 if open, 0 if closed.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_command_palette_is_open(
    const struct md3_command_palette *palette, int *out_is_open);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_COMMAND_PALETTE_H */
