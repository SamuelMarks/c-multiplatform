/**
 * @file test_ui_font_loading.c
 * @brief Unit tests for filesystem font loading and fallback chains.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/ui_font_manager.h"
#include "../include/ui_font_provider.h"
#include "../include/ui_error.h"
/* clang-format on */

extern int g_mock_macos_font_cfname_fail;
extern int g_mock_macos_font_desc_fail;
extern int g_mock_macos_font_font_fail;
extern int g_mock_macos_font_url_fail;
extern int g_mock_macos_font_url_not_ok;
extern int g_mock_macos_font_load_fail;
extern int g_mock_macos_font_set_metadata_fail;

static const unsigned char test_ttf_bytes[] = {
    0x00, 0x01, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x63, 0x6d, 0x61, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7c,
    0x00, 0x00, 0x00, 0x14, 0x68, 0x65, 0x61, 0x64, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x90, 0x00, 0x00, 0x00, 0x36, 0x68, 0x68, 0x65, 0x61,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc6, 0x00, 0x00, 0x00, 0x24,
    0x68, 0x6d, 0x74, 0x78, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xea,
    0x00, 0x00, 0x00, 0x08, 0x67, 0x6c, 0x79, 0x66, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xf2, 0x00, 0x00, 0x00, 0x01, 0x6c, 0x6f, 0x63, 0x61,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf3, 0x00, 0x00, 0x00, 0x04,
    0x6d, 0x61, 0x78, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf7,
    0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x01, 0x00, 0x03, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/**
 * @brief Tests basic font loading error paths and valid loading from file.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t test_font_file_loading_paths(void) {
  FILE *f;
  const char *temp_file = "test_font_temp.ttf";
  struct ui_font_manager *manager = NULL;
  struct ui_font *font = NULL;
  struct ui_font *found_font = NULL;
  struct ui_glyph_metrics metrics;
  float ascent = 0.0f;
  float descent = 0.0f;
  float line_gap = 0.0f;
  ui_error_t rc;

  /* Write temp font file */
#if defined(_MSC_VER)
  {
    errno_t err = fopen_s(&f, temp_file, "wb");
    if (err != 0 || !f) {
      return UI_ERROR_IO_FAILED;
    }
  }
#else
  f = fopen(temp_file, "wb");
  if (!f) {
    return UI_ERROR_IO_FAILED;
  }
#endif
  fwrite(test_ttf_bytes, 1, sizeof(test_ttf_bytes), f);
  fclose(f);

  rc = ui_font_manager_create(&manager);
  if (rc != UI_ERROR_NONE) {
    remove(temp_file);
    return rc;
  }

  /* 1. Argument validation */
  rc = ui_font_manager_load_font_file(NULL, temp_file, &font);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 1;
  }
  rc = ui_font_manager_load_font_file(manager, NULL, &font);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 2;
  }
  rc = ui_font_manager_load_font_file(manager, temp_file, NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 3;
  }

  /* 2. Non-existent file */
  rc = ui_font_manager_load_font_file(manager, "nonexistent_file_xyz.ttf",
                                      &font);
  if (rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 4;
  }

  /* 3. Valid font file loading */
  rc = ui_font_manager_load_font_file(manager, temp_file, &font);
  if (rc != UI_ERROR_NONE || !font) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 5;
  }

  /* 4. Query glyph metrics and vertical metrics */
  rc = ui_font_get_glyph_metrics(font, 'A', 16.0f, &metrics);
  if (rc != UI_ERROR_NONE) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 6;
  }

  rc = ui_font_get_vmetrics(font, 16.0f, &ascent, &descent, &line_gap);
  if (rc != UI_ERROR_NONE) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 7;
  }

  /* 5. Set metadata and find via fallback chain */
  rc = ui_font_set_metadata(font, "TinyFont", 400, 0);
  if (rc != UI_ERROR_NONE) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 8;
  }

  rc = ui_font_manager_find_font(
      manager, "Nonexistent, 'AnotherNonexistent', TinyFont, sans-serif", 400,
      0, &found_font);
  if (rc != UI_ERROR_NONE || found_font != font) {
    ui_font_manager_destroy(manager);
    remove(temp_file);
    return 9;
  }

  rc = ui_font_manager_destroy(manager);
  remove(temp_file);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

