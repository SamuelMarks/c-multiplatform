/**
 * @file ui_font_provider_macos.c
 * @brief Native system font discovery for macOS using CoreText.
 */

/* clang-format off */
#include "../include/ui_font_provider.h"
#include "ui_internal_mem.h"

#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#endif
#include <string.h>
/* clang-format on */

#if defined(__APPLE__)

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_macos_font_cfname_fail = 0;
int g_mock_macos_font_desc_fail = 0;
int g_mock_macos_font_font_fail = 0;
int g_mock_macos_font_url_fail = 0;
int g_mock_macos_font_url_not_ok = 0;
int g_mock_macos_font_load_fail = 0;
int g_mock_macos_font_set_metadata_fail = 0;

/**
 * @brief Mock wrapper for ui_font_set_metadata.
 * @param font Font handle.
 * @param family_name Font family name.
 * @param weight Font weight.
 * @param is_italic Italic flag.
 * @return UI_ERROR_NONE on success, or injected error.
 */
static ui_error_t mock_font_set_metadata(struct ui_font *font,
                                         const char *family_name, int weight,
                                         int is_italic) {
  if (g_mock_macos_font_set_metadata_fail) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_font_set_metadata)(font, family_name, weight, is_italic);
}
#undef ui_font_set_metadata
/** @cond */
#define ui_font_set_metadata mock_font_set_metadata
/** @endcond */
#endif

/**
 * @brief Loads a native macOS system font matching family, weight, and style.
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
  CFStringRef cfName = NULL;
  CTFontDescriptorRef desc = NULL;
  CTFontRef ct_font = NULL;
  CFURLRef url = NULL;
  struct ui_font *font = NULL;
  char path[1024];
  Boolean ok;
  ui_error_t rc = UI_ERROR_NONE;
  const char *actual_family;

  if (!manager || !family_name || !out_font) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_font = NULL;

  /* Resolve CSS generic names to macOS system fonts */
  if (strcmp(family_name, "sans-serif") == 0 ||
      strcmp(family_name, "system-ui") == 0 ||
      strcmp(family_name, "-apple-system") == 0) {
    actual_family = "Helvetica";
  } else if (strcmp(family_name, "serif") == 0) {
    actual_family = "Times";
  } else if (strcmp(family_name, "monospace") == 0) {
    actual_family = "Courier";
  } else {
    actual_family = family_name;
  }

  cfName = CFStringCreateWithCString(kCFAllocatorDefault, actual_family,
                                     kCFStringEncodingUTF8);
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_font_cfname_fail) {
    if (cfName) {
      CFRelease(cfName);
    }
    cfName = NULL;
  }
#endif
  if (!cfName) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  desc = CTFontDescriptorCreateWithNameAndSize(cfName, 0.0);
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_font_desc_fail) {
    if (desc) {
      CFRelease(desc);
    }
    desc = NULL;
  }
#endif
  if (!desc) {
    rc = UI_ERROR_NOT_FOUND;
    goto cleanup;
  }

  ct_font = CTFontCreateWithFontDescriptor(desc, 16.0, NULL);
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_font_font_fail) {
    if (ct_font) {
      CFRelease(ct_font);
    }
    ct_font = NULL;
  }
#endif
  if (!ct_font) {
    rc = UI_ERROR_NOT_FOUND;
    goto cleanup;
  }

  url = (CFURLRef)CTFontCopyAttribute(ct_font, kCTFontURLAttribute);
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_font_url_fail) {
    if (url) {
      CFRelease(url);
    }
    url = NULL;
  }
#endif
  if (!url) {
    rc = UI_ERROR_NOT_FOUND;
    goto cleanup;
  }

  ok = CFURLGetFileSystemRepresentation(url, true, (UInt8 *)path, sizeof(path));
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_font_url_not_ok) {
    ok = false;
  }
#endif
  if (!ok) {
    rc = UI_ERROR_NOT_FOUND;
    goto cleanup;
  }

#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_font_load_fail) {
    rc = UI_ERROR_NOT_FOUND;
    goto cleanup;
  }
#endif
  rc = ui_font_manager_load_font_file(manager, path, &font);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_font_set_metadata(font, actual_family, weight, is_italic);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_font = font;

cleanup:
  if (url) {
    CFRelease(url);
  }
  if (ct_font) {
    CFRelease(ct_font);
  }
  if (desc) {
    CFRelease(desc);
  }
  if (cfName) {
    CFRelease(cfName);
  }
  return rc;
}

#else

/* Non-Apple dummy */
/** @brief ui_font_provider_macos_dummy function. */
ui_error_t ui_font_provider_macos_dummy(void) { return UI_ERROR_NONE; }

#endif
