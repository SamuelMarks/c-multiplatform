/**
 * @file md3_section_index.c
 * @brief Implementation of Material 3 Alphabetical Section Index scrubber
 * wrapping ui_section_index_base.
 */

/* clang-format off */
#include "material3/md3_section_index.h"
#include "material3/md3_media_workspace_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_section_index_base_create.
 * @param out Output index pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_section_index_base_create(struct ui_section_index_base **out) {
  if (g_md3_media_workspace_mock_fail == 16) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_section_index_base_create(out);
}

/**
 * @brief Mock for ui_section_index_base_destroy.
 * @param b Index pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_section_index_base_destroy(struct ui_section_index_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 17) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_section_index_base_destroy)(b));
}

/**
 * @brief Mock for ui_section_index_base_set_sections.
 * @param b Index pointer.
 * @param s Sections array.
 * @param c Count.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_section_index_base_set_sections(struct ui_section_index_base *b,
                                     const char **s, size_t c) {
  if (g_md3_media_workspace_mock_fail == 18) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_section_index_base_set_sections(b, s, c);
}

/**
 * @brief Mock for ui_section_index_base_set_active_section.
 * @param b Index pointer.
 * @param a Active section index.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_section_index_base_set_active_section(struct ui_section_index_base *b,
                                           int a) {
  if (g_md3_media_workspace_mock_fail == 19) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_section_index_base_set_active_section(b, a);
}
/** @cond */
#undef ui_section_index_base_create
#define ui_section_index_base_create mock_section_index_base_create
#undef ui_section_index_base_destroy
#define ui_section_index_base_destroy mock_section_index_base_destroy
#undef ui_section_index_base_set_sections
#define ui_section_index_base_set_sections mock_section_index_base_set_sections
#undef ui_section_index_base_set_active_section
#define ui_section_index_base_set_active_section                               \
  mock_section_index_base_set_active_section
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_section_index                                                         */
/* ========================================================================= */

/** @brief md3_section_index_create function. */
ui_error_t md3_section_index_create(struct ui_engine *engine,
                                    struct md3_section_index **out_index) {
  struct md3_section_index *si;
  ui_error_t rc;

  if (engine == NULL || out_index == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  si = (struct md3_section_index *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_section_index));
  if (si == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(si, 0, sizeof(struct md3_section_index));

  rc = ui_section_index_base_create(&si->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(si);
    return rc;
  }

  si->active_section = -1;
  si->show_magnifier = 0;
  si->is_rtl = 0;
  si->is_expressive = 0;
  si->section_count = 0;

  *out_index = si;
  return UI_ERROR_NONE;
}

/** @brief md3_section_index_destroy function. */
ui_error_t md3_section_index_destroy(struct md3_section_index *index) {
  ui_error_t rc = UI_ERROR_NONE;

  if (index == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (index->base != NULL) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_section_index_base_destroy(index->base));
    index->base = NULL;
  }

  C_MULTIPLATFORM_FREE(index);
  return rc;
}

/** @brief md3_section_index_set_sections function. */
ui_error_t md3_section_index_set_sections(struct md3_section_index *index,
                                          const char **sections, size_t count) {
  ui_error_t rc;

  if (index == NULL || sections == NULL || index->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_section_index_base_set_sections(index->base, sections, count);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  index->section_count = count;
  return UI_ERROR_NONE;
}

/** @brief md3_section_index_set_active_section function. */
ui_error_t md3_section_index_set_active_section(struct md3_section_index *index,
                                                int active_idx) {
  ui_error_t rc;

  if (index == NULL || index->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_section_index_base_set_active_section(index->base, active_idx);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  index->active_section = active_idx;
  return UI_ERROR_NONE;
}

/** @brief md3_section_index_get_active_section function. */
ui_error_t
md3_section_index_get_active_section(const struct md3_section_index *index,
                                     int *out_active_idx) {
  if (index == NULL || out_active_idx == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_active_idx = index->active_section;
  return UI_ERROR_NONE;
}

/** @brief md3_section_index_set_magnifier function. */
ui_error_t md3_section_index_set_magnifier(struct md3_section_index *index,
                                           int show_magnifier) {
  if (index == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  index->show_magnifier = show_magnifier ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief md3_section_index_set_rtl function. */
ui_error_t md3_section_index_set_rtl(struct md3_section_index *index,
                                     int is_rtl) {
  if (index == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  index->is_rtl = is_rtl ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief md3_section_index_set_expressive function. */
ui_error_t md3_section_index_set_expressive(struct md3_section_index *index,
                                            int enabled) {
  if (index == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  index->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
