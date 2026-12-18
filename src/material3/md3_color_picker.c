/**
 * @file md3_color_picker.c
 * @brief Implementation of Material 3 Color Picker component wrapping
 * ui_color_picker_base.
 */

/* clang-format off */
#include "material3/md3_color_picker.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_color_picker_base_create.
 * @param out Output color picker pointer.
 * @param cva Control value accessor.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_color_picker_base_create(struct ui_color_picker_base **out,
                              struct ui_control_value_accessor *cva) {
  if (g_md3_overlay_menus_mock_fail == 31) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_color_picker_base_create(out, cva);
}

/**
 * @brief Mock for ui_color_picker_base_destroy.
 * @param b Color picker pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_color_picker_base_destroy(struct ui_color_picker_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 32) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_color_picker_base_destroy)(b));
}

/**
 * @brief Mock for ui_color_picker_hsv_to_rgb.
 * @param hsv Input HSV color.
 * @param rgb Output RGB color.
 * @return ui_error_t result code.
 */
static ui_error_t mock_color_picker_hsv_to_rgb(const struct ui_color_hsv *hsv,
                                               struct ui_color_rgb *rgb) {
  if (g_md3_overlay_menus_mock_fail == 33) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_color_picker_hsv_to_rgb(hsv, rgb);
}

/**
 * @brief Mock for ui_color_picker_rgb_to_hex.
 * @param rgb Input RGB color.
 * @param out Output hex buffer.
 * @param sz Size of hex buffer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_color_picker_rgb_to_hex(const struct ui_color_rgb *rgb,
                                               char *out, size_t sz) {
  if (g_md3_overlay_menus_mock_fail == 34) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_color_picker_rgb_to_hex(rgb, out, sz);
}

/**
 * @brief Mock for ui_color_picker_rgb_to_hsv.
 * @param rgb Input RGB color.
 * @param hsv Output HSV color.
 * @return ui_error_t result code.
 */
static ui_error_t mock_color_picker_rgb_to_hsv(const struct ui_color_rgb *rgb,
                                               struct ui_color_hsv *hsv) {
  if (g_md3_overlay_menus_mock_fail == 35) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_color_picker_rgb_to_hsv(rgb, hsv);
}

/**
 * @brief Mock for ui_color_picker_hex_to_rgb.
 * @param hex Input hex string.
 * @param rgb Output RGB color.
 * @return ui_error_t result code.
 */
static ui_error_t mock_color_picker_hex_to_rgb(const char *hex,
                                               struct ui_color_rgb *rgb) {
  if (g_md3_overlay_menus_mock_fail == 36) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_color_picker_hex_to_rgb(hex, rgb);
}
/** @cond */
#undef ui_color_picker_base_create
#define ui_color_picker_base_create mock_color_picker_base_create
#undef ui_color_picker_base_destroy
#define ui_color_picker_base_destroy mock_color_picker_base_destroy
#undef ui_color_picker_hsv_to_rgb
#define ui_color_picker_hsv_to_rgb mock_color_picker_hsv_to_rgb
#undef ui_color_picker_rgb_to_hex
#define ui_color_picker_rgb_to_hex mock_color_picker_rgb_to_hex
#undef ui_color_picker_rgb_to_hsv
#define ui_color_picker_rgb_to_hsv mock_color_picker_rgb_to_hsv
#undef ui_color_picker_hex_to_rgb
#define ui_color_picker_hex_to_rgb mock_color_picker_hex_to_rgb
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Color Picker Implementation                                               */
/* ========================================================================= */

/**
 * @brief md3_cp_cva_write_value function.
 * @param component Parameter `component`.
 * @param value Parameter `value`.
 * @return Result of `md3_cp_cva_write_value` (`ui_error_t`).
 */
