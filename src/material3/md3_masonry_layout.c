/**
 * @file md3_masonry_layout.c
 * @brief Implementation of Material 3 Waterfall Masonry Layout component
 * wrapping ui_masonry_layout_base.
 */

/* clang-format off */
#include "material3/md3_masonry_layout.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_masonry_layout_base_create. */
static ui_error_t
mock_masonry_layout_base_create(struct ui_masonry_layout_base **out) {
  if (g_md3_containment_mock_fail == 26)
    return UI_ERROR_UNKNOWN;
  return (ui_masonry_layout_base_create)(out);
}
/** @brief Mock wrapper for ui_masonry_layout_base_destroy. */
static ui_error_t
mock_masonry_layout_base_destroy(struct ui_masonry_layout_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 27) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc,
                                   (ui_masonry_layout_base_destroy)(b));
}
/** @brief Mock wrapper for ui_masonry_layout_base_reflow. */
static ui_error_t
mock_masonry_layout_base_reflow(struct ui_masonry_layout_base *b) {
  if (g_md3_containment_mock_fail == 28)
    return UI_ERROR_UNKNOWN;
  return (ui_masonry_layout_base_reflow)(b);
}
/** @cond */
#undef ui_masonry_layout_base_create
#define ui_masonry_layout_base_create mock_masonry_layout_base_create
#undef ui_masonry_layout_base_destroy
#define ui_masonry_layout_base_destroy mock_masonry_layout_base_destroy
#undef ui_masonry_layout_base_reflow
#define ui_masonry_layout_base_reflow mock_masonry_layout_base_reflow
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_masonry_layout                                                        */
/* ========================================================================= */

/** @brief md3_masonry_layout_create function. */
ui_error_t md3_masonry_layout_create(struct ui_engine *engine, int columns,
                                     struct md3_masonry_layout **out_masonry) {
  struct md3_masonry_layout *ml;
  ui_error_t rc;

  if (!engine || !out_masonry || columns <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ml = (struct md3_masonry_layout *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_masonry_layout));
  if (!ml) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ml, 0, sizeof(struct md3_masonry_layout));

  rc = ui_masonry_layout_base_create(&ml->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(ml);
    return rc;
  }

  ml->columns = columns;
  ml->gutter_dp = 12.0f;

  *out_masonry = ml;
  return UI_ERROR_NONE;
}

/** @brief md3_masonry_layout_destroy function. */
ui_error_t md3_masonry_layout_destroy(struct md3_masonry_layout *masonry) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!masonry) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(rc,
                                 ui_masonry_layout_base_destroy(masonry->base));
  C_MULTIPLATFORM_FREE(masonry);
  return rc;
}

/** @brief md3_masonry_layout_reflow function. */
ui_error_t md3_masonry_layout_reflow(struct md3_masonry_layout *masonry) {
  ui_error_t rc;

  if (!masonry || !masonry->base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_masonry_layout_base_reflow(masonry->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}
