/**
 * @file md3_file_uploader.c
 * @brief Implementation of Material 3 Drag-and-Drop File Uploader component
 * wrapping ui_file_uploader_base.
 */

/* clang-format off */
#include "material3/md3_file_uploader.h"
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
 * @brief Mock for ui_file_uploader_init.
 * @param b Uploader base pointer.
 * @param mf Max files count.
 * @param x X coordinate.
 * @param y Y coordinate.
 * @param w Width.
 * @param h Height.
 * @param c Component pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_file_uploader_init(struct ui_file_uploader_base *b,
                                          int mf, int x, int y, int w, int h,
                                          struct ui_control_value_accessor *c) {
  if (g_md3_media_workspace_mock_fail == 11) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_file_uploader_init(b, mf, x, y, w, h, c);
}

/**
 * @brief Mock for ui_file_uploader_destroy.
 * @param b Uploader base pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_file_uploader_destroy(struct ui_file_uploader_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 12) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_file_uploader_destroy)(b));
}

/** @cond */
#undef ui_file_uploader_init
#define ui_file_uploader_init mock_file_uploader_init
#undef ui_file_uploader_destroy
#define ui_file_uploader_destroy mock_file_uploader_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_file_uploader                                                         */
/* ========================================================================= */

/** @brief md3_file_uploader_create function. */
ui_error_t md3_file_uploader_create(struct ui_engine *engine,
                                    struct md3_file_uploader **out_uploader) {
  struct md3_file_uploader *u;
  ui_error_t rc;

  if (engine == NULL || out_uploader == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  u = (struct md3_file_uploader *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_file_uploader));
  if (u == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(u, 0, sizeof(struct md3_file_uploader));

  rc = ui_file_uploader_init(&u->base, 10, 0, 0, 300, 200, NULL);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(u);
    return rc;
  }

  u->max_files = 10;
  u->allowed_formats[0] = '\0';
  u->is_drag_over = 0;
  u->is_expressive = 0;
  u->file_count = 0;

  *out_uploader = u;
  return UI_ERROR_NONE;
}

/** @brief md3_file_uploader_destroy function. */
ui_error_t md3_file_uploader_destroy(struct md3_file_uploader *uploader) {
  ui_error_t rc = UI_ERROR_NONE;

  if (uploader == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(rc, ui_file_uploader_destroy(&uploader->base));

  C_MULTIPLATFORM_FREE(uploader);
  return rc;
}

/** @brief md3_file_uploader_set_max_files function. */
ui_error_t md3_file_uploader_set_max_files(struct md3_file_uploader *uploader,
                                           int max_files) {
  if (uploader == NULL || max_files <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  uploader->max_files = max_files;
  uploader->base.max_files = max_files;
  return UI_ERROR_NONE;
}

/** @brief md3_file_uploader_set_allowed_formats function. */
ui_error_t
md3_file_uploader_set_allowed_formats(struct md3_file_uploader *uploader,
                                      const char *formats) {
  if (uploader == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (formats == NULL) {
    uploader->allowed_formats[0] = '\0';
  } else {
#if defined(_MSC_VER)
    strncpy_s(uploader->allowed_formats, sizeof(uploader->allowed_formats),
              formats, sizeof(uploader->allowed_formats) - 1);
#else
    strncpy(uploader->allowed_formats, formats,
            sizeof(uploader->allowed_formats) - 1);
    uploader->allowed_formats[sizeof(uploader->allowed_formats) - 1] = '\0';
#endif
  }
  return UI_ERROR_NONE;
}

/** @brief md3_file_uploader_add_file function. */
ui_error_t md3_file_uploader_add_file(struct md3_file_uploader *uploader,
                                      const char *file_name, size_t file_size) {
  if (uploader == NULL || file_name == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (uploader->file_count < 32 &&
      (int)uploader->file_count < uploader->max_files) {
#if defined(_MSC_VER)
    strncpy_s(uploader->files[uploader->file_count].file_name,
              sizeof(uploader->files[0].file_name), file_name,
              sizeof(uploader->files[0].file_name) - 1);
#else
    strncpy(uploader->files[uploader->file_count].file_name, file_name,
            sizeof(uploader->files[0].file_name) - 1);
    uploader->files[uploader->file_count]
        .file_name[sizeof(uploader->files[0].file_name) - 1] = '\0';
#endif
    uploader->files[uploader->file_count].file_size = file_size;
    uploader->files[uploader->file_count].progress = 0.0f;
    uploader->files[uploader->file_count].is_error = 0;
    uploader->file_count++;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_OUT_OF_MEMORY;
}

/** @brief md3_file_uploader_set_file_progress function. */
ui_error_t
md3_file_uploader_set_file_progress(struct md3_file_uploader *uploader,
                                    int file_index, float progress) {
  if (uploader == NULL || file_index < 0 ||
      (size_t)file_index >= uploader->file_count || progress < 0.0f ||
      progress > 1.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  uploader->files[file_index].progress = progress;
  return UI_ERROR_NONE;
}

/** @brief md3_file_uploader_set_drag_over function. */
ui_error_t md3_file_uploader_set_drag_over(struct md3_file_uploader *uploader,
                                           int drag_over) {
  if (uploader == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  uploader->is_drag_over = drag_over ? 1 : 0;
  uploader->base.state = drag_over ? UI_FILE_UPLOADER_STATE_DRAG_OVER
                                   : UI_FILE_UPLOADER_STATE_IDLE;
  return UI_ERROR_NONE;
}

/** @brief md3_file_uploader_set_expressive function. */
ui_error_t md3_file_uploader_set_expressive(struct md3_file_uploader *uploader,
                                            int enabled) {
  if (uploader == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  uploader->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