static ui_error_t md3_cp_cva_write_value(void *component,
                                         union ui_signal_payload value) {
  struct md3_color_picker *picker;
  const struct ui_color_rgb *rgb;

  if (!component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  picker = (struct md3_color_picker *)component;
  rgb = (const struct ui_color_rgb *)value.ptr_val;
  if (rgb) {
    return md3_color_picker_set_rgb(picker, rgb->r, rgb->g, rgb->b);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief md3_cp_cva_set_disabled_state function.
 * @param component Parameter `component`.
 * @param is_disabled Parameter `is_disabled`.
 * @return Result of `md3_cp_cva_set_disabled_state` (`ui_error_t`).
 */
static ui_error_t md3_cp_cva_set_disabled_state(void *component,
                                                ui_bool_t is_disabled) {
  if (!component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (is_disabled != UI_TRUE && is_disabled != UI_FALSE) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_create function. */
ui_error_t md3_color_picker_create(struct ui_engine *engine,
                                   struct md3_color_picker **out_picker,
                                   struct ui_control_value_accessor **out_cva) {
  struct md3_color_picker *cp;
  ui_error_t rc;

  if (!engine || !out_picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cp = (struct md3_color_picker *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_color_picker));
  if (!cp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(cp, 0, sizeof(struct md3_color_picker));
  cp->hsv.h = 0.0;
  cp->hsv.s = 1.0;
  cp->hsv.v = 1.0;
  cp->rgb.r = 255;
  cp->rgb.g = 0;
  cp->rgb.b = 0;

#if defined(_MSC_VER)
  strncpy_s(cp->hex_string, sizeof(cp->hex_string), "#FF0000", _TRUNCATE);
#else
  strncpy(cp->hex_string, "#FF0000", sizeof(cp->hex_string) - 1);
  cp->hex_string[sizeof(cp->hex_string) - 1] = '\0';
#endif

  rc = ui_color_picker_base_create(&cp->base, &cp->cva);
  if (rc != UI_ERROR_NONE) {
    md3_color_picker_destroy(cp);
    return rc;
  }

  cp->cva.component = cp;
  cp->cva.write_value = md3_cp_cva_write_value;
  cp->cva.set_disabled_state = md3_cp_cva_set_disabled_state;
  cp->cva.register_on_change = NULL;
  cp->cva.register_on_touched = NULL;

  if (out_cva) {
    *out_cva = &cp->cva;
  }

  *out_picker = cp;
  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_destroy function. */
ui_error_t md3_color_picker_destroy(struct md3_color_picker *picker) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (picker->base) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_color_picker_base_destroy(picker->base));
  }

  C_MULTIPLATFORM_FREE(picker);
  return rc;
}

/** @brief md3_color_picker_set_hsv function. */
ui_error_t md3_color_picker_set_hsv(struct md3_color_picker *picker, double h,
                                    double s, double v) {
  struct ui_color_hsv new_hsv;
  struct ui_color_rgb new_rgb;
  char new_hex[16];
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker || h < 0.0 || h >= 360.0 || s < 0.0 || s > 1.0 || v < 0.0 ||
      v > 1.0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  new_hsv.h = h;
  new_hsv.s = s;
  new_hsv.v = v;
  memset(&new_rgb, 0, sizeof(new_rgb));
  memset(new_hex, 0, sizeof(new_hex));

  rc = ui_color_picker_hsv_to_rgb(&new_hsv, &new_rgb);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc =
      ui_color_picker_rgb_to_hex(&new_rgb, new_hex, sizeof(picker->hex_string));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  picker->hsv = new_hsv;
  picker->rgb = new_rgb;
  memcpy(picker->hex_string, new_hex, sizeof(picker->hex_string));

  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_get_hsv function. */
ui_error_t md3_color_picker_get_hsv(const struct md3_color_picker *picker,
                                    double *out_h, double *out_s,
                                    double *out_v) {
  if (!picker || !out_h || !out_s || !out_v) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_h = picker->hsv.h;
  *out_s = picker->hsv.s;
  *out_v = picker->hsv.v;
  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_set_rgb function. */
ui_error_t md3_color_picker_set_rgb(struct md3_color_picker *picker,
                                    unsigned char r, unsigned char g,
                                    unsigned char b) {
  struct ui_color_rgb new_rgb;
  struct ui_color_hsv new_hsv;
  char new_hex[16];
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  new_rgb.r = r;
  new_rgb.g = g;
  new_rgb.b = b;
  memset(&new_hsv, 0, sizeof(new_hsv));
  memset(new_hex, 0, sizeof(new_hex));

  rc = ui_color_picker_rgb_to_hsv(&new_rgb, &new_hsv);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc =
      ui_color_picker_rgb_to_hex(&new_rgb, new_hex, sizeof(picker->hex_string));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  picker->rgb = new_rgb;
  picker->hsv = new_hsv;
  memcpy(picker->hex_string, new_hex, sizeof(picker->hex_string));

  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_get_rgb function. */
ui_error_t md3_color_picker_get_rgb(const struct md3_color_picker *picker,
                                    unsigned char *out_r, unsigned char *out_g,
                                    unsigned char *out_b) {
  if (!picker || !out_r || !out_g || !out_b) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_r = picker->rgb.r;
  *out_g = picker->rgb.g;
  *out_b = picker->rgb.b;
  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_set_hex function. */
ui_error_t md3_color_picker_set_hex(struct md3_color_picker *picker,
                                    const char *hex) {
  struct ui_color_rgb new_rgb;
  struct ui_color_hsv new_hsv;
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker || !hex) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(&new_rgb, 0, sizeof(new_rgb));
  memset(&new_hsv, 0, sizeof(new_hsv));

  rc = ui_color_picker_hex_to_rgb(hex, &new_rgb);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_color_picker_rgb_to_hsv(&new_rgb, &new_hsv);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  picker->rgb = new_rgb;
  picker->hsv = new_hsv;
#if defined(_MSC_VER)
  strncpy_s(picker->hex_string, sizeof(picker->hex_string), hex, _TRUNCATE);
#else
  strncpy(picker->hex_string, hex, sizeof(picker->hex_string) - 1);
  picker->hex_string[sizeof(picker->hex_string) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_color_picker_get_hex function. */
ui_error_t md3_color_picker_get_hex(const struct md3_color_picker *picker,
                                    char *out_hex, size_t hex_size) {
  if (!picker || !out_hex || hex_size < 8) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(out_hex, hex_size, picker->hex_string, _TRUNCATE);
#else
  strncpy(out_hex, picker->hex_string, hex_size - 1);
  out_hex[hex_size - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/* ========================================================================= */
