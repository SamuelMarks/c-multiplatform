/**
 * @file ui_predictive_back.c
 * @brief Predictive-back edge-swipe gesture tracker and M3 / Cupertino
 * transition evaluator backed by c-frontend-core (cfc/predictive_back.h).
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_predictive_back.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_predictive_back
 * @brief Concrete UI predictive-back tracker wrapping cfc_predictive_back_t.
 */
struct ui_predictive_back {
  cfc_predictive_back_t *cfc;        /**< Underlying cfc state machine. */
  cfc_predictive_back_config_t cfg;  /**< Cached configuration parameters. */
  struct ui_signal *progress_signal; /**< Bound reactive FLOAT32 signal. */
  float last_x; /**< Last observed pointer X coordinate (for 0-point END). */
  float last_y; /**< Last observed pointer Y coordinate (for 0-point END). */
};

ui_error_t ui_predictive_back_create(struct ui_predictive_back **out_tracker) {
  struct ui_predictive_back *t = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_tracker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_tracker = NULL;

  t = (struct ui_predictive_back *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_predictive_back));
  if (!t) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(t, 0, sizeof(*t));

  t->cfg.edge_width_px = 40.0f;
  t->cfg.screen_width_px = 1080.0f;
  t->cfg.commit_threshold = 0.35f;
  t->cfg.edge = CFC_SWIPE_EDGE_START;
  t->cfg.is_rtl = CFC_FALSE;

  rc = ui_error_map_cfc(
      cfc_predictive_back_create(&g_ui_cfc_allocator, &t->cfg, &t->cfc));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_tracker = t;
  t = NULL;

cleanup:
  if (t != NULL) {
    C_MULTIPLATFORM_FREE(t);
  }
  return rc;
}

ui_error_t ui_predictive_back_destroy(struct ui_predictive_back *tracker) {
  cfc_predictive_back_t *cfc;

  if (!tracker) {
    return UI_ERROR_NONE;
  }

  cfc = tracker->cfc;
  C_MULTIPLATFORM_FREE(tracker);
  return ui_error_map_cfc(cfc_predictive_back_destroy(&cfc));
}

