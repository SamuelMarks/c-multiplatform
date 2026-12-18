/**
 * @file md3_rich_text_editor.c
 * @brief Implementation of Material 3 Rich Text Editor surface component
 * wrapping ui_rich_text_editor_base.
 */

/* clang-format off */
#include "material3/md3_rich_text_editor.h"
#include "material3/md3_media_workspace_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_rich_text_editor_base_create.
 * @param out Output editor pointer.
 * @param c Component pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_rich_text_editor_base_create(struct ui_rich_text_editor_base **out,
                                  struct ui_control_value_accessor *c) {
  if (g_md3_media_workspace_mock_fail == 14) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_rich_text_editor_base_create(out, c);
}

/**
 * @brief Mock for ui_rich_text_editor_base_destroy.
 * @param b Editor pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_rich_text_editor_base_destroy(struct ui_rich_text_editor_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 15) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc,
                                   (ui_rich_text_editor_base_destroy)(b));
}
/** @cond */
#undef ui_rich_text_editor_base_create
#define ui_rich_text_editor_base_create mock_rich_text_editor_base_create
#undef ui_rich_text_editor_base_destroy
#define ui_rich_text_editor_base_destroy mock_rich_text_editor_base_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_rich_text_editor                                                      */
/* ========================================================================= */

/** @brief md3_rich_text_editor_create function. */
ui_error_t
md3_rich_text_editor_create(struct ui_engine *engine,
                            struct md3_rich_text_editor **out_editor) {
  struct md3_rich_text_editor *rte;
  ui_error_t rc;

  if (engine == NULL || out_editor == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rte = (struct md3_rich_text_editor *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_rich_text_editor));
  if (rte == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(rte, 0, sizeof(struct md3_rich_text_editor));

  rc = ui_rich_text_editor_base_create(&rte->base, NULL);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(rte);
    return rc;
  }

  rte->text_buffer[0] = '\0';
  rte->is_expressive = 0;

  *out_editor = rte;
  return UI_ERROR_NONE;
}

/** @brief md3_rich_text_editor_destroy function. */
ui_error_t md3_rich_text_editor_destroy(struct md3_rich_text_editor *editor) {
  ui_error_t rc = UI_ERROR_NONE;

  if (editor == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (editor->base != NULL) {
    rc = ui_error_coalesce_destroy(
        rc, ui_rich_text_editor_base_destroy(editor->base));
    editor->base = NULL;
  }

  C_MULTIPLATFORM_FREE(editor);
  return rc;
}

/** @brief md3_rich_text_editor_set_text function. */
ui_error_t md3_rich_text_editor_set_text(struct md3_rich_text_editor *editor,
                                         const char *text) {
  if (editor == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (text == NULL) {
    editor->text_buffer[0] = '\0';
  } else {
#if defined(_MSC_VER)
    strncpy_s(editor->text_buffer, sizeof(editor->text_buffer), text,
              sizeof(editor->text_buffer) - 1);
#else
    strncpy(editor->text_buffer, text, sizeof(editor->text_buffer) - 1);
    editor->text_buffer[sizeof(editor->text_buffer) - 1] = '\0';
#endif
  }
  return UI_ERROR_NONE;
}

/** @brief md3_rich_text_editor_apply_format function. */
ui_error_t
md3_rich_text_editor_apply_format(struct md3_rich_text_editor *editor,
                                  const char *format_tag) {
  if (editor == NULL || format_tag == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/** @brief md3_rich_text_editor_get_word_count function. */
ui_error_t
md3_rich_text_editor_get_word_count(const struct md3_rich_text_editor *editor,
                                    size_t *out_words, size_t *out_chars) {
  const char *p;
  size_t words = 0;
  size_t chars = 0;
  int in_word = 0;

  if (editor == NULL || out_words == NULL || out_chars == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  p = editor->text_buffer;
  while (*p != '\0') {
    chars++;
    if (isspace((unsigned char)*p)) {
      in_word = 0;
    } else {
      if (!in_word) {
        words++;
        in_word = 1;
      }
    }
    p++;
  }

  *out_words = words;
  *out_chars = chars;
  return UI_ERROR_NONE;
}

/** @brief md3_rich_text_editor_undo function. */
ui_error_t md3_rich_text_editor_undo(struct md3_rich_text_editor *editor) {
  if (editor == NULL || editor->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_rich_text_editor_base_undo(editor->base);
}

/** @brief md3_rich_text_editor_redo function. */
ui_error_t md3_rich_text_editor_redo(struct md3_rich_text_editor *editor) {
  if (editor == NULL || editor->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_rich_text_editor_base_redo(editor->base);
}

/** @brief md3_rich_text_editor_set_expressive function. */
ui_error_t
md3_rich_text_editor_set_expressive(struct md3_rich_text_editor *editor,
                                    int enabled) {
  if (editor == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  editor->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
