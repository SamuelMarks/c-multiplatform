/**
 * @file md3_timeline.h
 * @brief Material 3 Activity Timeline component wrapping ui_timeline_base.
 */

#ifndef MATERIAL3_MD3_TIMELINE_H
#define MATERIAL3_MD3_TIMELINE_H

/* clang-format off */
#include "ui_error.h"
#include "ui_timeline_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_timeline                                                              */
/* ========================================================================= */

/**
 * @enum md3_timeline_orientation
 * @brief Axis layout orientation for timeline tracks.
 */
enum md3_timeline_orientation {
  MD3_TIMELINE_VERTICAL = 0,
  MD3_TIMELINE_HORIZONTAL = 1
};

/**
 * @enum md3_timeline_marker
 * @brief Marker node badge styling on timeline tracks.
 */
enum md3_timeline_marker {
  MD3_MARKER_FILLED = 0,
  MD3_MARKER_OUTLINED = 1,
  MD3_MARKER_ICON = 2,
  MD3_MARKER_AVATAR = 3
};

/**
 * @enum md3_timeline_line_style
 * @brief Connecting line stroke style between timeline nodes.
 */
enum md3_timeline_line_style {
  MD3_LINE_SOLID = 0,
  MD3_LINE_DASHED = 1,
  MD3_LINE_GRADIENT = 2
};

/**
 * @struct md3_timeline_item
 * @brief Individual node record in an md3_timeline.
 */
struct md3_timeline_item {
  char title[64];                          /**< title[64] field. */
  char description[128];                   /**< description[128] field. */
  enum md3_timeline_marker marker;         /**< marker field. */
  enum md3_timeline_line_style line_style; /**< line_style field. */
  int is_expanded;                         /**< is_expanded field. */
};

/**
 * @struct md3_timeline
 * @brief Material 3 Timeline component wrapping ui_timeline_base.
 */
struct md3_timeline {
  struct ui_timeline_base *base;             /**< base field. */
  enum md3_timeline_orientation orientation; /**< orientation field. */
  int is_opposing;                           /**< is_opposing field. */
  int is_expressive;                         /**< is_expressive field. */
  struct md3_timeline_item items[32];        /**< items[32] field. */
  size_t item_count;                         /**< item_count field. */
};

/**
 * @brief Creates a Material 3 Timeline.
 *
 * @param engine Pointer to ui_engine instance.
 * @param orientation Vertical or horizontal track orientation.
 * @param out_timeline Pointer to receive allocated timeline.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_timeline_create(
    struct ui_engine *engine, enum md3_timeline_orientation orientation,
    struct md3_timeline **out_timeline);

/**
 * @brief Destroys a Material 3 Timeline.
 *
 * @param timeline Timeline instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_timeline_destroy(struct md3_timeline *timeline);

/**
 * @brief Adds a node event to the timeline track.
 *
 * @param timeline Timeline instance.
 * @param title Header title of the event.
 * @param description Detailed event body text.
 * @param marker Visual node marker style.
 * @param line_style Connecting track line stroke style.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_timeline_add_node(
    struct md3_timeline *timeline, const char *title, const char *description,
    enum md3_timeline_marker marker, enum md3_timeline_line_style line_style);

/**
 * @brief Configures opposing layout (cards alternating left and right).
 *
 * @param timeline Timeline instance.
 * @param opposing 1 for alternating layout, 0 for aligned layout.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_timeline_set_opposing(struct md3_timeline *timeline, int opposing);

/**
 * @brief Enables or disables Expressive spring node expand animations.
 *
 * @param timeline Timeline instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_timeline_set_expressive(struct md3_timeline *timeline, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_TIMELINE_H */
