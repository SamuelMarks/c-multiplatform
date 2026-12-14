/**
 * @file ui_predictive_back.h
 * @brief Edge-swipe predictive-back gesture tracker and Material 3 / Cupertino
 * transition evaluator backed by c-frontend-core (cfc/predictive_back.h).
 */

#ifndef UI_PREDICTIVE_BACK_H
#define UI_PREDICTIVE_BACK_H

/* clang-format off */
#include "cfc/predictive_back.h"
#include "ui_error.h"
#include "ui_event.h"
#include "ui_router.h"
#include "ui_signal.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque structure representing a predictive-back gesture tracker.
 */
struct ui_predictive_back;

/**
 * @enum ui_predictive_back_style
 * @brief Platform design language transition curve applied to swipe progress.
 */
enum ui_predictive_back_style {
  /** @brief Material 3 predictive-back scale, corner radius, and subtle shift.
   */
  UI_PREDICTIVE_BACK_STYLE_MATERIAL3 = 0,
  /** @brief Cupertino (Apple HIG) full edge-slide with 30% backdrop parallax.
   */
  UI_PREDICTIVE_BACK_STYLE_CUPERTINO = 1
};

/**
 * @struct ui_predictive_back_transition
 * @brief Computed visual transform state driven by predictive-back progress
 * [0.0f, 1.0f].
 */
struct ui_predictive_back_transition {
  float foreground_translate_x_px; /**< Active top screen X translation (px). */
  float foreground_scale;          /**< Active top screen uniform scale. */
  float foreground_corner_radius_px; /**< Active top screen corner radius. */
  float background_translate_x_px;   /**< Previous screen parallax X offset. */
  float scrim_opacity; /**< Backdrop scrim opacity in [0.0, 1.0]. */
};

/**
 * @brief Creates a new predictive-back gesture tracker backed by
 * cfc_predictive_back_t.
 *
 * @param out_tracker Pointer to receive the allocated tracker.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT /
 * UI_ERROR_OUT_OF_MEMORY.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_predictive_back_create(struct ui_predictive_back **out_tracker);

/**
 * @brief Destroys a predictive-back gesture tracker.
 *
 * @param tracker The tracker to destroy (NULL is a safe no-op).
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_predictive_back_destroy(struct ui_predictive_back *tracker);

/**
 * @brief Configures the threshold properties for the edge swipe.
 *
 * @param tracker The tracker.
 * @param edge_width_px Maximum distance in pixels from trigger edge to start.
 * @param screen_width_px Total viewport width in pixels for progress.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_configure(
    struct ui_predictive_back *tracker, int edge_width_px, int screen_width_px);

/**
 * @brief Updates right-to-left (RTL) layout direction for start-edge gestures
 * and transition translation signs.
 *
 * @param tracker The tracker.
 * @param is_rtl Non-zero (UI_TRUE) for RTL, 0 (UI_FALSE) for LTR.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_set_rtl(
    struct ui_predictive_back *tracker, ui_bool_t is_rtl);

/**
 * @brief Binds a FLOAT32 reactive signal receiving fractional swipe progress
 * in [0.0f, 1.0f].
 *
 * @param tracker The tracker.
 * @param progress_signal Non-NULL FLOAT32 UI signal to update during a swipe.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_bind_progress(
    struct ui_predictive_back *tracker, struct ui_signal *progress_signal);

/**
 * @brief Binds an INT32 or BOOL reactive signal receiving commit notifications
 * when an edge swipe completes past threshold.
 *
 * @param tracker The tracker.
 * @param commit_signal Non-NULL INT32 or BOOL UI signal to emit on commit.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_bind_commit(
    struct ui_predictive_back *tracker, struct ui_signal *commit_signal);

/**
 * @brief Binds (or unbinds with NULL) a ui_router automatically navigated
 * backward when a predictive-back swipe commits.
 *
 * @param tracker The tracker.
 * @param router Target router (or NULL to unbind).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_bind_router(
    struct ui_predictive_back *tracker, struct ui_router *router);

/**
 * @brief Processes an input event (touch or primary mouse drag) and forwards
 * viewport coordinates into cfc_predictive_back_on_pointer_down/move/up/cancel.
 *
 * @param tracker The tracker.
 * @param event The input event.
 * @return UI_ERROR_NONE on success, or percolated signal/router error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_process_event(
    struct ui_predictive_back *tracker, const struct ui_event *event);

/**
 * @brief Queries whether an edge-swipe gesture is currently active.
 *
 * @param tracker The tracker.
 * @param out_active Non-NULL pointer receiving UI_TRUE or UI_FALSE.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_is_active(
    const struct ui_predictive_back *tracker, ui_bool_t *out_active);

/**
 * @brief Retrieves the current normalized swipe progress in [0.0f, 1.0f].
 *
 * @param tracker The tracker.
 * @param out_progress Non-NULL pointer receiving current progress.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_get_progress(
    const struct ui_predictive_back *tracker, float *out_progress);

/**
 * @brief Evaluates Material 3 or Cupertino swipe-back transition transforms
 * directly from the reactive progress [0.0f, 1.0f] signal (recording a reactive
 * dependency when evaluated inside a ui_computed_t or ui_effect_t).
 *
 * @param tracker Non-NULL predictive-back tracker.
 * @param style Material 3 or Cupertino transition curve style.
 * @param out_transition Non-NULL output receiving visual transform parameters.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_predictive_back_compute_transition(
    const struct ui_predictive_back *tracker,
    enum ui_predictive_back_style style,
    struct ui_predictive_back_transition *out_transition);

/**
 * @brief Retrieves the underlying cfc_predictive_back_t handle.
 *
 * @param tracker Non-NULL tracker.
 * @param out_cfc_tracker Non-NULL output pointer receiving borrowed handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_predictive_back_get_cfc(const struct ui_predictive_back *tracker,
                           cfc_predictive_back_t **out_cfc_tracker);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_PREDICTIVE_BACK_H */
