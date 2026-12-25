/**
 * @file fluent2_tokens.c
 * @brief Microsoft Fluent 2 semantic token resolution and design-system driver.
 */

/* clang-format off */
#include "fluent2/fluent2_tokens.h"
#include <string.h>
/* clang-format on */

/** @brief Active theme state for the registered Fluent 2 design system. */
static int g_fluent2_is_dark = 0;

ui_error_t fluent2_palette_init(int is_dark,
                                struct fluent2_palette *out_palette) {
  if (!out_palette) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (is_dark) {
    out_palette->brand = UI_COLOR_ARGB(255, 40, 134, 222);
    out_palette->brand_hover = UI_COLOR_ARGB(255, 62, 149, 230);
    out_palette->brand_pressed = UI_COLOR_ARGB(255, 98, 171, 245);
    out_palette->brand_subtle = UI_COLOR_ARGB(64, 40, 134, 222);
    out_palette->background = UI_COLOR_ARGB(255, 32, 31, 30);
    out_palette->surface = UI_COLOR_ARGB(255, 41, 40, 39);
    out_palette->surface_acrylic = UI_COLOR_ARGB(224, 45, 44, 43);
    out_palette->stroke = UI_COLOR_ARGB(255, 82, 80, 78);
    out_palette->stroke_subtle = UI_COLOR_ARGB(255, 59, 58, 57);
    out_palette->text_primary = UI_COLOR_ARGB(255, 255, 255, 255);
    out_palette->text_secondary = UI_COLOR_ARGB(255, 200, 198, 196);
    out_palette->neutral_subtle = UI_COLOR_ARGB(255, 52, 51, 49);
    out_palette->status_success = UI_COLOR_ARGB(255, 84, 176, 52);
    out_palette->status_warning = UI_COLOR_ARGB(255, 252, 225, 0);
    out_palette->status_error = UI_COLOR_ARGB(255, 232, 17, 35);
  } else {
    out_palette->brand = UI_COLOR_ARGB(255, 15, 108, 189);
    out_palette->brand_hover = UI_COLOR_ARGB(255, 17, 94, 163);
    out_palette->brand_pressed = UI_COLOR_ARGB(255, 14, 71, 117);
    out_palette->brand_subtle = UI_COLOR_ARGB(36, 15, 108, 189);
    out_palette->background = UI_COLOR_ARGB(255, 250, 249, 248);
    out_palette->surface = UI_COLOR_ARGB(255, 255, 255, 255);
    out_palette->surface_acrylic = UI_COLOR_ARGB(232, 252, 252, 252);
    out_palette->stroke = UI_COLOR_ARGB(255, 209, 209, 209);
    out_palette->stroke_subtle = UI_COLOR_ARGB(255, 234, 234, 234);
    out_palette->text_primary = UI_COLOR_ARGB(255, 36, 36, 36);
    out_palette->text_secondary = UI_COLOR_ARGB(255, 97, 97, 97);
    out_palette->neutral_subtle = UI_COLOR_ARGB(255, 243, 242, 241);
    out_palette->status_success = UI_COLOR_ARGB(255, 16, 124, 65);
    out_palette->status_warning = UI_COLOR_ARGB(255, 247, 99, 12);
    out_palette->status_error = UI_COLOR_ARGB(255, 197, 15, 31);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Initializes Fluent 2 design-system state for `engine`.
 * @param engine Engine handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t fluent2_ds_init(struct ui_engine *engine) {
  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  g_fluent2_is_dark = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Shuts down Fluent 2 design-system state for `engine`.
 * @param engine Engine handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t fluent2_ds_shutdown(struct ui_engine *engine) {
  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  g_fluent2_is_dark = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Applies `"light"` or `"dark"` Fluent 2 theme mode.
 * @param engine Engine handle.
 * @param theme_name Theme identifier (`"light"` or `"dark"`).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT /
 * UI_ERROR_NOT_FOUND.
 */
static ui_error_t fluent2_ds_apply_theme(struct ui_engine *engine,
                                         const char *theme_name) {
  if (!engine || !theme_name) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (strcmp(theme_name, "dark") == 0) {
    g_fluent2_is_dark = 1;
    return UI_ERROR_NONE;
  }
  if (strcmp(theme_name, "light") == 0) {
    g_fluent2_is_dark = 0;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NOT_FOUND;
}

/**
 * @brief Resolves a Fluent 2 CSS design token by name.
 * @param token_name CSS custom property key.
 * @param out_token Destination token struct.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_NOT_FOUND.
 */
static ui_error_t fluent2_ds_resolve_token(const char *token_name,
                                           struct ui_design_token *out_token) {
  if (!token_name || !out_token) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  memset(out_token, 0, sizeof(struct ui_design_token));

  if (strcmp(token_name, "--fluent2-color-brand") == 0) {
    out_token->name = "--fluent2-color-brand";
    out_token->type = UI_TOKEN_TYPE_COLOR;
    out_token->value.color_val = g_fluent2_is_dark
                                     ? UI_COLOR_ARGB(255, 40, 134, 222)
                                     : UI_COLOR_ARGB(255, 15, 108, 189);
  } else if (strcmp(token_name, "--fluent2-color-bg") == 0) {
    out_token->name = "--fluent2-color-bg";
    out_token->type = UI_TOKEN_TYPE_COLOR;
    out_token->value.color_val = g_fluent2_is_dark
                                     ? UI_COLOR_ARGB(255, 32, 31, 30)
                                     : UI_COLOR_ARGB(255, 250, 249, 248);
  } else if (strcmp(token_name, "--fluent2-color-surface") == 0) {
    out_token->name = "--fluent2-color-surface";
    out_token->type = UI_TOKEN_TYPE_COLOR;
    out_token->value.color_val = g_fluent2_is_dark
                                     ? UI_COLOR_ARGB(255, 41, 40, 39)
                                     : UI_COLOR_ARGB(255, 255, 255, 255);
  } else if (strcmp(token_name, "--fluent2-radius-control") == 0) {
    out_token->name = "--fluent2-radius-control";
    out_token->type = UI_TOKEN_TYPE_NUMBER;
    out_token->value.number_val = FLUENT2_RADIUS_CONTROL_PX;
  } else if (strcmp(token_name, "--fluent2-radius-layer") == 0) {
    out_token->name = "--fluent2-radius-layer";
    out_token->type = UI_TOKEN_TYPE_NUMBER;
    out_token->value.number_val = FLUENT2_RADIUS_LAYER_PX;
  } else {
    return UI_ERROR_NOT_FOUND;
  }

  return UI_ERROR_NONE;
}

/** @brief Static Fluent 2 design-system operations vtable. */
static const struct ui_design_system_vtable g_fluent2_ds_vtable = {
    fluent2_ds_init, fluent2_ds_shutdown, fluent2_ds_apply_theme,
    fluent2_ds_resolve_token};

ui_error_t fluent2_design_system_get_vtable(
    const struct ui_design_system_vtable **out_vtable) {
  if (!out_vtable) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_vtable = &g_fluent2_ds_vtable;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_design_system_register(void) {
  return ui_design_system_register("fluent2", &g_fluent2_ds_vtable);
}
