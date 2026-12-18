/**
 * @file md3_color_picker.h
 * @brief Material 3 Color Picker component wrapping ui_color_picker_base.
 */

#ifndef MATERIAL3_MD3_COLOR_PICKER_H
#define MATERIAL3_MD3_COLOR_PICKER_H

/* clang-format off */
#include "ui_color_picker_base.h"
#include "ui_control_value_accessor.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_color_picker                                                          */
/* ========================================================================= */

/**
 * @struct md3_color_picker
 * @brief Material 3 Color Picker wrapping ui_color_picker_base.
 */
struct md3_color_picker {
  struct ui_color_picker_base *base;    /**< base field. */
  struct ui_control_value_accessor cva; /**< cva field. */
  struct ui_color_hsv hsv;              /**< hsv field. */
  struct ui_color_rgb rgb;              /**< rgb field. */
  char hex_string[16];                  /**< hex_string[16] field. */
};

/**
 * @brief Creates a Material 3 Color Picker.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_picker Pointer to receive allocated color picker.
 * @param out_cva Optional pointer to receive CVA handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_color_picker_create(
    struct ui_engine *engine, struct md3_color_picker **out_picker,
    struct ui_control_value_accessor **out_cva);

/**
 * @brief Destroys a Color Picker instance.
 *
 * @param picker Color picker to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_color_picker_destroy(struct md3_color_picker *picker);

/**
 * @brief Sets color using HSV color coordinates.
 *
 * @param picker Color picker instance.
 * @param h Hue in degrees [0, 360).
 * @param s Saturation in [0.0, 1.0].
 * @param v Value/brightness in [0.0, 1.0].
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_color_picker_set_hsv(
    struct md3_color_picker *picker, double h, double s, double v);

/**
 * @brief Gets current HSV color coordinates.
 *
 * @param picker Color picker instance.
 * @param out_h Pointer to receive hue.
 * @param out_s Pointer to receive saturation.
 * @param out_v Pointer to receive value.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_color_picker_get_hsv(const struct md3_color_picker *picker, double *out_h,
                         double *out_s, double *out_v);

/**
 * @brief Sets color using RGB color channels.
 *
 * @param picker Color picker instance.
 * @param r Red channel [0, 255].
 * @param g Green channel [0, 255].
 * @param b Blue channel [0, 255].
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_color_picker_set_rgb(struct md3_color_picker *picker, unsigned char r,
                         unsigned char g, unsigned char b);

/**
 * @brief Gets current RGB color channels.
 *
 * @param picker Color picker instance.
 * @param out_r Pointer to receive red channel.
 * @param out_g Pointer to receive green channel.
 * @param out_b Pointer to receive blue channel.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_color_picker_get_rgb(
    const struct md3_color_picker *picker, unsigned char *out_r,
    unsigned char *out_g, unsigned char *out_b);

/**
 * @brief Sets color from hexadecimal string representation.
 *
 * @param picker Color picker instance.
 * @param hex Hex color string (e.g. "#FF5722").
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_color_picker_set_hex(struct md3_color_picker *picker, const char *hex);

/**
 * @brief Gets current color as hexadecimal string.
 *
 * @param picker Color picker instance.
 * @param out_hex Buffer to receive hex string.
 * @param hex_size Capacity of out_hex buffer (at least 8 bytes).
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_color_picker_get_hex(
    const struct md3_color_picker *picker, char *out_hex, size_t hex_size);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_COLOR_PICKER_H */
