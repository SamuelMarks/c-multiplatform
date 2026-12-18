/**
 * @file md3_loading_indicator.c
 * @brief Implementation of Material 3 Expressive Loading Indicator component
 * wrapping ui_progress_base.
 */

/* clang-format off */
#include "material3/md3_loading_indicator.h"
#include "material3/md3_shell_layout_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global flag to simulate failures in mocked dependencies. */
int g_md3_shell_layout_mock_fail = 0;

/** @brief Fault-injecting wrapper around ui_dom_node_create. */
ui_error_t md3_shell_mock_dom_node_create(enum ui_dom_node_type t,
                                          struct ui_dom_node **out) {
  if (g_md3_shell_layout_mock_fail == 7) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_md3_shell_layout_mock_fail == 32) {
    static int calls = 0;
    if (++calls == 2) {
      calls = 0;
      g_md3_shell_layout_mock_fail = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_dom_node_create(t, out);
}

/** @brief Fault-injecting wrapper around ui_dom_node_destroy. */
ui_error_t md3_shell_mock_dom_node_destroy(struct ui_dom_node *n) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 31) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_dom_node_destroy)(n));
}
/**
 * @brief Mock for ui_progress_base_create.
 * @param out Output progress pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_progress_base_create(struct ui_progress_base **out) {
  if (g_md3_shell_layout_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_progress_base_create(out);
}

/**
 * @brief Mock for ui_progress_base_set_indeterminate.
 * @param b Progress pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_progress_base_set_indeterminate(struct ui_progress_base *b) {
  if (g_md3_shell_layout_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_progress_base_set_indeterminate(b);
}

/**
 * @brief Mock for ui_progress_base_destroy.
 * @param b Progress pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_progress_base_destroy(struct ui_progress_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 3) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_progress_base_destroy)(b));
}
/** @cond */
#undef ui_progress_base_create
#define ui_progress_base_create mock_progress_base_create
#undef ui_progress_base_set_indeterminate
#define ui_progress_base_set_indeterminate mock_progress_base_set_indeterminate
#undef ui_progress_base_destroy
#define ui_progress_base_destroy mock_progress_base_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* Loading Indicator Implementation                                          */
/* ========================================================================= */

/** @brief md3_loading_indicator_create function. */
ui_error_t
md3_loading_indicator_create(struct ui_engine *engine,
                             enum md3_loading_indicator_style style,
                             struct md3_loading_indicator **out_indicator) {
  struct md3_loading_indicator *ind = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_indicator ||
      (style != MD3_LOADING_INDICATOR_CONTAINED &&
       style != MD3_LOADING_INDICATOR_UNCONTAINED)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ind = (struct md3_loading_indicator *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_loading_indicator));
  if (!ind) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(ind, 0, sizeof(struct md3_loading_indicator));
  ind->style = style;
  ind->size = MD3_LOADING_INDICATOR_SIZE_STANDARD;
  ind->progress = 0.0f;
  ind->shape_stage = 0;
  ind->is_reduced_motion = 0;
  ind->pulse_opacity = 1.0f;

  rc = ui_progress_base_create(&ind->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_progress_base_set_indeterminate(ind->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_indicator = ind;
  ind = NULL;

cleanup:
  if (ind) {
    md3_loading_indicator_destroy(ind);
  }
  return rc;
}

/** @brief md3_loading_indicator_destroy function. */
ui_error_t
md3_loading_indicator_destroy(struct md3_loading_indicator *indicator) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!indicator) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (indicator->base) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_progress_base_destroy(indicator->base));
  }

  C_MULTIPLATFORM_FREE(indicator);
  return rc;
}

/** @brief md3_loading_indicator_set_size function. */
ui_error_t
md3_loading_indicator_set_size(struct md3_loading_indicator *indicator,
                               enum md3_loading_indicator_size size) {
  if (!indicator || (size != MD3_LOADING_INDICATOR_SIZE_COMPACT &&
                     size != MD3_LOADING_INDICATOR_SIZE_STANDARD &&
                     size != MD3_LOADING_INDICATOR_SIZE_LARGE)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  indicator->size = size;
  return UI_ERROR_NONE;
}

/** @brief md3_loading_indicator_set_reduced_motion function. */
ui_error_t md3_loading_indicator_set_reduced_motion(
    struct md3_loading_indicator *indicator, int enabled) {
  if (!indicator) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  indicator->is_reduced_motion = (enabled != 0);
  return UI_ERROR_NONE;
}

/** @brief md3_loading_indicator_update function. */
ui_error_t md3_loading_indicator_update(struct md3_loading_indicator *indicator,
                                        float elapsed_s) {
  if (!indicator || elapsed_s < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (indicator->is_reduced_motion) {
    indicator->pulse_opacity += elapsed_s * 2.0f;
    if (indicator->pulse_opacity > 1.0f) {
      indicator->pulse_opacity = 0.3f;
    }
  } else {
    indicator->progress += elapsed_s * 1.5f;
    while (indicator->progress >= 1.0f) {
      indicator->progress -= 1.0f;
      indicator->shape_stage = (indicator->shape_stage + 1) % 5;
    }
  }

  return UI_ERROR_NONE;
}
