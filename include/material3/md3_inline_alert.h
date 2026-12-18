/**
 * @file md3_inline_alert.h
 * @brief Material 3 Contextual Inline Alert component wrapping ui_alert_base.
 */

#ifndef MATERIAL3_MD3_INLINE_ALERT_H
#define MATERIAL3_MD3_INLINE_ALERT_H

/* clang-format off */
#include "ui_alert_base.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_inline_alert                                                          */
/* ========================================================================= */

/**
 * @enum md3_alert_severity
 * @brief Alert severity levels mapping to Material 3 tonal containers.
 */
enum md3_alert_severity {
  MD3_ALERT_SEVERITY_INFO = 0,    /**< Primary Container */
  MD3_ALERT_SEVERITY_SUCCESS = 1, /**< Secondary Container */
  MD3_ALERT_SEVERITY_WARNING = 2, /**< Tertiary Container */
  MD3_ALERT_SEVERITY_ERROR = 3    /**< Error Container */
};

/**
 * @struct md3_inline_alert
 * @brief Material 3 Contextual Inline Alert wrapping ui_alert_base.
 */
struct md3_inline_alert {
  struct ui_alert_base *base;       /**< base field. */
  enum md3_alert_severity severity; /**< severity field. */
  char title[128];                  /**< title[128] field. */
  char message[256];                /**< message[256] field. */
  int is_dismissible;               /**< is_dismissible field. */
  int is_dismissed;                 /**< is_dismissed field. */
};

/**
 * @brief Creates a Material 3 Inline Alert.
 *
 * @param engine Pointer to ui_engine instance.
 * @param severity Severity level (Info, Success, Warning, Error).
 * @param out_alert Pointer to receive allocated alert.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_inline_alert_create(
    struct ui_engine *engine, enum md3_alert_severity severity,
    struct md3_inline_alert **out_alert);

/**
 * @brief Destroys an Inline Alert instance.
 *
 * @param alert Alert to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_inline_alert_destroy(struct md3_inline_alert *alert);

/**
 * @brief Sets alert title headline.
 *
 * @param alert Alert instance.
 * @param title Title headline string.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_inline_alert_set_title(struct md3_inline_alert *alert, const char *title);

/**
 * @brief Sets alert message description body.
 *
 * @param alert Alert instance.
 * @param message Description message string.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_inline_alert_set_message(
    struct md3_inline_alert *alert, const char *message);

/**
 * @brief Sets whether the alert displays a trailing dismiss button.
 *
 * @param alert Alert instance.
 * @param dismissible 1 if dismissible, 0 otherwise.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_inline_alert_set_dismissible(
    struct md3_inline_alert *alert, int dismissible);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_INLINE_ALERT_H */
