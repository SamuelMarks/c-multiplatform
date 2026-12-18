/**
 * @file md3_rich_text_editor.h
 * @brief Material 3 Rich Text Editor surface component wrapping
 * ui_rich_text_editor_base.
 */

#ifndef MATERIAL3_MD3_RICH_TEXT_EDITOR_H
#define MATERIAL3_MD3_RICH_TEXT_EDITOR_H

/* clang-format off */
#include "ui_error.h"
#include "ui_rich_text_editor_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_rich_text_editor                                                      */
/* ========================================================================= */

/**
 * @struct md3_rich_text_editor
 * @brief Material 3 Rich Text Editor component wrapping
 * ui_rich_text_editor_base.
 */
struct md3_rich_text_editor {
  struct ui_rich_text_editor_base *base; /**< base field. */
  char text_buffer[2048];                /**< text_buffer[2048] field. */
  int is_expressive;                     /**< is_expressive field. */
};

/**
 * @brief Creates a Material 3 Rich Text Editor.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_editor Pointer to receive allocated editor.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_rich_text_editor_create(
    struct ui_engine *engine, struct md3_rich_text_editor **out_editor);

/**
 * @brief Destroys a Material 3 Rich Text Editor.
 *
 * @param editor Editor instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_rich_text_editor_destroy(struct md3_rich_text_editor *editor);

/**
 * @brief Sets raw text content for the editor.
 *
 * @param editor Editor instance.
 * @param text Content string.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_rich_text_editor_set_text(
    struct md3_rich_text_editor *editor, const char *text);

/**
 * @brief Applies inline or block formatting tag (bold, italic, h1, code).
 *
 * @param editor Editor instance.
 * @param format_tag Formatting tag name.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_rich_text_editor_apply_format(
    struct md3_rich_text_editor *editor, const char *format_tag);

/**
 * @brief Calculates current word count and character count.
 *
 * @param editor Editor instance.
 * @param out_words Pointer to receive word count.
 * @param out_chars Pointer to receive character count.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_rich_text_editor_get_word_count(const struct md3_rich_text_editor *editor,
                                    size_t *out_words, size_t *out_chars);

/**
 * @brief Performs undo operation.
 *
 * @param editor Editor instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_rich_text_editor_undo(struct md3_rich_text_editor *editor);

/**
 * @brief Performs redo operation.
 *
 * @param editor Editor instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_rich_text_editor_redo(struct md3_rich_text_editor *editor);

/**
 * @brief Enables or disables Expressive morphing toolbar highlight.
 *
 * @param editor Editor instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_rich_text_editor_set_expressive(
    struct md3_rich_text_editor *editor, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_RICH_TEXT_EDITOR_H */
