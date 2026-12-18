/**
 * @file md3_canonical_layout.h
 * @brief Material 3 Adaptive Canonical Layout component wrapping
 * ui_canonical_layout_base.
 */

#ifndef MATERIAL3_MD3_CANONICAL_LAYOUT_H
#define MATERIAL3_MD3_CANONICAL_LAYOUT_H

/* clang-format off */
#include "ui_arena.h"
#include "ui_canonical_layout_base.h"
#include "ui_component.h"
#include "ui_error.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_canonical_layout                                                      */
/* ========================================================================= */

/**
 * @enum md3_canonical_layout_type
 * @brief Material 3 Large-screen Canonical Layout patterns.
 */
enum md3_canonical_layout_type {
  MD3_CANONICAL_LAYOUT_LIST_DETAIL = 0,
  MD3_CANONICAL_LAYOUT_SUPPORTING_PANE = 1,
  MD3_CANONICAL_LAYOUT_FEED = 2
};

/**
 * @struct md3_canonical_layout
 * @brief Material 3 Canonical Layout wrapping ui_canonical_layout_base.
 */
struct md3_canonical_layout {
  struct ui_canonical_layout_base *base; /**< base field. */
  struct ui_arena *arena;                /**< arena field. */
  enum md3_canonical_layout_type type;   /**< type field. */
  enum ui_window_size_class size_class;  /**< size_class field. */
  struct ui_component *body;             /**< body field. */
  struct ui_component *leading_pane;     /**< leading_pane field. */
  struct ui_component *trailing_pane;    /**< trailing_pane field. */
  float split_ratio;                     /**< split_ratio field. */
  int feed_columns;                      /**< feed_columns field. */
};

/**
 * @brief Creates a Material 3 Canonical Layout.
 *
 * @param engine Pointer to ui_engine instance.
 * @param type Canonical layout pattern (List-Detail, Supporting Pane, Feed).
 * @param out_layout Pointer to receive allocated layout.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_canonical_layout_create(
    struct ui_engine *engine, enum md3_canonical_layout_type type,
    struct md3_canonical_layout **out_layout);

/**
 * @brief Destroys a Material 3 Canonical Layout.
 *
 * @param layout Layout instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_canonical_layout_destroy(struct md3_canonical_layout *layout);

/**
 * @brief Updates window size class and recalculates pane distribution.
 *
 * @param layout Layout instance.
 * @param size_class Compact, Medium, or Expanded size class.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_canonical_layout_set_size_class(
    struct md3_canonical_layout *layout, enum ui_window_size_class size_class);

/**
 * @brief Gets current window size class.
 *
 * @param layout Layout instance.
 * @param out_size_class Pointer to receive size class enum.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_canonical_layout_get_size_class(const struct md3_canonical_layout *layout,
                                    enum ui_window_size_class *out_size_class);

/**
 * @brief Sets central body content component.
 *
 * @param layout Layout instance.
 * @param body Component to place in central body.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_canonical_layout_set_body(
    struct md3_canonical_layout *layout, struct ui_component *body);

/**
 * @brief Sets leading pane component (e.g. master list in list-detail).
 *
 * @param layout Layout instance.
 * @param leading Component to place in leading pane.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_canonical_layout_set_leading_pane(
    struct md3_canonical_layout *layout, struct ui_component *leading);

/**
 * @brief Sets trailing pane component (e.g. supporting auxiliary pane).
 *
 * @param layout Layout instance.
 * @param trailing Component to place in trailing pane.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_canonical_layout_set_trailing_pane(
    struct md3_canonical_layout *layout, struct ui_component *trailing);

/**
 * @brief Sets split proportion ratio between panes (e.g. 0.4f for 40/60).
 *
 * @param layout Layout instance.
 * @param ratio Split proportion ratio between 0.1f and 0.9f.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_canonical_layout_set_split_ratio(
    struct md3_canonical_layout *layout, float ratio);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_CANONICAL_LAYOUT_H */