static ui_error_t test_system_font_discovery(void) {
  struct ui_font_manager *manager = NULL;
  struct ui_font *font = NULL;
  ui_error_t rc;

  /* Invalid arguments */
  rc = ui_font_provider_load_system_font(NULL, "sans-serif", 400, 0, &font);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    return 20;
  }
  rc = ui_font_manager_create(&manager);
  if (rc != UI_ERROR_NONE || !manager) {
    return 21;
  }

  rc = ui_font_provider_load_system_font(manager, NULL, 400, 0, &font);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    ui_font_manager_destroy(manager);
    return 22;
  }

  rc = ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    ui_font_manager_destroy(manager);
    return 23;
  }

  /* Query known fonts (either succeeds with font or returns NOT_FOUND on
   * headless CI) */
  rc = ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    return 24;
  }

  rc = ui_font_provider_load_system_font(manager, "system-ui", 400, 0, &font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    return 25;
  }

  rc = ui_font_provider_load_system_font(manager, "-apple-system", 400, 0,
                                         &font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    return 26;
  }

  rc = ui_font_provider_load_system_font(manager, "serif", 400, 0, &font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    return 27;
  }

  rc = ui_font_provider_load_system_font(manager, "monospace", 400, 0, &font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    return 28;
  }

  rc = ui_font_provider_load_system_font(manager, "CustomNonGeneric", 400, 0,
                                         &font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    ui_font_manager_destroy(manager);
    return 29;
  }

#if defined(__APPLE__) && (defined(__clang__) || defined(__BLOCKS__)) &&       \
    defined(UI_TEST_MOCK_ALLOC)
  {

    g_mock_macos_font_cfname_fail = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_cfname_fail = 0;
    if (rc != UI_ERROR_OUT_OF_MEMORY) {
      ui_font_manager_destroy(manager);
      return 30;
    }

    g_mock_macos_font_desc_fail = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_desc_fail = 0;
    if (rc != UI_ERROR_NOT_FOUND) {
      ui_font_manager_destroy(manager);
      return 31;
    }

    g_mock_macos_font_font_fail = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_font_fail = 0;
    if (rc != UI_ERROR_NOT_FOUND) {
      ui_font_manager_destroy(manager);
      return 32;
    }

    g_mock_macos_font_url_fail = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_url_fail = 0;
    if (rc != UI_ERROR_NOT_FOUND) {
      ui_font_manager_destroy(manager);
      return 33;
    }

    g_mock_macos_font_url_not_ok = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_url_not_ok = 0;
    if (rc != UI_ERROR_NOT_FOUND) {
      ui_font_manager_destroy(manager);
      return 34;
    }

    g_mock_macos_font_load_fail = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_load_fail = 0;
    if (rc != UI_ERROR_NOT_FOUND) {
      ui_font_manager_destroy(manager);
      return 35;
    }

    g_mock_macos_font_set_metadata_fail = 1;
    rc =
        ui_font_provider_load_system_font(manager, "sans-serif", 400, 0, &font);
    g_mock_macos_font_set_metadata_fail = 0;
    if (rc != UI_ERROR_UNKNOWN) {
      ui_font_manager_destroy(manager);
      return 36;
    }
  }
#endif

#if (defined(__APPLE__) && (defined(__clang__) || defined(__BLOCKS__))) ||     \
    defined(_WIN32) || defined(_WIN64)
  rc = ui_font_provider_linux_dummy();
  if (rc != UI_ERROR_NONE) {
    ui_font_manager_destroy(manager);
    return 37;
  }
#endif

#if !defined(_WIN32) && !defined(_WIN64)
  rc = ui_font_provider_win32_dummy();
  if (rc != UI_ERROR_NONE) {
    ui_font_manager_destroy(manager);
    return 38;
  }
#endif

  rc = ui_font_manager_destroy(manager);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return UI_ERROR_NONE;
}

int main(void) {
  ui_error_t rc;

  rc = test_font_file_loading_paths();
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }

  rc = test_system_font_discovery();
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }

  puts("test_ui_font_loading passed.");
  return 0;
}
