/**
 * @file md3_icon.c
 * @brief Implementation of Material 3 Variable Material Symbols Icon component
 * wrapping ui_icon_base.
 */

/* clang-format off */
#include "material3/md3_icon.h"
#include "material3/md3_media_workspace_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global flag to simulate failures in mocked dependencies. */
int g_md3_media_workspace_mock_fail = 0;

/**
 * @brief Mock for ui_icon_base_create.
 * @param out Output icon pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_icon_base_create(struct ui_icon_base **out) {
  if (g_md3_media_workspace_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_icon_base_create(out);
}

/**
 * @brief Mock for ui_icon_base_destroy.
 * @param b Icon pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_icon_base_destroy(struct ui_icon_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_icon_base_destroy)(b));
}

/**
 * @brief Mock for ui_icon_base_set_font_glyph.
 * @param b Icon pointer.
 * @param f Font pointer.
 * @param g Glyph string.
 * @return ui_error_t result code.
 */
static ui_error_t mock_icon_base_set_font_glyph(struct ui_icon_base *b,
                                                struct ui_font *f,
                                                const char *g) {
  if (g_md3_media_workspace_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_icon_base_set_font_glyph(b, f, g);
}

/** @cond */
#undef ui_icon_base_create
#define ui_icon_base_create mock_icon_base_create
#undef ui_icon_base_destroy
#define ui_icon_base_destroy mock_icon_base_destroy
#undef ui_icon_base_set_font_glyph
#define ui_icon_base_set_font_glyph mock_icon_base_set_font_glyph
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_icon                                                                  */
/* ========================================================================= */

/** @brief md3_icon_create function. */
ui_error_t md3_icon_create(struct ui_engine *engine,
                           struct md3_icon **out_icon) {
  struct md3_icon *icon;
  ui_error_t rc;

  if (engine == NULL || out_icon == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  icon = (struct md3_icon *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_icon));
  if (icon == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(icon, 0, sizeof(struct md3_icon));

  rc = ui_icon_base_create(&icon->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(icon);
    return rc;
  }

  icon->style = MD3_ICON_OUTLINED;
  icon->size_dp = 24.0f;
  icon->font_weight = 400;
  icon->font_fill = 0;
  icon->font_grade = 0;
  icon->optical_size = 24.0f;
  icon->rtl_mirroring = 0;
  icon->is_semantic = 0;
  icon->aria_label[0] = '\0';
  icon->current_glyph[0] = '\0';
  icon->morph_target[0] = '\0';
  icon->morph_progress = 0.0f;
  icon->is_morphing = 0;

  *out_icon = icon;
  return UI_ERROR_NONE;
}

/** @brief md3_icon_destroy function. */
ui_error_t md3_icon_destroy(struct md3_icon *icon) {
  ui_error_t rc = UI_ERROR_NONE;

  if (icon == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (icon->base != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_icon_base_destroy(icon->base));
    icon->base = NULL;
  }

  C_MULTIPLATFORM_FREE(icon);
  return rc;
}

/** @brief md3_icon_set_style function. */
ui_error_t md3_icon_set_style(struct md3_icon *icon,
                              enum md3_icon_style style) {
  if (icon == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  icon->style = style;
  return UI_ERROR_NONE;
}

/** @brief md3_icon_set_glyph function. */
ui_error_t md3_icon_set_glyph(struct md3_icon *icon, const char *glyph_name) {
  ui_error_t rc;

  if (icon == NULL || glyph_name == NULL || icon->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_icon_base_set_font_glyph(icon->base, (struct ui_font *)0x1,
                                   glyph_name);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(icon->current_glyph, sizeof(icon->current_glyph), glyph_name,
            sizeof(icon->current_glyph) - 1);
#else
  strncpy(icon->current_glyph, glyph_name, sizeof(icon->current_glyph) - 1);
  icon->current_glyph[sizeof(icon->current_glyph) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_icon_set_svg_path function. */
ui_error_t md3_icon_set_svg_path(struct md3_icon *icon, const char *svg_path) {
  if (icon == NULL || svg_path == NULL || icon->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_icon_base_set_svg_path(icon->base, svg_path);
}

/** @brief md3_icon_set_font_axes function. */
ui_error_t md3_icon_set_font_axes(struct md3_icon *icon, int weight, int fill,
                                  int grade, float optical_size) {
  if (icon == NULL || weight < 100 || weight > 900 || fill < 0 || fill > 1 ||
      grade < -50 || grade > 200 || optical_size <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  icon->font_weight = weight;
  icon->font_fill = fill;
  icon->font_grade = grade;
  icon->optical_size = optical_size;
  return UI_ERROR_NONE;
}

/** @brief md3_icon_set_size function. */
ui_error_t md3_icon_set_size(struct md3_icon *icon, float size_dp) {
  if (icon == NULL || size_dp <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  icon->size_dp = size_dp;
  return UI_ERROR_NONE;
}

/** @brief md3_icon_set_rtl_mirroring function. */
ui_error_t md3_icon_set_rtl_mirroring(struct md3_icon *icon, int auto_mirror) {
  if (icon == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  icon->rtl_mirroring = auto_mirror ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief md3_icon_set_semantic function. */
ui_error_t md3_icon_set_semantic(struct md3_icon *icon, int is_semantic,
                                 const char *aria_label) {
  if (icon == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (is_semantic && aria_label == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  icon->is_semantic = is_semantic ? 1 : 0;
  if (is_semantic) {
#if defined(_MSC_VER)
    strncpy_s(icon->aria_label, sizeof(icon->aria_label), aria_label,
              sizeof(icon->aria_label) - 1);
#else
    strncpy(icon->aria_label, aria_label, sizeof(icon->aria_label) - 1);
    icon->aria_label[sizeof(icon->aria_label) - 1] = '\0';
#endif
  } else {
    icon->aria_label[0] = '\0';
  }
  return UI_ERROR_NONE;
}

/** @brief md3_icon_morph_to function. */
ui_error_t md3_icon_morph_to(struct md3_icon *icon, const char *target_svg_path,
                             float progress) {
  if (icon == NULL || target_svg_path == NULL || progress < 0.0f ||
      progress > 1.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(icon->morph_target, sizeof(icon->morph_target), target_svg_path,
            sizeof(icon->morph_target) - 1);
#else
  strncpy(icon->morph_target, target_svg_path, sizeof(icon->morph_target) - 1);
  icon->morph_target[sizeof(icon->morph_target) - 1] = '\0';
#endif

  icon->morph_progress = progress;
  if (progress > 0.0f && progress < 1.0f) {
    icon->is_morphing = 1;
  } else {
    icon->is_morphing = 0;
  }
  return UI_ERROR_NONE;
}
