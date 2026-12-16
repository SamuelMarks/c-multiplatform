/**
 * @file md2_button.c
 * @brief Implementation of Material Design 2 Button component.
 */

/* clang-format off */
#include "material2/md2_button.h"
#include "ui_internal_mem.h"
#include "ui_component.h"
#include <string.h>
#include <ctype.h>
/* clang-format on */

/** @brief md2_button structure. */
struct md2_button {
  struct ui_component *component;  /**< component field. */
  struct ui_button_base *base;     /**< base field. */
  enum md2_button_variant variant; /**< variant field. */
};

/**
 * @brief write_uppercase function.
 * @param str Parameter `str`.
 */
static void write_uppercase(char *str) {
  while (*str) {
    *str = (char)toupper((unsigned char)*str);
    str++;
  }
}

/** @brief md2_button_create function. */
ui_error_t md2_button_create(struct ui_engine *engine,
                             enum md2_button_variant variant, const char *text,
                             struct md2_button **out_button) {
  struct md2_button *btn = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  btn = (struct md2_button *)C_MULTIPLATFORM_MALLOC(sizeof(struct md2_button));
  if (!btn) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(btn, 0, sizeof(*btn));

  btn->variant = variant;

  rc = ui_component_create(&btn->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_button_base_create(&btn->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (text) {
    rc = md2_button_set_text(btn, text);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  *out_button = btn;
  btn = NULL;

cleanup:
  if (btn) {
    md2_button_destroy(btn);
  }
  return rc;
}

/** @brief md2_button_destroy function. */
ui_error_t md2_button_destroy(struct md2_button *button) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (button->base) {
    rc = ui_error_coalesce_destroy(rc, ui_button_base_destroy(button->base));
  }
  if (button->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(button->component));
  }

  C_MULTIPLATFORM_FREE(button);
  return rc;
}

/** @brief md2_button_set_text function. */
ui_error_t md2_button_set_text(struct md2_button *button, const char *text) {
  char *upper_text;
  size_t len;
  ui_error_t rc;

  if (!button || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  len = strlen(text);
  upper_text = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
  if (!upper_text) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

#if defined(_MSC_VER)
  strcpy_s(upper_text, len + 1, text);
#else
  strcpy(upper_text, text);
#endif

  write_uppercase(upper_text);
  rc = ui_button_base_set_text(button->base, upper_text);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(upper_text);
    return rc;
  }
  C_MULTIPLATFORM_FREE(upper_text);

  return UI_ERROR_NONE;
}

/** @brief md2_button_set_on_click function. */
ui_error_t md2_button_set_on_click(struct md2_button *button,
                                   ui_button_on_click_t on_click,
                                   void *user_data) {
  if (!button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_button_base_set_on_click(button->base, on_click, user_data);
}

/** @brief md2_button_get_base function. */
ui_error_t md2_button_get_base(struct md2_button *button,
                               struct ui_button_base **out_base) {
  if (!button || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = button->base;
  return UI_ERROR_NONE;
}
