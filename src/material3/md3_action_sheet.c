/**
 * @file md3_action_sheet.c
 * @brief Implementation of Material 3 Action Sheet component wrapping
 * ui_action_sheet_base.
 */

/* clang-format off */
#include "material3/md3_action_sheet.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_action_sheet_base_create.
 * @param out Output action sheet pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_action_sheet_base_create(struct ui_action_sheet_base **out) {
  if (g_md3_overlay_menus_mock_fail == 28) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_action_sheet_base_create(out);
}

/**
 * @brief Mock for ui_action_sheet_base_destroy.
 * @param b Action sheet pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_action_sheet_base_destroy(struct ui_action_sheet_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 29) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_action_sheet_base_destroy)(b));
}

/**
 * @brief Mock for ui_action_sheet_base_set_open.
 * @param b Action sheet pointer.
 * @param o Open state.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_action_sheet_base_set_open(struct ui_action_sheet_base *b, int o) {
  if (g_md3_overlay_menus_mock_fail == 30) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_action_sheet_base_set_open(b, o);
}
/** @cond */
#undef ui_action_sheet_base_create
#define ui_action_sheet_base_create mock_action_sheet_base_create
#undef ui_action_sheet_base_destroy
#define ui_action_sheet_base_destroy mock_action_sheet_base_destroy
#undef ui_action_sheet_base_set_open
#define ui_action_sheet_base_set_open mock_action_sheet_base_set_open
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Action Sheet Implementation                                               */
/* ========================================================================= */

/** @brief md3_action_sheet_create function. */
ui_error_t md3_action_sheet_create(struct ui_engine *engine,
                                   struct md3_action_sheet **out_sheet) {
  struct md3_action_sheet *as;
  ui_error_t rc;

  if (!engine || !out_sheet) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  as = (struct md3_action_sheet *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_action_sheet));
  if (!as) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(as, 0, sizeof(struct md3_action_sheet));
  as->action_count = 0;
  as->is_open = 0;

  rc = ui_action_sheet_base_create(&as->base);
  if (rc != UI_ERROR_NONE) {
    md3_action_sheet_destroy(as);
    return rc;
  }

  *out_sheet = as;
  return UI_ERROR_NONE;
}

/** @brief md3_action_sheet_destroy function. */
ui_error_t md3_action_sheet_destroy(struct md3_action_sheet *sheet) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!sheet) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (sheet->base) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_action_sheet_base_destroy(sheet->base));
  }

  C_MULTIPLATFORM_FREE(sheet);
  return rc;
}

/** @brief md3_action_sheet_add_action function. */
ui_error_t md3_action_sheet_add_action(struct md3_action_sheet *sheet,
                                       const char *label, const char *icon) {
  struct md3_action_sheet_item *item;

  if (!sheet || !label || sheet->action_count >= 16) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  item = &sheet->actions[sheet->action_count];
  memset(item, 0, sizeof(struct md3_action_sheet_item));

#if defined(_MSC_VER)
  strncpy_s(item->label, sizeof(item->label), label, _TRUNCATE);
  if (icon) {
    strncpy_s(item->icon, sizeof(item->icon), icon, _TRUNCATE);
  }
#else
  strncpy(item->label, label, sizeof(item->label) - 1);
  item->label[sizeof(item->label) - 1] = '\0';
  if (icon) {
    strncpy(item->icon, icon, sizeof(item->icon) - 1);
    item->icon[sizeof(item->icon) - 1] = '\0';
  }
#endif

  sheet->action_count++;
  return UI_ERROR_NONE;
}

/** @brief md3_action_sheet_set_cancel_action function. */
ui_error_t md3_action_sheet_set_cancel_action(struct md3_action_sheet *sheet,
                                              const char *cancel_label) {
  if (!sheet || !cancel_label) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(sheet->cancel_label, sizeof(sheet->cancel_label), cancel_label,
            _TRUNCATE);
#else
  strncpy(sheet->cancel_label, cancel_label, sizeof(sheet->cancel_label) - 1);
  sheet->cancel_label[sizeof(sheet->cancel_label) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_action_sheet_set_open function. */
ui_error_t md3_action_sheet_set_open(struct md3_action_sheet *sheet,
                                     int is_open) {
  int normalized = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!sheet) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  normalized = (is_open != 0);
  rc = ui_action_sheet_base_set_open(sheet->base, normalized);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  sheet->is_open = normalized;

  return UI_ERROR_NONE;
}

/** @brief md3_action_sheet_is_open function. */
ui_error_t md3_action_sheet_is_open(const struct md3_action_sheet *sheet,
                                    int *out_is_open) {
  if (!sheet || !out_is_open) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_is_open = sheet->is_open;
  return UI_ERROR_NONE;
}

/* ========================================================================= */
