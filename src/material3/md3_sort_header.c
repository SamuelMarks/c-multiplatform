/**
 * @file md3_sort_header.c
 * @brief Implementation of Material 3 Sort Header component.
 */

/* clang-format off */
#include "material3/md3_sort_header.h"
#include "material3/md3_data_hierarchy_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_sort_header_base_create.
 * @param out Output sort header.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_sort_header_base_create(struct ui_sort_header_base **out) {
  if (g_md3_data_hierarchy_mock_fail == 16) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_sort_header_base_create(out);
}

/**
 * @brief Mock for ui_sort_header_base_destroy.
 * @param b Sort header pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_sort_header_base_destroy(struct ui_sort_header_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_data_hierarchy_mock_fail == 17) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_sort_header_base_destroy)(b));
}

/**
 * @brief Mock for ui_sort_header_base_toggle.
 * @param b Sort header pointer.
 * @param id Column ID.
 * @return ui_error_t result code.
 */
static ui_error_t mock_sort_header_base_toggle(struct ui_sort_header_base *b,
                                               void *id) {
  if (g_md3_data_hierarchy_mock_fail == 18) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_sort_header_base_toggle(b, id);
}

/** @cond */
#undef ui_sort_header_base_create
#define ui_sort_header_base_create mock_sort_header_base_create
#undef ui_sort_header_base_destroy
#define ui_sort_header_base_destroy mock_sort_header_base_destroy
#undef ui_sort_header_base_toggle
#define ui_sort_header_base_toggle mock_sort_header_base_toggle
/** @endcond */
#endif

ui_error_t md3_sort_header_create(struct ui_engine *engine,
                                  const char *column_id,
                                  struct md3_sort_header **out_header) {
  struct md3_sort_header *h;
  ui_error_t rc;

  if (engine == NULL || column_id == NULL || out_header == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  h = (struct md3_sort_header *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_sort_header));
  if (h == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(h, 0, sizeof(struct md3_sort_header));

  rc = ui_sort_header_base_create(&h->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(h);
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(h->column_id, sizeof(h->column_id), column_id,
            sizeof(h->column_id) - 1);
#else
  strncpy(h->column_id, column_id, sizeof(h->column_id) - 1);
  h->column_id[sizeof(h->column_id) - 1] = '\0';
#endif

  h->direction = UI_SORT_NONE;
  h->allow_none = 1;
  h->priority = 0;
  h->is_expressive = 0;

  *out_header = h;
  return UI_ERROR_NONE;
}

ui_error_t md3_sort_header_destroy(struct md3_sort_header *header) {
  ui_error_t rc = UI_ERROR_NONE;

  if (header == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (header->base != NULL) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_sort_header_base_destroy(header->base));
    header->base = NULL;
  }

  C_MULTIPLATFORM_FREE(header);
  return rc;
}

ui_error_t md3_sort_header_cycle(struct md3_sort_header *header) {
  enum ui_sort_direction next_dir = UI_SORT_NONE;
  ui_error_t rc = UI_ERROR_NONE;

  if (header == NULL || header->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (header->direction == UI_SORT_NONE) {
    next_dir = UI_SORT_ASCENDING;
  } else if (header->direction == UI_SORT_ASCENDING) {
    next_dir = UI_SORT_DESCENDING;
  } else {
    next_dir = header->allow_none ? UI_SORT_NONE : UI_SORT_ASCENDING;
  }

  rc = ui_sort_header_base_toggle(header->base, (void *)header->column_id);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  header->direction = next_dir;
  return UI_ERROR_NONE;
}

ui_error_t md3_sort_header_set_direction(struct md3_sort_header *header,
                                         enum ui_sort_direction direction) {
  if (header == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  header->direction = direction;
  return UI_ERROR_NONE;
}

ui_error_t
md3_sort_header_get_direction(const struct md3_sort_header *header,
                              enum ui_sort_direction *out_direction) {
  if (header == NULL || out_direction == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_direction = header->direction;
  return UI_ERROR_NONE;
}

ui_error_t md3_sort_header_set_cycle_mode(struct md3_sort_header *header,
                                          int allow_none) {
  if (header == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  header->allow_none = allow_none ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t
md3_sort_header_get_arrow_rotation(const struct md3_sort_header *header,
                                   float *out_degrees) {
  if (header == NULL || out_degrees == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (header->direction == UI_SORT_ASCENDING) {
    *out_degrees = 0.0f;
  } else if (header->direction == UI_SORT_DESCENDING) {
    *out_degrees = 180.0f;
  } else {
    *out_degrees = -1.0f;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_sort_header_set_priority(struct md3_sort_header *header,
                                        int priority) {
  if (header == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  header->priority = priority;
  return UI_ERROR_NONE;
}

ui_error_t md3_sort_header_get_priority(const struct md3_sort_header *header,
                                        int *out_priority) {
  if (header == NULL || out_priority == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_priority = header->priority;
  return UI_ERROR_NONE;
}

ui_error_t md3_sort_header_set_expressive(struct md3_sort_header *header,
                                          int enabled) {
  if (header == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  header->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
