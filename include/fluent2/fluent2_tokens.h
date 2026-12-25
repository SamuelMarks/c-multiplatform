/**
 * @file fluent2_tokens.h
 * @brief Microsoft Fluent 2 semantic color tokens, corner radii, elevation, and
 * pluggable design-system registration.
 */

#ifndef FLUENT2_FLUENT2_TOKENS_H
#define FLUENT2_FLUENT2_TOKENS_H

/* clang-format off */
#include "ui_color_space.h"
#include "ui_design_system.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Fluent 2 standard control corner radius in logical pixels (4px). */
#define FLUENT2_RADIUS_CONTROL_PX 4.0f
/** @brief Fluent 2 card, flyout, and dialog corner radius in pixels (8px). */
#define FLUENT2_RADIUS_LAYER_PX 8.0f
/** @brief Fluent 2 circular / pill corner radius in pixels. */
#define FLUENT2_RADIUS_CIRCULAR_PX 9999.0f

/**
 * @struct fluent2_palette
 * @brief Resolved Light or Dark semantic color palette for Microsoft Fluent 2.
 */
struct fluent2_palette {
  ui_color_t brand;           /**< Primary brand fill (#0F6CBD / #2886DE) */
  ui_color_t brand_hover;     /**< Brand hover fill (#115EA3 / #3E95E6) */
  ui_color_t brand_pressed;   /**< Brand pressed fill (#0E4775 / #62ABF5) */
  ui_color_t brand_subtle;    /**< Subtle brand container tint */
  ui_color_t background;      /**< NeutralBackground2 canvas color */
  ui_color_t surface;         /**< NeutralBackground1 card/control color */
  ui_color_t surface_acrylic; /**< Translucent Acrylic surface color */
  ui_color_t stroke;          /**< NeutralStroke1 accessible border color */
  ui_color_t stroke_subtle;   /**< NeutralStroke2 divider border color */
  ui_color_t text_primary;    /**< NeutralForeground1 primary text */
  ui_color_t text_secondary;  /**< NeutralForeground2 secondary text */
  ui_color_t neutral_subtle;  /**< Subtle hover/selected row background */
  ui_color_t status_success;  /**< Success severity indicator */
  ui_color_t status_warning;  /**< Warning severity indicator */
  ui_color_t status_error;    /**< Danger/Error severity indicator */
};

/**
 * @brief Populates a Fluent 2 semantic color palette for Light or Dark mode.
 *
 * @param is_dark Non-zero for Fluent 2 Dark theme, 0 for Light theme.
 * @param out_palette Pointer to receive the initialized palette.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_palette_init(int is_dark, struct fluent2_palette *out_palette);

/**
 * @brief Retrieves the static `ui_design_system_vtable` for Fluent 2.
 *
 * @param out_vtable Pointer to receive the vtable pointer.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_design_system_get_vtable(
    const struct ui_design_system_vtable **out_vtable);

/**
 * @brief Registers `"fluent2"` with the global `ui_design_system` registry.
 *
 * @return UI_ERROR_NONE on success, or an error code from the registry.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_design_system_register(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FLUENT2_FLUENT2_TOKENS_H */
