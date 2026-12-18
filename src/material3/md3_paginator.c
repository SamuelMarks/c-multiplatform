/**
 * @file md3_paginator.c
 * @brief Implementation of Material 3 Paginator component.
 */

/* clang-format off */
#include "material3/md3_paginator.h"
#include "material3/md3_data_hierarchy_internal.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_pagination_base_create.
 * @param out Output pagination pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_create(struct ui_pagination_base **out) {
  if (g_md3_data_hierarchy_mock_fail == 6) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_create(out);
}

/**
 * @brief Mock for ui_pagination_base_destroy.
 * @param b Pagination pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_destroy(struct ui_pagination_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_data_hierarchy_mock_fail == 7) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_pagination_base_destroy)(b));
}

/**
 * @brief Mock for ui_pagination_base_set_config.
 * @param b Pagination pointer.
 * @param t Total items.
 * @param s Page size.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_set_config(struct ui_pagination_base *b,
                                                  size_t t, size_t s) {
  if (g_md3_data_hierarchy_mock_fail == 8) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_set_config(b, t, s);
}

/**
 * @brief Mock for ui_pagination_base_get_current_page.
 * @param b Pagination pointer.
 * @param out Output page index.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_pagination_base_get_current_page(const struct ui_pagination_base *b,
                                      size_t *out) {
  if (g_md3_data_hierarchy_mock_fail == 9) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_get_current_page(b, out);
}

/**
 * @brief Mock for ui_pagination_base_set_current_page.
 * @param b Pagination pointer.
 * @param p Page index.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_pagination_base_set_current_page(struct ui_pagination_base *b, size_t p) {
  if (g_md3_data_hierarchy_mock_fail == 10) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_set_current_page(b, p);
}

/**
 * @brief Mock for ui_pagination_base_get_total_pages.
 * @param b Pagination pointer.
 * @param out Output total pages.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_pagination_base_get_total_pages(const struct ui_pagination_base *b,
                                     size_t *out) {
  if (g_md3_data_hierarchy_mock_fail == 11) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_get_total_pages(b, out);
}

/**
 * @brief Mock for ui_pagination_base_next.
 * @param b Pagination pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_next(struct ui_pagination_base *b) {
  if (g_md3_data_hierarchy_mock_fail == 12) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_next(b);
}

/**
 * @brief Mock for ui_pagination_base_previous.
 * @param b Pagination pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_previous(struct ui_pagination_base *b) {
  if (g_md3_data_hierarchy_mock_fail == 13) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_previous(b);
}

/**
 * @brief Mock for ui_pagination_base_first.
 * @param b Pagination pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_first(struct ui_pagination_base *b) {
  if (g_md3_data_hierarchy_mock_fail == 14) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_first(b);
}

/**
 * @brief Mock for ui_pagination_base_last.
 * @param b Pagination pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_pagination_base_last(struct ui_pagination_base *b) {
  if (g_md3_data_hierarchy_mock_fail == 15) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_pagination_base_last(b);
}

/** @cond */
#undef ui_pagination_base_create
#define ui_pagination_base_create mock_pagination_base_create
#undef ui_pagination_base_destroy
#define ui_pagination_base_destroy mock_pagination_base_destroy
#undef ui_pagination_base_set_config
#define ui_pagination_base_set_config mock_pagination_base_set_config
#undef ui_pagination_base_get_current_page
#define ui_pagination_base_get_current_page                                    \
  mock_pagination_base_get_current_page
#undef ui_pagination_base_set_current_page
#define ui_pagination_base_set_current_page                                    \
  mock_pagination_base_set_current_page
#undef ui_pagination_base_get_total_pages
#define ui_pagination_base_get_total_pages mock_pagination_base_get_total_pages
#undef ui_pagination_base_next
#define ui_pagination_base_next mock_pagination_base_next
#undef ui_pagination_base_previous
#define ui_pagination_base_previous mock_pagination_base_previous
#undef ui_pagination_base_first
#define ui_pagination_base_first mock_pagination_base_first
#undef ui_pagination_base_last
#define ui_pagination_base_last mock_pagination_base_last
/** @endcond */
#endif

ui_error_t md3_paginator_create(struct ui_engine *engine,
                                struct md3_paginator **out_paginator) {
  struct md3_paginator *p;
  ui_error_t rc;

  if (engine == NULL || out_paginator == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  p = (struct md3_paginator *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_paginator));
  if (p == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(p, 0, sizeof(struct md3_paginator));

  rc = ui_pagination_base_create(&p->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(p);
    return rc;
  }

  p->total_items = 0;
  p->page_size = 10;
  p->current_page = 0;
  p->is_compact = 0;
  p->is_expressive = 0;
  p->page_size_options[0] = 5;
  p->page_size_options[1] = 10;
  p->page_size_options[2] = 25;
  p->page_size_options[3] = 50;
  p->page_size_options[4] = 100;
  p->page_size_option_count = 5;

  *out_paginator = p;
  return UI_ERROR_NONE;
}

ui_error_t md3_paginator_destroy(struct md3_paginator *paginator) {
  ui_error_t rc = UI_ERROR_NONE;

  if (paginator == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (paginator->base != NULL) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_pagination_base_destroy(paginator->base));
    paginator->base = NULL;
  }

  C_MULTIPLATFORM_FREE(paginator);
  return rc;
}

