/**
 * @file md3_command_palette.c
 * @brief Implementation of Material 3 Command Palette component wrapping
 * ui_command_palette_base.
 */

/* clang-format off */
#include "material3/md3_command_palette.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

/* Command Palette Implementation                                            */
/* ========================================================================= */

/** @brief md3_command_palette_create function. */
ui_error_t
md3_command_palette_create(struct ui_engine *engine,
                           struct md3_command_palette **out_palette) {
  struct md3_command_palette *cp;

  if (!engine || !out_palette) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cp = (struct md3_command_palette *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_command_palette));
  if (!cp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(cp, 0, sizeof(struct md3_command_palette));
  cp->command_count = 0;
  cp->is_open = 0;

  *out_palette = cp;
  return UI_ERROR_NONE;
}

/** @brief md3_command_palette_destroy function. */
ui_error_t md3_command_palette_destroy(struct md3_command_palette *palette) {
  if (!palette) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  C_MULTIPLATFORM_FREE(palette);
  return UI_ERROR_NONE;
}

/** @brief md3_command_palette_add_action function. */
ui_error_t md3_command_palette_add_action(struct md3_command_palette *palette,
                                          const char *category,
                                          const char *title,
                                          const char *shortcut) {
  struct md3_command_item *item;

  if (!palette || !title || palette->command_count >= 64) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  item = &palette->commands[palette->command_count];
  memset(item, 0, sizeof(struct md3_command_item));

  if (category) {
#if defined(_MSC_VER)
    strncpy_s(item->category, sizeof(item->category), category, _TRUNCATE);
#else
    strncpy(item->category, category, sizeof(item->category) - 1);
    item->category[sizeof(item->category) - 1] = '\0';
#endif
  }

#if defined(_MSC_VER)
  strncpy_s(item->title, sizeof(item->title), title, _TRUNCATE);
  if (shortcut) {
    strncpy_s(item->shortcut, sizeof(item->shortcut), shortcut, _TRUNCATE);
  }
#else
  strncpy(item->title, title, sizeof(item->title) - 1);
  item->title[sizeof(item->title) - 1] = '\0';
  if (shortcut) {
    strncpy(item->shortcut, shortcut, sizeof(item->shortcut) - 1);
    item->shortcut[sizeof(item->shortcut) - 1] = '\0';
  }
#endif

  palette->command_count++;
  return UI_ERROR_NONE;
}

/** @brief md3_command_palette_open function. */
ui_error_t md3_command_palette_open(struct md3_command_palette *palette) {
  if (!palette) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  palette->is_open = 1;
  return UI_ERROR_NONE;
}

/** @brief md3_command_palette_close function. */
ui_error_t md3_command_palette_close(struct md3_command_palette *palette) {
  if (!palette) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  palette->is_open = 0;
  return UI_ERROR_NONE;
}

/** @brief md3_command_palette_is_open function. */
ui_error_t
md3_command_palette_is_open(const struct md3_command_palette *palette,
                            int *out_is_open) {
  if (!palette || !out_is_open) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_is_open = palette->is_open;
  return UI_ERROR_NONE;
}
