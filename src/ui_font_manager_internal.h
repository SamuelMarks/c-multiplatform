/**
 * @file ui_font_manager_internal.h
 * @brief Internal shared structures and helpers for the font manager subsystem.
 */

#ifndef UI_FONT_MANAGER_INTERNAL_H
#define UI_FONT_MANAGER_INTERNAL_H

/* clang-format off */
#include "../include/ui_font_manager.h"
#include "ui_internal_mem.h"

/** @brief STB TrueType memory allocation */
#define STBTT_malloc(x, u) ((u) ? C_MULTIPLATFORM_MALLOC(x) : C_MULTIPLATFORM_MALLOC(x))
/** @brief STB TrueType memory deallocation */
#define STBTT_free(x, u) do { if (u) {} C_MULTIPLATFORM_FREE(x); } while (0)
#include "stb_truetype.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @struct ui_font
 * @brief Represents a loaded font instance.
 */
struct ui_font {
  stbtt_fontinfo info;        /**< Parsed stb_truetype font descriptor. */
  unsigned char *data;        /**< Owned raw TTF/OTF font buffer. */
  size_t size;                /**< Size of raw font buffer in bytes. */
  char family[128];           /**< CSS font-family name. */
  int weight;                 /**< CSS numeric font weight. */
  int is_italic;              /**< Non-zero if italic or oblique. */
  enum ui_font_status status; /**< Current font loading status. */
  struct ui_font_axis *axes;  /**< Optional variable font axis overrides. */
  int axis_count;             /**< Number of variable font axis overrides. */
  struct ui_font *next;       /**< Next font in manager linked list. */
};

/**
 * @struct ui_font_manager
 * @brief Manages a collection of loaded fonts.
 */
struct ui_font_manager {
  struct ui_font *head; /**< Head of the loaded font linked list. */
};

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for fseek failures in unit tests. */
extern int g_mock_font_fseek_fail;
/** @brief Fault-injection flag for fread failures in unit tests. */
extern int g_mock_font_fread_fail;

/**
 * @brief Exercises internal GPOS and kerning coverage paths in unit tests.
 * @param[in,out] font Loaded dummy font instance.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t test_ui_font_metrics_coverage_in_src(struct ui_font *font);

/**
 * @brief Exercises internal font manager coverage paths in unit tests.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t test_ui_font_manager_coverage_in_src(void);
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_FONT_MANAGER_INTERNAL_H */
