/**
 * @file gif_encoder.h
 * @brief Pure ISO C89 multi-frame GIF89a encoder with RGB888-centroid
 * median-cut palette quantization and variable-width (9-12 bit) LZW
 * compression.
 */

#ifndef SCREENSHOT_TOOL_GIF_ENCODER_H
#define SCREENSHOT_TOOL_GIF_ENCODER_H

/* clang-format off */
#include "ui_error.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Opaque multi-frame GIF89a stream encoder handle. */
struct gif_encoder;

/**
 * @brief Quantizes an RGBA8888 image buffer into a 256-color RGB888 palette and
 * indexed pixel array using exact-centroid median-cut partitioning.
 *
 * @param rgba Input top-down RGBA8888 pixel array (`pixel_count * 4` bytes).
 * @param pixel_count Number of pixels (`> 0`).
 * @param out_palette Output 768-byte RGB888 color table (`256 * 3` bytes).
 * @param out_indices Output indexed pixel buffer (`pixel_count` bytes).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_OUT_OF_MEMORY.
 */
ui_error_t gif_palette_quantize_rgba(const unsigned char *rgba,
                                     size_t pixel_count,
                                     unsigned char *out_palette,
                                     unsigned char *out_indices);

/**
 * @brief Opens a new GIF89a output file for multi-frame animation recording.
 *
 * @param filepath Destination `.gif` file path.
 * @param width Frame width in pixels (`1..65535`).
 * @param height Frame height in pixels (`1..65535`).
 * @param loop_count Loop count (`0` for infinite `NETSCAPE2.0` looping, `< 0`
 * for no loop block).
 * @param out_encoder Receives the allocated GIF encoder instance.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT,
 * UI_ERROR_OUT_OF_MEMORY, or UI_ERROR_IO_FAILED.
 */
ui_error_t gif_encoder_open(const char *filepath, int width, int height,
                            int loop_count, struct gif_encoder **out_encoder);

/**
 * @brief Appends a single top-down RGBA8888 frame to an open GIF89a stream.
 *
 * @param enc Active GIF encoder handle.
 * @param rgba_pixels Top-down RGBA8888 frame pixels (`width * height * 4`).
 * @param delay_cs Frame display duration in centiseconds (e.g. `2` = 50 FPS).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT,
 * UI_ERROR_OUT_OF_MEMORY, or UI_ERROR_IO_FAILED.
 */
ui_error_t gif_encoder_add_frame(struct gif_encoder *enc,
                                 const unsigned char *rgba_pixels,
                                 int delay_cs);

/**
 * @brief Finalizes the GIF89a trailer (`0x3B`), flushes and closes the file,
 * and frees the encoder.
 *
 * @param enc Active GIF encoder handle.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_IO_FAILED.
 */
ui_error_t gif_encoder_close(struct gif_encoder *enc);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SCREENSHOT_TOOL_GIF_ENCODER_H */
