/**
 * @file md3_popover.c
 * @brief Implementation of Material 3 Popover component wrapping
 * ui_popover_base.
 */

/* clang-format off */
#include "material3/md3_popover.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_popover_base_create.
 * @param out Output popover pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_popover_base_create(struct ui_popover_base **out) {
  if (g_md3_overlay_menus_mock_fail == 11) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_popover_base_create(out);
}

/**
 * @brief Mock for ui_popover_base_destroy.
 * @param b Popover pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_popover_base_destroy(struct ui_popover_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 12) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_popover_base_destroy)(b));
}

/**
 * @brief Mock for ui_popover_base_close.
 * @param b Popover pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_popover_base_close(struct ui_popover_base *b) {
  if (g_md3_overlay_menus_mock_fail == 13) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_popover_base_close(b);
}
/** @cond */
#undef ui_popover_base_create
#define ui_popover_base_create mock_popover_base_create
#undef ui_popover_base_destroy
#define ui_popover_base_destroy mock_popover_base_destroy
#undef ui_popover_base_close
#define ui_popover_base_close mock_popover_base_close
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Popover Implementation                                                    */
/* ========================================================================= */

/** @brief md3_popover_create function. */
ui_error_t md3_popover_create(struct ui_engine *engine,
                              struct ui_dom_node *anchor_node,
                              struct md3_popover **out_popover) {
  struct md3_popover *pop;
  ui_error_t rc;

  if (!engine || !anchor_node || !out_popover) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  pop =
      (struct md3_popover *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_popover));
  if (!pop) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(pop, 0, sizeof(struct md3_popover));
  pop->anchor_node = anchor_node;
  pop->is_open = 0;
  pop->elevation_level = 2;

  rc = ui_popover_base_create(&pop->base);
  if (rc != UI_ERROR_NONE) {
    md3_popover_destroy(pop);
    return rc;
  }

  *out_popover = pop;
  return UI_ERROR_NONE;
}

/** @brief md3_popover_destroy function. */
ui_error_t md3_popover_destroy(struct md3_popover *popover) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!popover) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (popover->base) {
    rc = ui_error_coalesce_destroy(rc, ui_popover_base_destroy(popover->base));
  }

  C_MULTIPLATFORM_FREE(popover);
  return rc;
}

/** @brief md3_popover_open function. */
ui_error_t md3_popover_open(struct md3_popover *popover) {
  if (!popover) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  popover->is_open = 1;
  return UI_ERROR_NONE;
}

/** @brief md3_popover_close function. */
ui_error_t md3_popover_close(struct md3_popover *popover) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!popover) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_popover_base_close(popover->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  popover->is_open = 0;

  return UI_ERROR_NONE;
}

/** @brief md3_popover_is_open function. */
ui_error_t md3_popover_is_open(const struct md3_popover *popover,
                               int *out_is_open) {
  if (!popover || !out_is_open) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_is_open = popover->is_open;
  return UI_ERROR_NONE;
}

/* ========================================================================= */
