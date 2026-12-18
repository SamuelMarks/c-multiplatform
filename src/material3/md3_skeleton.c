/**
 * @file md3_skeleton.c
 * @brief Implementation of Material 3 Shimmer Skeleton placeholder wrapping
 * ui_skeleton_base.
 */

/* clang-format off */
#include "material3/md3_skeleton.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_skeleton_base_create. */
static ui_error_t mock_skeleton_base_create(struct ui_skeleton_base **out) {
  if (g_md3_containment_mock_fail == 20)
    return UI_ERROR_UNKNOWN;
  return (ui_skeleton_base_create)(out);
}
/** @brief Mock wrapper for ui_skeleton_base_destroy. */
static ui_error_t mock_skeleton_base_destroy(struct ui_skeleton_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 21) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_skeleton_base_destroy)(b));
}
/** @brief Mock wrapper for ui_skeleton_base_set_dimensions. */
static ui_error_t mock_skeleton_base_set_dimensions(struct ui_skeleton_base *b,
                                                    int w, int h) {
  if (g_md3_containment_mock_fail == 22)
    return UI_ERROR_UNKNOWN;
  return (ui_skeleton_base_set_dimensions)(b, w, h);
}
/** @brief Mock wrapper for ui_skeleton_base_set_shape. */
static ui_error_t mock_skeleton_base_set_shape(struct ui_skeleton_base *b,
                                               enum ui_skeleton_shape shape) {
  if (g_md3_containment_mock_fail == 36)
    return UI_ERROR_UNKNOWN;
  return (ui_skeleton_base_set_shape)(b, shape);
}
/** @cond */
#undef ui_skeleton_base_create
#define ui_skeleton_base_create mock_skeleton_base_create
#undef ui_skeleton_base_destroy
#define ui_skeleton_base_destroy mock_skeleton_base_destroy
#undef ui_skeleton_base_set_dimensions
#define ui_skeleton_base_set_dimensions mock_skeleton_base_set_dimensions
#undef ui_skeleton_base_set_shape
#define ui_skeleton_base_set_shape mock_skeleton_base_set_shape
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_skeleton                                                              */
/* ========================================================================= */

/** @brief md3_skeleton_create function. */
ui_error_t md3_skeleton_create(struct ui_engine *engine,
                               enum md3_skeleton_variant variant,
                               struct md3_skeleton **out_skeleton) {
  struct md3_skeleton *skel = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  enum ui_skeleton_shape shape = UI_SKELETON_SHAPE_RECTANGLE;

  if (!engine || !out_skeleton) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  skel = (struct md3_skeleton *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_skeleton));
  if (!skel) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(skel, 0, sizeof(struct md3_skeleton));

  rc = ui_skeleton_base_create(&skel->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  skel->variant = variant;
  skel->width = (variant == MD3_SKELETON_CIRCULAR) ? 40.0f : 120.0f;
  skel->height = (variant == MD3_SKELETON_CIRCULAR) ? 40.0f : 20.0f;
  skel->shimmer_duration_ms = 1500.0f;
  skel->is_reduced_motion = 0;

  shape = (variant == MD3_SKELETON_CIRCULAR) ? UI_SKELETON_SHAPE_CIRCLE
          : (variant == MD3_SKELETON_BUTTON_PILL)
              ? UI_SKELETON_SHAPE_ROUNDED_RECTANGLE
              : UI_SKELETON_SHAPE_RECTANGLE;

  rc = ui_skeleton_base_set_shape(skel->base, shape);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_skeleton = skel;
  skel = NULL;

cleanup:
  if (skel) {
    md3_skeleton_destroy(skel);
  }
  return rc;
}

/** @brief md3_skeleton_destroy function. */
ui_error_t md3_skeleton_destroy(struct md3_skeleton *skeleton) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!skeleton) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (skeleton->base) {
    rc =
        ui_error_coalesce_destroy(rc, ui_skeleton_base_destroy(skeleton->base));
  }
  C_MULTIPLATFORM_FREE(skeleton);
  return rc;
}

/** @brief md3_skeleton_set_size function. */
ui_error_t md3_skeleton_set_size(struct md3_skeleton *skeleton, float width,
                                 float height) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!skeleton || width <= 0.0f || height <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_skeleton_base_set_dimensions(skeleton->base, (int)width, (int)height);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  skeleton->width = width;
  skeleton->height = height;

  return UI_ERROR_NONE;
}
