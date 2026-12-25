/**
 * @file ui_renderer_gles2.h
 * @brief OpenGL ES 2.0 / Desktop OpenGL 2.0 / WebGL 1.0 renderer backend API.
 */
#ifndef UI_RENDERER_GLES2_H
#define UI_RENDERER_GLES2_H

/* clang-format off */
#include "ui_error.h"
#include "ui_renderer.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Creates a GLES 2.0 / WebGL 1.0 renderer backend.
 *
 * @param out_backend Pointer to receive the allocated backend.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_renderer_gles2_create(struct ui_renderer_backend **out_backend);

/**
 * @brief Uploads raw 32-bit RGBA pixel data into a GLES2 texture handle created
 * by `backend->create_texture`.
 *
 * @param backend Initialized GLES2 renderer backend.
 * @param texture_handle Texture handle returned by `backend->create_texture`.
 * @param width Pixel width of `rgba_pixels` (must be > 0).
 * @param height Pixel height of `rgba_pixels` (must be > 0).
 * @param rgba_pixels Non-NULL pointer to `width * height * 4` RGBA8 bytes.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_renderer_gles2_upload_texture_rgba(
    struct ui_renderer_backend *backend, void *texture_handle, int width,
    int height, const unsigned char *rgba_pixels);

/**
 * @brief Destroys a GLES 2.0 renderer backend.
 *
 * @param backend The backend to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_renderer_gles2_destroy(struct ui_renderer_backend *backend);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_RENDERER_GLES2_H */
