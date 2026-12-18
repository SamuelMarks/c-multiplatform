/**
 * @file md3_banner.h
 * @brief Material 3 Banner component wrapping ui_banner_base.
 */

#ifndef MATERIAL3_MD3_BANNER_H
#define MATERIAL3_MD3_BANNER_H

/* clang-format off */
#include "ui_banner_base.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_banner                                                                */
/* ========================================================================= */

/**
 * @struct md3_banner
 * @brief Material 3 Banner wrapping ui_banner_base.
 */
struct md3_banner {
  struct ui_banner_base *base; /**< base field. */
  char message[256];           /**< message[256] field. */
  char action_primary[64];     /**< action_primary[64] field. */
  char action_secondary[64];   /**< action_secondary[64] field. */
  int is_open;                 /**< is_open field. */
  int is_dismissible;          /**< is_dismissible field. */
};

/**
 * @brief Creates a Material 3 Banner.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_banner Pointer to receive allocated banner.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_banner_create(struct ui_engine *engine, struct md3_banner **out_banner);

/**
 * @brief Destroys a Banner instance.
 *
 * @param banner Banner to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_banner_destroy(struct md3_banner *banner);

/**
 * @brief Sets banner supporting text message.
 *
 * @param banner Banner instance.
 * @param text Text message string.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_banner_set_text(struct md3_banner *banner, const char *text);

/**
 * @brief Configures a banner action button (index 0=primary, 1=secondary).
 *
 * @param banner Banner instance.
 * @param action_index 0 for primary action, 1 for secondary action.
 * @param label Action button text label.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_banner_set_action(
    struct md3_banner *banner, int action_index, const char *label);

/**
 * @brief Sets banner open status.
 *
 * @param banner Banner instance.
 * @param is_open 1 to show banner, 0 to dismiss.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_banner_set_open(struct md3_banner *banner, int is_open);

/**
 * @brief Checks if banner is currently visible.
 *
 * @param banner Banner instance.
 * @param out_is_open Pointer to receive 1 if open, 0 if dismissed.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_banner_is_open(const struct md3_banner *banner, int *out_is_open);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_BANNER_H */
