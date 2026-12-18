/**
 * @file md3_stepper.c
 * @brief Implementation of Material 3 Stepper and Step workflow component
 * wrapping ui_stepper_base.
 */

/* clang-format off */
#include "material3/md3_stepper.h"
#include "material3/md3_shell_layout_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_stepper_base_create.
 * @param out Output stepper pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_stepper_base_create(struct ui_stepper_base **out) {
  if (g_md3_shell_layout_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_stepper_base_create(out);
}

/**
 * @brief Mock for ui_stepper_base_set_mode.
 * @param b Stepper pointer.
 * @param m Mode.
 * @return ui_error_t result code.
 */
static ui_error_t mock_stepper_base_set_mode(struct ui_stepper_base *b,
                                             enum ui_stepper_mode m) {
  if (g_md3_shell_layout_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_stepper_base_set_mode(b, m);
}

/**
 * @brief Mock for ui_stepper_base_destroy.
 * @param b Stepper pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_stepper_base_destroy(struct ui_stepper_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 6) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_stepper_base_destroy)(b));
}
/**
 * @brief Mock for ui_stepper_base_add_step.
 * @param b Stepper pointer.
 * @param id Step ID.
 * @param h Header node.
 * @param c Content node.
 * @return ui_error_t result code.
 */
static ui_error_t mock_stepper_base_add_step(struct ui_stepper_base *b,
                                             const char *id,
                                             struct ui_dom_node *h,
                                             struct ui_dom_node *c) {
  if (g_md3_shell_layout_mock_fail == 8) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_stepper_base_add_step(b, id, h, c);
}

/**
 * @brief Mock for ui_stepper_base_set_step_state.
 * @param b Stepper pointer.
 * @param idx Step index.
 * @param s State.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_stepper_base_set_step_state(struct ui_stepper_base *b, int idx,
                                 enum ui_stepper_step_state s) {
  if (g_md3_shell_layout_mock_fail == 9) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_stepper_base_set_step_state(b, idx, s);
}

/**
 * @brief Mock for ui_stepper_base_set_active_index.
 * @param b Stepper pointer.
 * @param idx Active index.
 * @return ui_error_t result code.
 */
static ui_error_t mock_stepper_base_set_active_index(struct ui_stepper_base *b,
                                                     int idx) {
  if (g_md3_shell_layout_mock_fail == 10) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_stepper_base_set_active_index(b, idx);
}

/**
 * @brief Mock for ui_stepper_base_set_validate_hook.
 * @param b Stepper pointer.
 * @param h Hook function.
 * @param ud User data.
 * @return ui_error_t result code.
 */
static ui_error_t mock_stepper_base_set_validate_hook(struct ui_stepper_base *b,
                                                      ui_stepper_validate_t h,
                                                      void *ud) {
  if (g_md3_shell_layout_mock_fail == 11) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_stepper_base_set_validate_hook(b, h, ud);
}
/** @cond */
#undef ui_stepper_base_create
#define ui_stepper_base_create mock_stepper_base_create
#undef ui_stepper_base_set_mode
#define ui_stepper_base_set_mode mock_stepper_base_set_mode
#undef ui_stepper_base_destroy
#define ui_stepper_base_destroy mock_stepper_base_destroy
#undef ui_stepper_base_add_step
#define ui_stepper_base_add_step mock_stepper_base_add_step
#undef ui_stepper_base_set_step_state
#define ui_stepper_base_set_step_state mock_stepper_base_set_step_state
#undef ui_stepper_base_set_active_index
#define ui_stepper_base_set_active_index mock_stepper_base_set_active_index
#undef ui_stepper_base_set_validate_hook
#define ui_stepper_base_set_validate_hook mock_stepper_base_set_validate_hook
#undef ui_dom_node_create
#define ui_dom_node_create md3_shell_mock_dom_node_create
#undef ui_dom_node_destroy
#define ui_dom_node_destroy md3_shell_mock_dom_node_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* Stepper Implementation                                                    */
/* ========================================================================= */

/** @brief md3_stepper_create function. */
ui_error_t md3_stepper_create(struct ui_engine *engine,
                              enum ui_stepper_mode mode,
                              enum md3_stepper_orientation orientation,
                              struct md3_stepper **out_stepper) {
  struct md3_stepper *stp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_stepper ||
      (mode != UI_STEPPER_MODE_LINEAR && mode != UI_STEPPER_MODE_NON_LINEAR) ||
      (orientation != MD3_STEPPER_HORIZONTAL &&
       orientation != MD3_STEPPER_VERTICAL)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  stp =
      (struct md3_stepper *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_stepper));
  if (!stp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(stp, 0, sizeof(struct md3_stepper));
  stp->mode = mode;
  stp->orientation = orientation;
  stp->active_index = 0;
  stp->step_count = 0;

  rc = ui_stepper_base_create(&stp->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_stepper_base_set_mode(stp->base, mode);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_stepper = stp;
  stp = NULL;

cleanup:
  if (stp) {
    md3_stepper_destroy(stp);
  }
  return rc;
}

/** @brief md3_stepper_destroy function. */
ui_error_t md3_stepper_destroy(struct md3_stepper *stepper) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (stepper->base) {
    rc = ui_error_coalesce_destroy(rc, ui_stepper_base_destroy(stepper->base));
  }

  C_MULTIPLATFORM_FREE(stepper);
  return rc;
}

/** @brief md3_stepper_add_step function. */
ui_error_t md3_stepper_add_step(struct md3_stepper *stepper,
                                const char *step_id, const char *title,
                                const char *subtitle) {
  struct md3_step *step = NULL;
  struct ui_dom_node *hdr_node = NULL;
  struct ui_dom_node *cnt_node = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!stepper || !step_id || !title || stepper->step_count >= 32) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &hdr_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &cnt_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_stepper_base_add_step(stepper->base, step_id, hdr_node, cnt_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  hdr_node = NULL;
  cnt_node = NULL;

  step = &stepper->steps[stepper->step_count];
  memset(step, 0, sizeof(struct md3_step));

#if defined(_MSC_VER)
  strncpy_s(step->step_id, sizeof(step->step_id), step_id, _TRUNCATE);
  strncpy_s(step->title, sizeof(step->title), title, _TRUNCATE);
  if (subtitle) {
    strncpy_s(step->subtitle, sizeof(step->subtitle), subtitle, _TRUNCATE);
  }
#else
  strncpy(step->step_id, step_id, sizeof(step->step_id) - 1);
  step->step_id[sizeof(step->step_id) - 1] = '\0';
  strncpy(step->title, title, sizeof(step->title) - 1);
  step->title[sizeof(step->title) - 1] = '\0';
  if (subtitle) {
    strncpy(step->subtitle, subtitle, sizeof(step->subtitle) - 1);
    step->subtitle[sizeof(step->subtitle) - 1] = '\0';
  }
#endif

  step->state = (stepper->step_count == 0) ? UI_STEPPER_STEP_STATE_ACTIVE
                                           : UI_STEPPER_STEP_STATE_DEFAULT;
  step->is_editable = 1;
  stepper->step_count++;

cleanup:
  if (cnt_node) {
    ui_dom_node_destroy(cnt_node);
  }
  if (hdr_node) {
    ui_dom_node_destroy(hdr_node);
  }
  return rc;
}

/** @brief md3_stepper_set_step_state function. */
ui_error_t md3_stepper_set_step_state(struct md3_stepper *stepper,
                                      int step_index,
                                      enum ui_stepper_step_state state) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!stepper || step_index < 0 || (size_t)step_index >= stepper->step_count ||
      (state != UI_STEPPER_STEP_STATE_DEFAULT &&
       state != UI_STEPPER_STEP_STATE_ACTIVE &&
       state != UI_STEPPER_STEP_STATE_COMPLETED &&
       state != UI_STEPPER_STEP_STATE_ERROR)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_stepper_base_set_step_state(stepper->base, step_index, state);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  stepper->steps[step_index].state = state;

  return UI_ERROR_NONE;
}

/** @brief md3_stepper_get_step_state function. */
ui_error_t md3_stepper_get_step_state(const struct md3_stepper *stepper,
                                      int step_index,
                                      enum ui_stepper_step_state *out_state) {
  if (!stepper || !out_state || step_index < 0 ||
      (size_t)step_index >= stepper->step_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_state = stepper->steps[step_index].state;
  return UI_ERROR_NONE;
}

/** @brief md3_stepper_set_active_index function. */
ui_error_t md3_stepper_set_active_index(struct md3_stepper *stepper,
                                        int index) {
  int i = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!stepper || index < 0 || (size_t)index >= stepper->step_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (stepper->mode == UI_STEPPER_MODE_LINEAR &&
      index > stepper->active_index) {
    for (i = stepper->active_index; i < index; i++) {
      if (stepper->validate_hook) {
        int valid = stepper->validate_hook(stepper->base, i,
                                           stepper->validate_user_data);
        if (!valid) {
          stepper->steps[i].state = UI_STEPPER_STEP_STATE_ERROR;
          return UI_ERROR_INVALID_ARGUMENT;
        }
      }
    }
  }

  rc = ui_stepper_base_set_active_index(stepper->base, index);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (stepper->mode == UI_STEPPER_MODE_LINEAR &&
      index > stepper->active_index) {
    for (i = stepper->active_index; i < index; i++) {
      stepper->steps[i].state = UI_STEPPER_STEP_STATE_COMPLETED;
    }
  }

  if (stepper->active_index != index &&
      stepper->steps[stepper->active_index].state ==
          UI_STEPPER_STEP_STATE_ACTIVE) {
    stepper->steps[stepper->active_index].state =
        UI_STEPPER_STEP_STATE_COMPLETED;
  }

  stepper->active_index = index;
  stepper->steps[index].state = UI_STEPPER_STEP_STATE_ACTIVE;

  return UI_ERROR_NONE;
}

/** @brief md3_stepper_get_active_index function. */
ui_error_t md3_stepper_get_active_index(const struct md3_stepper *stepper,
                                        int *out_index) {
  if (!stepper || !out_index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_index = stepper->active_index;
  return UI_ERROR_NONE;
}

/** @brief md3_stepper_next_step function. */
ui_error_t md3_stepper_next_step(struct md3_stepper *stepper) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if ((size_t)(stepper->active_index + 1) >= stepper->step_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return md3_stepper_set_active_index(stepper, stepper->active_index + 1);
}

/** @brief md3_stepper_prev_step function. */
ui_error_t md3_stepper_prev_step(struct md3_stepper *stepper) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (stepper->active_index <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return md3_stepper_set_active_index(stepper, stepper->active_index - 1);
}

/** @brief md3_stepper_set_validate_hook function. */
ui_error_t md3_stepper_set_validate_hook(struct md3_stepper *stepper,
                                         ui_stepper_validate_t hook,
                                         void *user_data) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_stepper_base_set_validate_hook(stepper->base, hook, user_data);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  stepper->validate_hook = hook;
  stepper->validate_user_data = user_data;

  return UI_ERROR_NONE;
}

/** @brief md3_stepper_set_editable function. */
ui_error_t md3_stepper_set_editable(struct md3_stepper *stepper, int step_index,
                                    int editable) {
  if (!stepper || step_index < 0 || (size_t)step_index >= stepper->step_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  stepper->steps[step_index].is_editable = (editable != 0);
  return UI_ERROR_NONE;
}