ui_error_t md3_paginator_set_config(struct md3_paginator *paginator,
                                    size_t total_items, size_t page_size) {
  size_t cur_page = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (paginator == NULL || paginator->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_pagination_base_set_config(paginator->base, total_items, page_size);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_pagination_base_get_current_page(paginator->base, &cur_page);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  paginator->total_items = total_items;
  paginator->page_size = page_size;
  paginator->current_page = cur_page;
  return UI_ERROR_NONE;
}

ui_error_t md3_paginator_set_current_page(struct md3_paginator *paginator,
                                          size_t page_index) {
  ui_error_t rc;

  if (paginator == NULL || paginator->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_pagination_base_set_current_page(paginator->base, page_index);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_pagination_base_get_current_page(paginator->base,
                                             &paginator->current_page);
}

ui_error_t md3_paginator_get_current_page(const struct md3_paginator *paginator,
                                          size_t *out_page) {
  if (paginator == NULL || paginator->base == NULL || out_page == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_pagination_base_get_current_page(paginator->base, out_page);
}

ui_error_t md3_paginator_get_total_pages(const struct md3_paginator *paginator,
                                         size_t *out_total_pages) {
  if (paginator == NULL || paginator->base == NULL || out_total_pages == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_pagination_base_get_total_pages(paginator->base, out_total_pages);
}

ui_error_t md3_paginator_next(struct md3_paginator *paginator) {
  ui_error_t rc;

  if (paginator == NULL || paginator->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_pagination_base_next(paginator->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_pagination_base_get_current_page(paginator->base,
                                             &paginator->current_page);
}

ui_error_t md3_paginator_prev(struct md3_paginator *paginator) {
  ui_error_t rc;

  if (paginator == NULL || paginator->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_pagination_base_previous(paginator->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_pagination_base_get_current_page(paginator->base,
                                             &paginator->current_page);
}

ui_error_t md3_paginator_first(struct md3_paginator *paginator) {
  ui_error_t rc;

  if (paginator == NULL || paginator->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_pagination_base_first(paginator->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_pagination_base_get_current_page(paginator->base,
                                             &paginator->current_page);
}

ui_error_t md3_paginator_last(struct md3_paginator *paginator) {
  ui_error_t rc;

  if (paginator == NULL || paginator->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_pagination_base_last(paginator->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_pagination_base_get_current_page(paginator->base,
                                             &paginator->current_page);
}

ui_error_t md3_paginator_set_page_size_options(struct md3_paginator *paginator,
                                               const size_t *options,
                                               size_t count) {
  size_t i;

  if (paginator == NULL || options == NULL || count == 0 || count > 8) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  paginator->page_size_option_count = count;
  for (i = 0; i < count; ++i) {
    paginator->page_size_options[i] = options[i];
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_paginator_get_page_size(const struct md3_paginator *paginator,
                                       size_t *out_page_size) {
  if (paginator == NULL || out_page_size == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_page_size = paginator->page_size;
  return UI_ERROR_NONE;
}

ui_error_t md3_paginator_set_page_size(struct md3_paginator *paginator,
                                       size_t page_size) {
  if (paginator == NULL || page_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return md3_paginator_set_config(paginator, paginator->total_items, page_size);
}

ui_error_t md3_paginator_get_range_label(const struct md3_paginator *paginator,
                                         char *buffer, size_t buffer_size) {
  size_t start;
  size_t end;
  char tmp_buf[128];

  if (paginator == NULL || buffer == NULL || buffer_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (paginator->total_items == 0) {
    start = 0;
    end = 0;
  } else {
    start = paginator->current_page * paginator->page_size + 1;
    end = (paginator->current_page + 1) * paginator->page_size;
    if (end > paginator->total_items) {
      end = paginator->total_items;
    }
  }

#if defined(_MSC_VER)
  sprintf_s(tmp_buf, sizeof(tmp_buf), "%lu - %lu of %lu", (unsigned long)start,
            (unsigned long)end, (unsigned long)paginator->total_items);
  strncpy_s(buffer, buffer_size, tmp_buf, _TRUNCATE);
#else
  sprintf(tmp_buf, "%lu - %lu of %lu", (unsigned long)start, (unsigned long)end,
          (unsigned long)paginator->total_items);
  strncpy(buffer, tmp_buf, buffer_size - 1);
  buffer[buffer_size - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

ui_error_t md3_paginator_set_compact(struct md3_paginator *paginator,
                                     int compact) {
  if (paginator == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  paginator->is_compact = compact ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_paginator_set_expressive(struct md3_paginator *paginator,
                                        int enabled) {
  if (paginator == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  paginator->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
