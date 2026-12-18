/**
 * @file md3_inline_alert.c
 * @brief Implementation of Material 3 Contextual Inline Alert component
 * wrapping ui_alert_base.
 */

/* clang-format off */
#include "material3/md3_inline_alert.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_alert_base_create.
 * @param out Output alert pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_alert_base_create(struct ui_alert_base **out) {
  if (g_md3_overlay_menus_mock_fail == 18) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_alert_base_create(out);
}
/**
 * @brief Mock for ui_alert_base_set_role.
 * @param b Alert pointer.
 * @param r Alert role.
 * @return ui_error_t result code.
 */
static ui_error_t mock_alert_base_set_role(struct ui_alert_base *b,
                                           enum ui_alert_role r) {
  if (g_md3_overlay_menus_mock_fail == 19) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_alert_base_set_role(b, r);
}

/**
 * @brief Mock for ui_alert_base_destroy.
 * @param b Alert pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_alert_base_destroy(struct ui_alert_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 20) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_alert_base_destroy)(b));
}

/**
 * @brief Mock for ui_alert_base_set_dismissible.
 * @param b Alert pointer.
 * @param d Dismissible flag.
 * @return ui_error_t result code.
 */
static ui_error_t mock_alert_base_set_dismissible(struct ui_alert_base *b,
                                                  int d) {
  if (g_md3_overlay_menus_mock_fail == 21) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_alert_base_set_dismissible(b, d);
}
/** @cond */
#undef ui_alert_base_create
#define ui_alert_base_create mock_alert_base_create
#undef ui_alert_base_set_role
#define ui_alert_base_set_role mock_alert_base_set_role
#undef ui_alert_base_destroy
#define ui_alert_base_destroy mock_alert_base_destroy
#undef ui_alert_base_set_dismissible
#define ui_alert_base_set_dismissible mock_alert_base_set_dismissible
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Inline Alert Implementation                                               */
/* ========================================================================= */

/** @brief md3_inline_alert_create function. */
ui_error_t md3_inline_alert_create(struct ui_engine *engine,
                                   enum md3_alert_severity severity,
                                   struct md3_inline_alert **out_alert) {
  struct md3_inline_alert *alt;
  enum ui_alert_role role;
  ui_error_t rc;

  if (!engine || !out_alert || (int)severity < (int)MD3_ALERT_SEVERITY_INFO ||
      severity > MD3_ALERT_SEVERITY_ERROR) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  alt = (struct md3_inline_alert *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_inline_alert));
  if (!alt) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(alt, 0, sizeof(struct md3_inline_alert));
  alt->severity = severity;
  alt->is_dismissible = 1;
  alt->is_dismissed = 0;

  rc = ui_alert_base_create(&alt->base);
  if (rc != UI_ERROR_NONE) {
    md3_inline_alert_destroy(alt);
    return rc;
  }

  role = (severity == MD3_ALERT_SEVERITY_ERROR ||
          severity == MD3_ALERT_SEVERITY_WARNING)
             ? UI_ALERT_ROLE_ALERT
             : UI_ALERT_ROLE_STATUS;
  rc = ui_alert_base_set_role(alt->base, role);
  if (rc != UI_ERROR_NONE) {
    md3_inline_alert_destroy(alt);
    return rc;
  }

  *out_alert = alt;
  return UI_ERROR_NONE;
}

/** @brief md3_inline_alert_destroy function. */
ui_error_t md3_inline_alert_destroy(struct md3_inline_alert *alert) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!alert) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (alert->base) {
    rc = ui_error_coalesce_destroy(rc, ui_alert_base_destroy(alert->base));
  }

  C_MULTIPLATFORM_FREE(alert);
  return rc;
}

/** @brief md3_inline_alert_set_title function. */
ui_error_t md3_inline_alert_set_title(struct md3_inline_alert *alert,
                                      const char *title) {
  if (!alert || !title) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(alert->title, sizeof(alert->title), title, _TRUNCATE);
#else
  strncpy(alert->title, title, sizeof(alert->title) - 1);
  alert->title[sizeof(alert->title) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_inline_alert_set_message function. */
ui_error_t md3_inline_alert_set_message(struct md3_inline_alert *alert,
                                        const char *message) {
  if (!alert || !message) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(alert->message, sizeof(alert->message), message, _TRUNCATE);
#else
  strncpy(alert->message, message, sizeof(alert->message) - 1);
  alert->message[sizeof(alert->message) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_inline_alert_set_dismissible function. */
ui_error_t md3_inline_alert_set_dismissible(struct md3_inline_alert *alert,
                                            int dismissible) {
  int normalized = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!alert) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  normalized = (dismissible != 0);
  rc = ui_alert_base_set_dismissible(alert->base, normalized);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  alert->is_dismissible = normalized;

  return UI_ERROR_NONE;
}

/* ========================================================================= */
