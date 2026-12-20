/**
 * @file md3_page_indicator.c
 * @brief Implementation of Material 3 Page Indicator component wrapping
 * ui_page_control_base.
 */

/* clang-format off */
#include "material3/md3_page_indicator.h"
#include "material3/md3_shell_layout_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock helper clearing and destroying a page control's shadow root.
 * @param pc Page control instance.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_page_control_clear_sr_destroy(struct ui_page_control_base *pc) {
  struct ui_dom_node *sr = pc->base.shadow_root;
  pc->base.shadow_root = NULL;
  return ui_dom_node_destroy(sr);
}

/**
 * @brief Mock for ui_page_control_base_create.
 * @param out Output page control pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_page_control_base_create(struct ui_page_control_base **out) {
  ui_error_t rc;
  if (g_md3_shell_layout_mock_fail == 28) {
    return UI_ERROR_UNKNOWN;
  }
  rc = ui_page_control_base_create(out);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (g_md3_shell_layout_mock_fail == 33 ||
      g_md3_shell_layout_mock_fail == 34) {
    return mock_page_control_clear_sr_destroy(*out);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Mock for ui_page_control_base_set_number_of_pages.
 * @param b Page control pointer.
 * @param n Number of pages.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_page_control_base_set_number_of_pages(struct ui_page_control_base *b,
                                           int n) {
  if (g_md3_shell_layout_mock_fail == 29 ||
      g_md3_shell_layout_mock_fail == 33) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_md3_shell_layout_mock_fail == 34) {
    return UI_ERROR_NONE;
  }
  return ui_page_control_base_set_number_of_pages(b, n);
}

/**
 * @brief Mock for ui_page_control_base_set_current_page.
 * @param b Page control pointer.
 * @param p Current page index.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_page_control_base_set_current_page(struct ui_page_control_base *b, int p) {
  if (g_md3_shell_layout_mock_fail == 30 ||
      g_md3_shell_layout_mock_fail == 34) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_page_control_base_set_current_page(b, p);
}
/** @cond */
#undef ui_page_control_base_create
#define ui_page_control_base_create mock_page_control_base_create
#undef ui_page_control_base_set_number_of_pages
#define ui_page_control_base_set_number_of_pages                               \
  mock_page_control_base_set_number_of_pages
#undef ui_page_control_base_set_current_page
#define ui_page_control_base_set_current_page                                  \
  mock_page_control_base_set_current_page
#undef ui_dom_node_destroy
#define ui_dom_node_destroy md3_shell_mock_dom_node_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* Page Indicator Implementation                                             */
/* ========================================================================= */

/** @brief md3_page_indicator_create function. */
ui_error_t
md3_page_indicator_create(struct ui_engine *engine, int page_count,
                          struct md3_page_indicator **out_indicator) {
  struct md3_page_indicator *ind = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_indicator || page_count <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ind = (struct md3_page_indicator *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_page_indicator));
  if (!ind) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(ind, 0, sizeof(struct md3_page_indicator));
  ind->page_count = page_count;
  ind->current_page = 0;
  ind->pill_width = 16.0f;

  rc = ui_page_control_base_create(&ind->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_page_control_base_set_number_of_pages(ind->base, page_count);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_page_control_base_set_current_page(ind->base, 0);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_indicator = ind;
  ind = NULL;

cleanup:
  if (ind) {
    rc = ui_error_coalesce_destroy(rc, md3_page_indicator_destroy(ind));
  }
  return rc;
}

/** @brief md3_page_indicator_destroy function. */
ui_error_t md3_page_indicator_destroy(struct md3_page_indicator *indicator) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!indicator) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (indicator->base) {
    if (indicator->base->base.shadow_root) {
      rc = ui_error_coalesce_destroy(
          rc, ui_dom_node_destroy(indicator->base->base.shadow_root));
      indicator->base->base.shadow_root = NULL;
    }
    rc = ui_error_coalesce_destroy(
        rc, ui_page_control_base_destroy(indicator->base));
  }

  C_MULTIPLATFORM_FREE(indicator);
  return rc;
}

/** @brief md3_page_indicator_set_page_count function. */
ui_error_t
md3_page_indicator_set_page_count(struct md3_page_indicator *indicator,
                                  int page_count) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!indicator || page_count <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_page_control_base_set_number_of_pages(indicator->base, page_count);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  indicator->page_count = page_count;
  if (indicator->current_page >= page_count) {
    indicator->current_page = page_count - 1;
  }

  return UI_ERROR_NONE;
}

/** @brief md3_page_indicator_set_current_page function. */
ui_error_t
md3_page_indicator_set_current_page(struct md3_page_indicator *indicator,
                                    int current_page) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!indicator || current_page < 0 || current_page >= indicator->page_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_page_control_base_set_current_page(indicator->base, current_page);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  indicator->current_page = current_page;

  return UI_ERROR_NONE;
}

/** @brief md3_page_indicator_get_current_page function. */
ui_error_t
md3_page_indicator_get_current_page(const struct md3_page_indicator *indicator,
                                    int *out_page) {
  if (!indicator || !out_page) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_page = indicator->current_page;
  return UI_ERROR_NONE;
}
