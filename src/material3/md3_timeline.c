/**
 * @file md3_timeline.c
 * @brief Implementation of Material 3 Activity Timeline component wrapping
 * ui_timeline_base.
 */

/* clang-format off */
#include "material3/md3_timeline.h"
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
 * @brief Mock for ui_timeline_base_create.
 * @param out Output timeline pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_timeline_base_create(struct ui_timeline_base **out) {
  if (g_md3_media_workspace_mock_fail == 8) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_timeline_base_create(out);
}

/**
 * @brief Mock for ui_timeline_base_destroy.
 * @param b Timeline pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_timeline_base_destroy(struct ui_timeline_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 9) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_timeline_base_destroy)(b));
}

/**
 * @brief Mock for ui_timeline_base_add_node.
 * @param b Timeline pointer.
 * @param t Title string.
 * @param d Description string.
 * @return ui_error_t result code.
 */
static ui_error_t mock_timeline_base_add_node(struct ui_timeline_base *b,
                                              const char *t, const char *d) {
  if (g_md3_media_workspace_mock_fail == 10) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_timeline_base_add_node(b, t, d);
}

/** @cond */
#undef ui_timeline_base_create
#define ui_timeline_base_create mock_timeline_base_create
#undef ui_timeline_base_destroy
#define ui_timeline_base_destroy mock_timeline_base_destroy
#undef ui_timeline_base_add_node
#define ui_timeline_base_add_node mock_timeline_base_add_node
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_timeline                                                              */
/* ========================================================================= */

/** @brief md3_timeline_create function. */
ui_error_t md3_timeline_create(struct ui_engine *engine,
                               enum md3_timeline_orientation orientation,
                               struct md3_timeline **out_timeline) {
  struct md3_timeline *tl;
  ui_error_t rc;

  if (engine == NULL || out_timeline == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tl = (struct md3_timeline *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_timeline));
  if (tl == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(tl, 0, sizeof(struct md3_timeline));

  rc = ui_timeline_base_create(&tl->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(tl);
    return rc;
  }

  tl->orientation = orientation;
  tl->is_opposing = 0;
  tl->is_expressive = 0;
  tl->item_count = 0;

  *out_timeline = tl;
  return UI_ERROR_NONE;
}

/** @brief md3_timeline_destroy function. */
ui_error_t md3_timeline_destroy(struct md3_timeline *timeline) {
  ui_error_t rc = UI_ERROR_NONE;

  if (timeline == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (timeline->base != NULL) {
    rc =
        ui_error_coalesce_destroy(rc, ui_timeline_base_destroy(timeline->base));
    timeline->base = NULL;
  }

  C_MULTIPLATFORM_FREE(timeline);
  return rc;
}

/** @brief md3_timeline_add_node function. */
ui_error_t md3_timeline_add_node(struct md3_timeline *timeline,
                                 const char *title, const char *description,
                                 enum md3_timeline_marker marker,
                                 enum md3_timeline_line_style line_style) {
  ui_error_t rc;

  if (timeline == NULL || title == NULL || description == NULL ||
      timeline->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_timeline_base_add_node(timeline->base, title, description);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (timeline->item_count < 32) {
#if defined(_MSC_VER)
    strncpy_s(timeline->items[timeline->item_count].title,
              sizeof(timeline->items[0].title), title,
              sizeof(timeline->items[0].title) - 1);
    strncpy_s(timeline->items[timeline->item_count].description,
              sizeof(timeline->items[0].description), description,
              sizeof(timeline->items[0].description) - 1);
#else
    strncpy(timeline->items[timeline->item_count].title, title,
            sizeof(timeline->items[0].title) - 1);
    timeline->items[timeline->item_count]
        .title[sizeof(timeline->items[0].title) - 1] = '\0';
    strncpy(timeline->items[timeline->item_count].description, description,
            sizeof(timeline->items[0].description) - 1);
    timeline->items[timeline->item_count]
        .description[sizeof(timeline->items[0].description) - 1] = '\0';
#endif
    timeline->items[timeline->item_count].marker = marker;
    timeline->items[timeline->item_count].line_style = line_style;
    timeline->items[timeline->item_count].is_expanded = 0;
    timeline->item_count++;
  }

  return UI_ERROR_NONE;
}

/** @brief md3_timeline_set_opposing function. */
ui_error_t md3_timeline_set_opposing(struct md3_timeline *timeline,
                                     int opposing) {
  if (timeline == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  timeline->is_opposing = opposing ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief md3_timeline_set_expressive function. */
ui_error_t md3_timeline_set_expressive(struct md3_timeline *timeline,
                                       int enabled) {
  if (timeline == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  timeline->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