ui_error_t ui_predictive_back_configure(struct ui_predictive_back *tracker,
                                        int edge_width_px,
                                        int screen_width_px) {
  if (!tracker || edge_width_px < 0 || screen_width_px < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tracker->cfg.edge_width_px = (float)edge_width_px;
  tracker->cfg.screen_width_px = (float)screen_width_px;
  return ui_error_map_cfc(
      cfc_predictive_back_configure(tracker->cfc, &tracker->cfg));
}

ui_error_t ui_predictive_back_set_rtl(struct ui_predictive_back *tracker,
                                      ui_bool_t is_rtl) {
  cfc_bool_e cfc_rtl;

  if (!tracker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rtl = (is_rtl != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  tracker->cfg.is_rtl = cfc_rtl;
  return ui_error_map_cfc(cfc_predictive_back_set_rtl(tracker->cfc, cfc_rtl));
}

ui_error_t ui_predictive_back_bind_progress(struct ui_predictive_back *tracker,
                                            struct ui_signal *progress_signal) {
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!tracker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_signal_get_cfc(progress_signal, &cfc_sig);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  cfc_rc = cfc_predictive_back_bind_progress_signal(tracker->cfc, cfc_sig);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  tracker->progress_signal = progress_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_predictive_back_bind_commit(struct ui_predictive_back *tracker,
                                          struct ui_signal *commit_signal) {
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;

  if (!tracker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_signal_get_cfc(commit_signal, &cfc_sig);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_error_map_cfc(
      cfc_predictive_back_bind_commit_signal(tracker->cfc, cfc_sig));
}

/**
 * @brief Retrieves the underlying `cfc_router_t *` from a validated non-NULL
 * `struct ui_router *`.
 *
 * @param router Non-NULL UI router.
 * @param out_cfc_router Non-NULL output receiving borrowed `cfc_router_t *`.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_pb_router_cfc_destroy(const struct ui_router *router,
                                           cfc_router_t **out_cfc_router) {
  return ui_router_get_cfc(router, out_cfc_router);
}

ui_error_t ui_predictive_back_bind_router(struct ui_predictive_back *tracker,
                                          struct ui_router *router) {
  cfc_router_t *cfc_router = NULL;

  if (!tracker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (router) {
    ui_pb_router_cfc_destroy(router, &cfc_router);
  }

  return ui_error_map_cfc(
      cfc_predictive_back_bind_router(tracker->cfc, cfc_router));
}

ui_error_t ui_predictive_back_process_event(struct ui_predictive_back *tracker,
                                            const struct ui_event *event) {
  if (!tracker || !event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  switch (event->type) {
  case UI_EVENT_TOUCH_START:
    if (event->event_data.touch.num_points > 0) {
      tracker->last_x = (float)event->event_data.touch.points[0].x;
      tracker->last_y = (float)event->event_data.touch.points[0].y;
      return ui_error_map_cfc(cfc_predictive_back_on_pointer_down(
          tracker->cfc, tracker->last_x, tracker->last_y));
    }
    return UI_ERROR_NONE;

  case UI_EVENT_TOUCH_MOVE:
    if (event->event_data.touch.num_points > 0) {
      tracker->last_x = (float)event->event_data.touch.points[0].x;
      tracker->last_y = (float)event->event_data.touch.points[0].y;
      return ui_error_map_cfc(cfc_predictive_back_on_pointer_move(
          tracker->cfc, tracker->last_x, tracker->last_y));
    }
    return UI_ERROR_NONE;

  case UI_EVENT_TOUCH_END: {
    if (event->event_data.touch.num_points > 0) {
      tracker->last_x = (float)event->event_data.touch.points[0].x;
      tracker->last_y = (float)event->event_data.touch.points[0].y;
    }
    return ui_error_map_cfc(cfc_predictive_back_on_pointer_up(
        tracker->cfc, tracker->last_x, tracker->last_y, NULL));
  }

  case UI_EVENT_TOUCH_CANCEL: {
    return ui_error_map_cfc(
        cfc_predictive_back_on_pointer_cancel(tracker->cfc));
  }

  case UI_EVENT_MOUSE_DOWN: {
    if (event->event_data.mouse.button == 0) {
      tracker->last_x = (float)event->event_data.mouse.x;
      tracker->last_y = (float)event->event_data.mouse.y;
      return ui_error_map_cfc(cfc_predictive_back_on_pointer_down(
          tracker->cfc, tracker->last_x, tracker->last_y));
    }
    return UI_ERROR_NONE;
  }

  case UI_EVENT_MOUSE_MOVE: {
    tracker->last_x = (float)event->event_data.mouse.x;
    tracker->last_y = (float)event->event_data.mouse.y;
    return ui_error_map_cfc(cfc_predictive_back_on_pointer_move(
        tracker->cfc, tracker->last_x, tracker->last_y));
  }

  case UI_EVENT_MOUSE_UP: {
    if (event->event_data.mouse.button == 0) {
      tracker->last_x = (float)event->event_data.mouse.x;
      tracker->last_y = (float)event->event_data.mouse.y;
      return ui_error_map_cfc(cfc_predictive_back_on_pointer_up(
          tracker->cfc, tracker->last_x, tracker->last_y, NULL));
    }
    return UI_ERROR_NONE;
  }

  default:
    return UI_ERROR_NONE;
  }
}

ui_error_t
ui_predictive_back_is_active(const struct ui_predictive_back *tracker,
                             ui_bool_t *out_active) {
  cfc_bool_e active = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_active) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc =
      cfc_predictive_back_is_active(tracker ? tracker->cfc : NULL, &active);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_active = (active != CFC_FALSE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

ui_error_t
ui_predictive_back_get_progress(const struct ui_predictive_back *tracker,
                                float *out_progress) {
  if (!tracker || !out_progress) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_predictive_back_get_progress(tracker->cfc, out_progress));
}

/**
 * @brief Computes Material 3 or Cupertino transition transforms from resolved
 * progress and active gesture flags.
 *
 * @param tracker Non-NULL predictive-back tracker.
 * @param style Validated transition curve style.
 * @param progress_ptr Non-NULL pointer to raw fractional progress.
 * @param active Whether a swipe gesture is currently active.
 * @param prog_rc Status returned by `ui_predictive_back_get_progress`.
 * @param out_transition Non-NULL output receiving visual transform parameters.
 * @return `prog_rc` (`UI_ERROR_NONE` on success).
 */
static ui_error_t ui_pb_eval_transition_math(
    const struct ui_predictive_back *tracker,
    enum ui_predictive_back_style style, const float *progress_ptr,
    ui_bool_t active, ui_error_t prog_rc,
    struct ui_predictive_back_transition *out_transition) {
  float progress = *progress_ptr;
  float width;
  float dir;

  if (progress < 0.0f) {
    progress = 0.0f;
  } else if (progress > 1.0f) {
    progress = 1.0f;
  }

  width = (tracker->cfg.screen_width_px > 0.0f) ? tracker->cfg.screen_width_px
                                                : 360.0f;
  dir = (tracker->cfg.is_rtl == CFC_TRUE) ? -1.0f : 1.0f;

  if (style == UI_PREDICTIVE_BACK_STYLE_MATERIAL3) {
    out_transition->foreground_translate_x_px = dir * progress * 0.05f * width;
    out_transition->foreground_scale = 1.0f - (0.10f * progress);
    out_transition->foreground_corner_radius_px = 28.0f * progress;
    out_transition->background_translate_x_px = 0.0f;
    out_transition->scrim_opacity = (active != UI_FALSE || progress > 0.0f)
                                        ? ((1.0f - progress) * 0.35f)
                                        : 0.0f;
  } else {
    out_transition->foreground_translate_x_px = dir * progress * width;
    out_transition->foreground_scale = 1.0f;
    out_transition->foreground_corner_radius_px = 0.0f;
    out_transition->background_translate_x_px =
        -dir * 0.30f * (1.0f - progress) * width;
    out_transition->scrim_opacity = (active != UI_FALSE || progress > 0.0f)
                                        ? ((1.0f - progress) * 0.25f)
                                        : 0.0f;
  }

  return prog_rc;
}

/**
 * @brief Reads fractional progress from a validated non-NULL tracker.
 *
 * @param tracker Non-NULL predictive-back tracker.
 * @param out_progress Non-NULL output receiving raw progress.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_pb_read_progress_destroy(const struct ui_predictive_back *tracker,
                            float *out_progress) {
  return ui_predictive_back_get_progress(tracker, out_progress);
}

ui_error_t ui_predictive_back_compute_transition(
    const struct ui_predictive_back *tracker,
    enum ui_predictive_back_style style,
    struct ui_predictive_back_transition *out_transition) {
  float progress = 0.0f;
  ui_bool_t active = UI_FALSE;
  ui_error_t rc;

  if (!out_transition) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (style != UI_PREDICTIVE_BACK_STYLE_MATERIAL3 &&
      style != UI_PREDICTIVE_BACK_STYLE_CUPERTINO) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_predictive_back_is_active(tracker, &active);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (tracker->progress_signal) {
    union ui_signal_payload val;
    rc = ui_signal_get(tracker->progress_signal, &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    progress = val.float_val;
    return ui_pb_eval_transition_math(tracker, style, &progress, active,
                                      UI_ERROR_NONE, out_transition);
  }

  ui_pb_read_progress_destroy(tracker, &progress);
  return ui_pb_eval_transition_math(tracker, style, &progress, active,
                                    UI_ERROR_NONE, out_transition);
}

ui_error_t ui_predictive_back_get_cfc(const struct ui_predictive_back *tracker,
                                      cfc_predictive_back_t **out_cfc_tracker) {
  if (!tracker || !out_cfc_tracker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_tracker = tracker->cfc;
  return UI_ERROR_NONE;
}
