/**
 * @file md3_file_uploader.h
 * @brief Material 3 Drag-and-Drop File Uploader component wrapping
 * ui_file_uploader_base.
 */

#ifndef MATERIAL3_MD3_FILE_UPLOADER_H
#define MATERIAL3_MD3_FILE_UPLOADER_H

/* clang-format off */
#include "ui_error.h"
#include "ui_file_uploader_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_file_uploader                                                         */
/* ========================================================================= */

/**
 * @struct md3_upload_file_item
 * @brief Individual file in an upload queue.
 */
struct md3_upload_file_item {
  char file_name[128]; /**< file_name[128] field. */
  size_t file_size;    /**< file_size field. */
  float progress;      /**< progress field. */
  int is_error;        /**< is_error field. */
};

/**
 * @struct md3_file_uploader
 * @brief Material 3 File Uploader component wrapping ui_file_uploader_base.
 */
struct md3_file_uploader {
  struct ui_file_uploader_base base;     /**< base field. */
  int max_files;                         /**< max_files field. */
  char allowed_formats[128];             /**< allowed_formats[128] field. */
  int is_drag_over;                      /**< is_drag_over field. */
  int is_expressive;                     /**< is_expressive field. */
  struct md3_upload_file_item files[32]; /**< files[32] field. */
  size_t file_count;                     /**< file_count field. */
};

/**
 * @brief Creates a Material 3 File Uploader.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_uploader Pointer to receive allocated uploader.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_file_uploader_create(
    struct ui_engine *engine, struct md3_file_uploader **out_uploader);

/**
 * @brief Destroys a Material 3 File Uploader.
 *
 * @param uploader Uploader instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_file_uploader_destroy(struct md3_file_uploader *uploader);

/**
 * @brief Sets maximum number of allowed files.
 *
 * @param uploader Uploader instance.
 * @param max_files Maximum file count limit.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_file_uploader_set_max_files(
    struct md3_file_uploader *uploader, int max_files);

/**
 * @brief Sets allowed file extensions (e.g. ".png,.jpg,.pdf").
 *
 * @param uploader Uploader instance.
 * @param formats Comma-separated extension list.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_file_uploader_set_allowed_formats(
    struct md3_file_uploader *uploader, const char *formats);

/**
 * @brief Enqueues a file for upload.
 *
 * @param uploader Uploader instance.
 * @param file_name Name of file.
 * @param file_size Size in bytes.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_file_uploader_add_file(struct md3_file_uploader *uploader,
                           const char *file_name, size_t file_size);

/**
 * @brief Updates upload progress for a specific queued file.
 *
 * @param uploader Uploader instance.
 * @param file_index Zero-based file queue index.
 * @param progress Fraction complete (0.0 to 1.0).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_file_uploader_set_file_progress(
    struct md3_file_uploader *uploader, int file_index, float progress);

/**
 * @brief Updates active drag-over highlight state.
 *
 * @param uploader Uploader instance.
 * @param drag_over 1 if pointer is dragging files over dropzone, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_file_uploader_set_drag_over(
    struct md3_file_uploader *uploader, int drag_over);

/**
 * @brief Enables or disables Expressive spring scaling on dragover.
 *
 * @param uploader Uploader instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_file_uploader_set_expressive(
    struct md3_file_uploader *uploader, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_FILE_UPLOADER_H */
