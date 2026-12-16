/**
 * @file ui_font_provider_linux.c
 * @brief System font discovery for Linux using standard system font
 * directories.
 */

/* clang-format off */
#include "../include/ui_font_provider.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#if (!defined(__APPLE__) || (!defined(__clang__) && !defined(__BLOCKS__))) &&  \
    !defined(_WIN32) && !defined(_WIN64)

/*
 * @brief Loads a system font on Linux by probing standard font directories.
 * @param[in,out] manager Font manager receiving the loaded font.
 * @param[in] family_name Requested font family or CSS generic name.
 * @param[in] weight Requested font weight.
 * @param[in] is_italic Non-zero for italic style.
 * @param[out] out_font Output receiving the loaded font handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_font_provider_load_system_font(struct ui_font_manager *manager,
                                             const char *family_name,
                                             int weight, int is_italic,
                                             struct ui_font **out_font) {
  static const char *const search_paths[] = {
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
      "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/dejavu/DejaVuSans.ttf",
      NULL};
  int i;
  struct ui_font *font = NULL;
  ui_error_t rc = UI_ERROR_NOT_FOUND;

  if (!manager || !family_name || !out_font) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_font = NULL;

  for (i = 0; search_paths[i]; ++i) {
    font = NULL;
    rc = ui_font_manager_load_font_file(manager, search_paths[i], &font);
    if (rc == UI_ERROR_OUT_OF_MEMORY) {
      return rc;
    }
    if (rc == UI_ERROR_NONE && font) {
      rc = ui_font_set_metadata(font, family_name, weight, is_italic);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      *out_font = font;
      return UI_ERROR_NONE;
    }
  }

  return UI_ERROR_NOT_FOUND;
}

#else

/* Dummy for Apple and Windows */
/**
 * @brief No-op symbol preventing empty translation unit warnings.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_font_provider_linux_dummy(void) { return UI_ERROR_NONE; }

#endif
