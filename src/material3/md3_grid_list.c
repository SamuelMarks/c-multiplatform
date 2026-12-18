/**
 * @file md3_grid_list.c
 * @brief Implementation of Material 3 Grid List and Grid Tile components
 * wrapping ui_grid_list_base.
 */

/* clang-format off */
#include "material3/md3_grid_list.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_grid_list_base_create. */
static ui_error_t mock_grid_list_base_create(struct ui_grid_list_base **out,
                                             int c) {
  if (g_md3_containment_mock_fail == 7)
    return UI_ERROR_UNKNOWN;
  return (ui_grid_list_base_create)(out, c);
}
/** @brief Mock wrapper for ui_grid_list_base_destroy. */
static ui_error_t mock_grid_list_base_destroy(struct ui_grid_list_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 8) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_grid_list_base_destroy)(b));
}
/** @brief Mock wrapper for ui_grid_list_base_add_item. */
static ui_error_t mock_grid_list_base_add_item(struct ui_grid_list_base *b,
                                               int r, int c) {
  if (g_md3_containment_mock_fail == 9)
    return UI_ERROR_UNKNOWN;
  return (ui_grid_list_base_add_item)(b, r, c);
}
/** @cond */
#undef ui_grid_list_base_create
#define ui_grid_list_base_create mock_grid_list_base_create
#undef ui_grid_list_base_destroy
#define ui_grid_list_base_destroy mock_grid_list_base_destroy
#undef ui_grid_list_base_add_item
#define ui_grid_list_base_add_item mock_grid_list_base_add_item
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_grid_list & md3_grid_tile                                             */
/* ========================================================================= */

/** @brief md3_grid_list_create function. */
ui_error_t md3_grid_list_create(struct ui_engine *engine, int columns,
                                struct md3_grid_list **out_grid_list) {
  struct md3_grid_list *gl;
  ui_error_t rc;

  if (!engine || !out_grid_list || columns <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  gl = (struct md3_grid_list *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_grid_list));
  if (!gl) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(gl, 0, sizeof(struct md3_grid_list));

  rc = ui_grid_list_base_create(&gl->base, columns);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(gl);
    return rc;
  }

  gl->columns = columns;
  gl->gutter = 8.0f;
  gl->tile_count = 0;

  *out_grid_list = gl;
  return UI_ERROR_NONE;
}

/** @brief md3_grid_list_destroy function. */
ui_error_t md3_grid_list_destroy(struct md3_grid_list *grid_list) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!grid_list) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc =
      ui_error_coalesce_destroy(rc, ui_grid_list_base_destroy(grid_list->base));
  C_MULTIPLATFORM_FREE(grid_list);
  return rc;
}

/** @brief md3_grid_list_add_tile function. */
ui_error_t md3_grid_list_add_tile(struct md3_grid_list *grid_list, int rowspan,
                                  int colspan, const char *title) {
  size_t idx = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!grid_list || rowspan <= 0 || colspan <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (grid_list->tile_count >=
      sizeof(grid_list->tiles) / sizeof(grid_list->tiles[0])) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = ui_grid_list_base_add_item(grid_list->base, rowspan, colspan);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  idx = grid_list->tile_count;
  grid_list->tiles[idx].rowspan = rowspan;
  grid_list->tiles[idx].colspan = colspan;
  if (title) {
#if defined(_MSC_VER)
    strncpy_s(grid_list->tiles[idx].title, sizeof(grid_list->tiles[idx].title),
              title, _TRUNCATE);
#else
    strncpy(grid_list->tiles[idx].title, title,
            sizeof(grid_list->tiles[idx].title) - 1);
    grid_list->tiles[idx].title[sizeof(grid_list->tiles[idx].title) - 1] = '\0';
#endif
  } else {
    grid_list->tiles[idx].title[0] = '\0';
  }
  grid_list->tile_count++;

  return UI_ERROR_NONE;
}
