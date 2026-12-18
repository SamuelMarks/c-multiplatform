/**
 * @file md3_breadcrumbs.c
 * @brief Implementation of Material 3 Breadcrumbs Navigation component wrapping
 * ui_breadcrumbs_base.
 */

/* clang-format off */
#include "material3/md3_breadcrumbs.h"
#include "material3/md3_shell_layout_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_breadcrumbs_base_create.
 * @param r Router pointer.
 * @param out Output breadcrumbs pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_breadcrumbs_base_create(struct ui_router *r,
                             struct ui_breadcrumbs_base **out) {
  if (g_md3_shell_layout_mock_fail == 24) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_breadcrumbs_base_create(r, out);
}

/**
 * @brief Mock for ui_breadcrumbs_base_destroy.
 * @param b Breadcrumbs pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_breadcrumbs_base_destroy(struct ui_breadcrumbs_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 25) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_breadcrumbs_base_destroy)(b));
}

/**
 * @brief Mock for ui_breadcrumbs_base_set_path.
 * @param b Breadcrumbs pointer.
 * @param p Path string.
 * @return ui_error_t result code.
 */
static ui_error_t mock_breadcrumbs_base_set_path(struct ui_breadcrumbs_base *b,
                                                 const char *p) {
  if (g_md3_shell_layout_mock_fail == 26) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_breadcrumbs_base_set_path(b, p);
}

/**
 * @brief Mock for ui_breadcrumbs_base_simulate_click.
 * @param b Breadcrumbs pointer.
 * @param idx Index.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_breadcrumbs_base_simulate_click(struct ui_breadcrumbs_base *b,
                                     size_t idx) {
  if (g_md3_shell_layout_mock_fail == 27) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_breadcrumbs_base_simulate_click(b, idx);
}
/** @cond */
#undef ui_breadcrumbs_base_create
#define ui_breadcrumbs_base_create mock_breadcrumbs_base_create
#undef ui_breadcrumbs_base_destroy
#define ui_breadcrumbs_base_destroy mock_breadcrumbs_base_destroy
#undef ui_breadcrumbs_base_set_path
#define ui_breadcrumbs_base_set_path mock_breadcrumbs_base_set_path
#undef ui_breadcrumbs_base_simulate_click
#define ui_breadcrumbs_base_simulate_click mock_breadcrumbs_base_simulate_click
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* Breadcrumbs Implementation                                                */
/* ========================================================================= */

/** @brief md3_breadcrumbs_create function. */
ui_error_t md3_breadcrumbs_create(struct ui_engine *engine,
                                  struct md3_breadcrumbs **out_breadcrumbs) {
  struct md3_breadcrumbs *bc;
  ui_error_t rc;

  if (!engine || !out_breadcrumbs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  bc = (struct md3_breadcrumbs *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_breadcrumbs));
  if (!bc) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(bc, 0, sizeof(struct md3_breadcrumbs));
  bc->max_items = 8;
  bc->item_count = 0;
  bc->active_index = 0;

#if defined(_MSC_VER)
  strncpy_s(bc->separator, sizeof(bc->separator), "/", _TRUNCATE);
#else
  strncpy(bc->separator, "/", sizeof(bc->separator) - 1);
  bc->separator[sizeof(bc->separator) - 1] = '\0';
#endif

  rc = ui_breadcrumbs_base_create(NULL, &bc->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(bc);
    return rc;
  }

  *out_breadcrumbs = bc;
  return UI_ERROR_NONE;
}

/** @brief md3_breadcrumbs_destroy function. */
ui_error_t md3_breadcrumbs_destroy(struct md3_breadcrumbs *breadcrumbs) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!breadcrumbs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (breadcrumbs->base) {
    rc = ui_error_coalesce_destroy(
        rc, ui_breadcrumbs_base_destroy(breadcrumbs->base));
  }

  C_MULTIPLATFORM_FREE(breadcrumbs);
  return rc;
}

/** @brief md3_breadcrumbs_add_item function. */
ui_error_t md3_breadcrumbs_add_item(struct md3_breadcrumbs *breadcrumbs,
                                    const char *label, const char *href) {
  struct md3_breadcrumb_item *item = NULL;
  char candidate_label[128];
  char full_path[512];
  size_t i = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!breadcrumbs || !label || breadcrumbs->item_count >= 32) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(candidate_label, 0, sizeof(candidate_label));
#if defined(_MSC_VER)
  strncpy_s(candidate_label, sizeof(candidate_label), label, _TRUNCATE);
#else
  strncpy(candidate_label, label, sizeof(candidate_label) - 1);
  candidate_label[sizeof(candidate_label) - 1] = '\0';
#endif

  full_path[0] = '\0';
  for (i = 0; i < breadcrumbs->item_count; i++) {
#if defined(_MSC_VER)
    strcat_s(full_path, sizeof(full_path), "/");
    strcat_s(full_path, sizeof(full_path), breadcrumbs->items[i].label);
#else
    strncat(full_path, "/", sizeof(full_path) - strlen(full_path) - 1);
    strncat(full_path, breadcrumbs->items[i].label,
            sizeof(full_path) - strlen(full_path) - 1);
#endif
  }
#if defined(_MSC_VER)
  strcat_s(full_path, sizeof(full_path), "/");
  strcat_s(full_path, sizeof(full_path), candidate_label);
#else
  strncat(full_path, "/", sizeof(full_path) - strlen(full_path) - 1);
  strncat(full_path, candidate_label,
          sizeof(full_path) - strlen(full_path) - 1);
#endif

  rc = ui_breadcrumbs_base_set_path(breadcrumbs->base, full_path);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  item = &breadcrumbs->items[breadcrumbs->item_count];
  memset(item, 0, sizeof(struct md3_breadcrumb_item));
  memcpy(item->label, candidate_label, sizeof(item->label));
#if defined(_MSC_VER)
  if (href) {
    strncpy_s(item->href, sizeof(item->href), href, _TRUNCATE);
  }
#else
  if (href) {
    strncpy(item->href, href, sizeof(item->href) - 1);
    item->href[sizeof(item->href) - 1] = '\0';
  }
#endif

  breadcrumbs->active_index = breadcrumbs->item_count;
  breadcrumbs->item_count++;

  return UI_ERROR_NONE;
}

/** @brief md3_breadcrumbs_set_separator function. */
ui_error_t md3_breadcrumbs_set_separator(struct md3_breadcrumbs *breadcrumbs,
                                         const char *separator) {
  if (!breadcrumbs || !separator) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(breadcrumbs->separator, sizeof(breadcrumbs->separator), separator,
            _TRUNCATE);
#else
  strncpy(breadcrumbs->separator, separator,
          sizeof(breadcrumbs->separator) - 1);
  breadcrumbs->separator[sizeof(breadcrumbs->separator) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_breadcrumbs_set_max_items function. */
ui_error_t md3_breadcrumbs_set_max_items(struct md3_breadcrumbs *breadcrumbs,
                                         size_t max_items) {
  if (!breadcrumbs || max_items < 2) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  breadcrumbs->max_items = max_items;
  return UI_ERROR_NONE;
}

/** @brief md3_breadcrumbs_simulate_click function. */
ui_error_t md3_breadcrumbs_simulate_click(struct md3_breadcrumbs *breadcrumbs,
                                          size_t index) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!breadcrumbs || index >= breadcrumbs->item_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_breadcrumbs_base_simulate_click(breadcrumbs->base, index);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  breadcrumbs->active_index = index;

  return UI_ERROR_NONE;
}
