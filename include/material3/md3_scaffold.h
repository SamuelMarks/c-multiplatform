/**
 * @file md3_scaffold.h
 * @brief Material 3 App Shell Scaffold component wrapping ui_scaffold_base.
 */

#ifndef MATERIAL3_MD3_SCAFFOLD_H
#define MATERIAL3_MD3_SCAFFOLD_H

/* clang-format off */
#include "ui_component.h"
#include "ui_error.h"
#include "ui_scaffold_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_scaffold                                                              */
/* ========================================================================= */

/**
 * @struct md3_scaffold
 * @brief Material 3 Application Scaffold wrapping ui_scaffold_base.
 */
struct md3_scaffold {
  struct ui_scaffold_base *base;     /**< base field. */
  struct ui_component *top_bar;      /**< top_bar field. */
  struct ui_component *bottom_bar;   /**< bottom_bar field. */
  struct ui_component *side_nav;     /**< side_nav field. */
  struct ui_component *main_content; /**< main_content field. */
  struct ui_component *fab;          /**< fab field. */
  int fab_cradle_docked;             /**< fab_cradle_docked field. */
  float safe_area_top;               /**< safe_area_top field. */
  float safe_area_bottom;            /**< safe_area_bottom field. */
  float safe_area_left;              /**< safe_area_left field. */
  float safe_area_right;             /**< safe_area_right field. */
  float scroll_offset_y;             /**< scroll_offset_y field. */
  float top_bar_elevation;           /**< top_bar_elevation field. */
  float bottom_bar_elevation;        /**< bottom_bar_elevation field. */
};

/**
 * @brief Creates a Material 3 Application Scaffold.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_scaffold Pointer to receive allocated scaffold.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_scaffold_create(
    struct ui_engine *engine, struct md3_scaffold **out_scaffold);

/**
 * @brief Destroys a Material 3 Scaffold.
 *
 * @param scaffold Scaffold instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_scaffold_destroy(struct md3_scaffold *scaffold);

/**
 * @brief Sets top app bar component slot.
 *
 * @param scaffold Scaffold instance.
 * @param top_bar Top bar component.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_scaffold_set_top_bar(
    struct md3_scaffold *scaffold, struct ui_component *top_bar);

/**
 * @brief Sets bottom bar component slot.
 *
 * @param scaffold Scaffold instance.
 * @param bottom_bar Bottom bar component.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_scaffold_set_bottom_bar(
    struct md3_scaffold *scaffold, struct ui_component *bottom_bar);

/**
 * @brief Sets side navigation component slot.
 *
 * @param scaffold Scaffold instance.
 * @param side_nav Side navigation component.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_scaffold_set_side_nav(
    struct md3_scaffold *scaffold, struct ui_component *side_nav);

/**
 * @brief Sets main scrollable content component slot.
 *
 * @param scaffold Scaffold instance.
 * @param content Main content component.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_scaffold_set_main_content(
    struct md3_scaffold *scaffold, struct ui_component *content);

/**
 * @brief Sets floating action button component and cradle docking.
 *
 * @param scaffold Scaffold instance.
 * @param fab FAB component.
 * @param cradle_docked 1 to dock into bottom app bar cradle, 0 for floating.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_scaffold_set_fab(
    struct md3_scaffold *scaffold, struct ui_component *fab, int cradle_docked);

/**
 * @brief Sets display safe area insets.
 *
 * @param scaffold Scaffold instance.
 * @param top Top safe area padding in dp.
 * @param bottom Bottom safe area padding in dp.
 * @param left Left safe area padding in dp.
 * @param right Right safe area padding in dp.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_scaffold_set_safe_area(struct md3_scaffold *scaffold, float top,
                           float bottom, float left, float right);

/**
 * @brief Coordinates scroll offset elevation for app bars.
 *
 * @param scaffold Scaffold instance.
 * @param scroll_offset_y Current vertical scroll position in dp.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_scaffold_on_scroll(struct md3_scaffold *scaffold, float scroll_offset_y);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SCAFFOLD_H */
