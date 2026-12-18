/**
 * @file md3_empty_state.c
 * @brief Implementation of Material 3 Empty State presentation component
 * wrapping ui_empty_state_base.
 */

/* clang-format off */
#include "material3/md3_empty_state.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_empty_state_base_create. */
static ui_error_t
mock_empty_state_base_create(struct ui_empty_state_base **out) {
  if (g_md3_containment_mock_fail == 23)
    return UI_ERROR_UNKNOWN;
  return (ui_empty_state_base_create)(out);
}
/** @brief Mock wrapper for ui_empty_state_base_set_title. */
static ui_error_t mock_empty_state_base_set_title(struct ui_empty_state_base *b,
                                                  const char *t) {
  if (g_md3_containment_mock_fail == 24)
    return UI_ERROR_UNKNOWN;
  return (ui_empty_state_base_set_title)(b, t);
}
/** @brief Mock wrapper for ui_empty_state_base_set_description. */
static ui_error_t
mock_empty_state_base_set_description(struct ui_empty_state_base *b,
                                      const char *d) {
  if (g_md3_containment_mock_fail == 25)
    return UI_ERROR_UNKNOWN;
  return (ui_empty_state_base_set_description)(b, d);
}
/** @cond */
#undef ui_empty_state_base_create
#define ui_empty_state_base_create mock_empty_state_base_create
#undef ui_empty_state_base_set_title
#define ui_empty_state_base_set_title mock_empty_state_base_set_title
#undef ui_empty_state_base_set_description
#define ui_empty_state_base_set_description                                    \
  mock_empty_state_base_set_description
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_empty_state                                                           */
/* ========================================================================= */

/** @brief md3_empty_state_create function. */
ui_error_t md3_empty_state_create(struct ui_engine *engine,
                                  struct md3_empty_state **out_empty_state) {
  struct md3_empty_state *es;
  ui_error_t rc;

  if (!engine || !out_empty_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  es = (struct md3_empty_state *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_empty_state));
  if (!es) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(es, 0, sizeof(struct md3_empty_state));

  rc = ui_empty_state_base_create(&es->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(es);
    return rc;
  }

  es->title[0] = '\0';
  es->description[0] = '\0';
  es->primary_action_label[0] = '\0';

  *out_empty_state = es;
  return UI_ERROR_NONE;
}

/** @brief md3_empty_state_destroy function. */
ui_error_t md3_empty_state_destroy(struct md3_empty_state *empty_state) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!empty_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_error_coalesce_destroy(
      rc, ui_empty_state_base_destroy(empty_state->base));
  C_MULTIPLATFORM_FREE(empty_state);
  return rc;
}

/** @brief md3_empty_state_set_content function. */
ui_error_t md3_empty_state_set_content(struct md3_empty_state *empty_state,
                                       const char *title,
                                       const char *description) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!empty_state || !title) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_empty_state_base_set_title(empty_state->base, title);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (description) {
    rc = ui_empty_state_base_set_description(empty_state->base, description);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

#if defined(_MSC_VER)
  strncpy_s(empty_state->title, sizeof(empty_state->title), title, _TRUNCATE);
  if (description) {
    strncpy_s(empty_state->description, sizeof(empty_state->description),
              description, _TRUNCATE);
  } else {
    empty_state->description[0] = '\0';
  }
#else
  strncpy(empty_state->title, title, sizeof(empty_state->title) - 1);
  empty_state->title[sizeof(empty_state->title) - 1] = '\0';
  if (description) {
    strncpy(empty_state->description, description,
            sizeof(empty_state->description) - 1);
    empty_state->description[sizeof(empty_state->description) - 1] = '\0';
  } else {
    empty_state->description[0] = '\0';
  }
#endif

  return UI_ERROR_NONE;
}
