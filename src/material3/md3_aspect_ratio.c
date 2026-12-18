/**
 * @file md3_aspect_ratio.c
 * @brief Implementation of Material 3 Aspect Ratio containment box wrapping
 * ui_aspect_ratio_base.
 */

/* clang-format off */
#include "material3/md3_aspect_ratio.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_aspect_ratio_base_create. */
static ui_error_t
mock_aspect_ratio_base_create(struct ui_aspect_ratio_base **out) {
  if (g_md3_containment_mock_fail == 29)
    return UI_ERROR_UNKNOWN;
  return (ui_aspect_ratio_base_create)(out);
}
/** @brief Mock wrapper for ui_aspect_ratio_base_destroy. */
static ui_error_t
mock_aspect_ratio_base_destroy(struct ui_aspect_ratio_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 30) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_aspect_ratio_base_destroy)(b));
}
/** @brief Mock wrapper for ui_aspect_ratio_base_set_ratio. */
static ui_error_t
mock_aspect_ratio_base_set_ratio(struct ui_aspect_ratio_base *b, float r) {
  if (g_md3_containment_mock_fail == 31)
    return UI_ERROR_UNKNOWN;
  return (ui_aspect_ratio_base_set_ratio)(b, r);
}
/** @cond */
#undef ui_aspect_ratio_base_create
#define ui_aspect_ratio_base_create mock_aspect_ratio_base_create
#undef ui_aspect_ratio_base_destroy
#define ui_aspect_ratio_base_destroy mock_aspect_ratio_base_destroy
#undef ui_aspect_ratio_base_set_ratio
#define ui_aspect_ratio_base_set_ratio mock_aspect_ratio_base_set_ratio
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_aspect_ratio                                                          */
/* ========================================================================= */

/** @brief md3_aspect_ratio_create function. */
ui_error_t md3_aspect_ratio_create(struct ui_engine *engine, float ratio,
                                   struct md3_aspect_ratio **out_aspect_ratio) {
  struct md3_aspect_ratio *ar = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_aspect_ratio || ratio <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ar = (struct md3_aspect_ratio *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_aspect_ratio));
  if (!ar) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ar, 0, sizeof(struct md3_aspect_ratio));

  rc = ui_aspect_ratio_base_create(&ar->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  ar->ratio = ratio;
  rc = ui_aspect_ratio_base_set_ratio(ar->base, ratio);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_aspect_ratio = ar;
  ar = NULL;

cleanup:
  if (ar) {
    md3_aspect_ratio_destroy(ar);
  }
  return rc;
}

/** @brief md3_aspect_ratio_destroy function. */
ui_error_t md3_aspect_ratio_destroy(struct md3_aspect_ratio *aspect_ratio) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!aspect_ratio) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (aspect_ratio->base) {
    rc = ui_error_coalesce_destroy(
        rc, ui_aspect_ratio_base_destroy(aspect_ratio->base));
  }
  C_MULTIPLATFORM_FREE(aspect_ratio);
  return rc;
}

/** @brief md3_aspect_ratio_set_ratio function. */
ui_error_t md3_aspect_ratio_set_ratio(struct md3_aspect_ratio *aspect_ratio,
                                      float ratio) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!aspect_ratio || !aspect_ratio->base || ratio <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_aspect_ratio_base_set_ratio(aspect_ratio->base, ratio);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  aspect_ratio->ratio = ratio;
  return UI_ERROR_NONE;
}
