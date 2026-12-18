/**
 * @file md3_coachmark.c
 * @brief Implementation of Material 3 Coachmark Guided Tour component wrapping
 * ui_coachmark_tour.
 */

/* clang-format off */
#include "material3/md3_coachmark.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

/* Coachmark Implementation                                                  */
/* ========================================================================= */

/** @brief md3_coachmark_create function. */
ui_error_t md3_coachmark_create(struct ui_engine *engine,
                                struct ui_dom_node *target_node,
                                struct md3_coachmark **out_coachmark) {
  struct md3_coachmark *cm;

  if (!engine || !target_node || !out_coachmark) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cm = (struct md3_coachmark *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_coachmark));
  if (!cm) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(cm, 0, sizeof(struct md3_coachmark));
  cm->target_node = target_node;
  cm->current_step = 0;
  cm->total_steps = 1;
  cm->is_active = 0;

  *out_coachmark = cm;
  return UI_ERROR_NONE;
}

/** @brief md3_coachmark_destroy function. */
ui_error_t md3_coachmark_destroy(struct md3_coachmark *coachmark) {
  if (!coachmark) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  C_MULTIPLATFORM_FREE(coachmark);
  return UI_ERROR_NONE;
}

/** @brief md3_coachmark_set_content function. */
ui_error_t md3_coachmark_set_content(struct md3_coachmark *coachmark,
                                     const char *title, const char *description,
                                     int step_index, int total_steps) {
  if (!coachmark || !title || !description || step_index < 0 ||
      total_steps <= 0 || step_index >= total_steps) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(coachmark->title, sizeof(coachmark->title), title, _TRUNCATE);
  strncpy_s(coachmark->description, sizeof(coachmark->description), description,
            _TRUNCATE);
#else
  strncpy(coachmark->title, title, sizeof(coachmark->title) - 1);
  coachmark->title[sizeof(coachmark->title) - 1] = '\0';
  strncpy(coachmark->description, description,
          sizeof(coachmark->description) - 1);
  coachmark->description[sizeof(coachmark->description) - 1] = '\0';
#endif

  coachmark->current_step = step_index;
  coachmark->total_steps = total_steps;
  return UI_ERROR_NONE;
}

/** @brief md3_coachmark_start function. */
ui_error_t md3_coachmark_start(struct md3_coachmark *coachmark) {
  if (!coachmark) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  coachmark->is_active = 1;
  return UI_ERROR_NONE;
}

/* ========================================================================= */
