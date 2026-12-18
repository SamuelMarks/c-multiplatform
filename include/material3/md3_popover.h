/**
 * @file md3_popover.h
 * @brief Material 3 Popover component wrapping ui_popover_base.
 */

#ifndef MATERIAL3_MD3_POPOVER_H
#define MATERIAL3_MD3_POPOVER_H

/* clang-format off */
#include "ui_error.h"
#include "ui_popover_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_popover                                                               */
/* ========================================================================= */

/**
 * @struct md3_popover
 * @brief Material 3 Popover wrapping ui_popover_base.
 */
struct md3_popover {
  struct ui_popover_base *base;    /**< base field. */
  struct ui_dom_node *anchor_node; /**< anchor_node field. */
  int is_open;                     /**< is_open field. */
  int elevation_level;             /**< elevation_level field. */
};

/**
 * @brief Creates a Material 3 Popover.
 *
 * @param engine Pointer to ui_engine instance.
 * @param anchor_node Target anchor DOM node.
 * @param out_popover Pointer to receive allocated popover.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_popover_create(struct ui_engine *engine, struct ui_dom_node *anchor_node,
                   struct md3_popover **out_popover);

/**
 * @brief Destroys a Popover instance.
 *
 * @param popover Popover to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_popover_destroy(struct md3_popover *popover);

/**
 * @brief Opens the popover overlay.
 *
 * @param popover Popover instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_popover_open(struct md3_popover *popover);

/**
 * @brief Closes the popover overlay.
 *
 * @param popover Popover instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_popover_close(struct md3_popover *popover);

/**
 * @brief Queries whether the popover is currently open.
 *
 * @param popover Popover instance.
 * @param out_is_open Pointer to receive open status (1 open, 0 closed).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_popover_is_open(const struct md3_popover *popover, int *out_is_open);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_POPOVER_H */
