/**
 * @file md3_sort_header.h
 * @brief Material 3 & Expressive Sort Header component (wrapping
 * ui_sort_header_base).
 */

#ifndef MATERIAL3_MD3_SORT_HEADER_H
#define MATERIAL3_MD3_SORT_HEADER_H

/* clang-format off */
#include "ui_error.h"
#include "ui_sort_header_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/**
 * @struct md3_sort_header
 * @brief Material 3 Sort Header component wrapping ui_sort_header_base.
 */
struct md3_sort_header {
  struct ui_sort_header_base *base; /**< Underlying sort header base. */
  char column_id[64];               /**< Null-terminated column identifier. */
  enum ui_sort_direction direction; /**< Active sort direction. */
  int allow_none;                   /**< Non-zero for tri-state cycling. */
  int priority;                     /**< Multi-column sort priority (0=none). */
  int is_expressive;                /**< Non-zero for Expressive flip spring. */
};

/**
 * @brief Creates a Material 3 Sort Header for a column.
 *
 * @param engine Pointer to ui_engine instance.
 * @param column_id Identifier string for the column.
 * @param out_header Pointer to receive allocated sort header.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_create(struct ui_engine *engine, const char *column_id,
                       struct md3_sort_header **out_header);

/**
 * @brief Destroys a Material 3 Sort Header.
 *
 * @param header Sort header instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_destroy(struct md3_sort_header *header);

/**
 * @brief Cycles through sort directions: None -> Ascending -> Descending ->
 * None.
 *
 * @param header Sort header instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_cycle(struct md3_sort_header *header);

/**
 * @brief Sets an explicit sort direction.
 *
 * @param header Sort header instance.
 * @param direction Target sort direction (None, Ascending, Descending).
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_sort_header_set_direction(
    struct md3_sort_header *header, enum ui_sort_direction direction);

/**
 * @brief Gets current sort direction.
 *
 * @param header Sort header instance.
 * @param out_direction Pointer to receive sort direction.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_get_direction(const struct md3_sort_header *header,
                              enum ui_sort_direction *out_direction);

/**
 * @brief Configures whether sort cycling includes the NONE (unsorted) state.
 *
 * @param header Sort header instance.
 * @param allow_none 1 for tri-state (None->Asc->Desc->None), 0 for bi-state
 * (Asc<->Desc).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_set_cycle_mode(struct md3_sort_header *header, int allow_none);

/**
 * @brief Computes arrow rotation angle in degrees (0 for ascending, 180 for
 * descending, -1 for none).
 *
 * @param header Sort header instance.
 * @param out_degrees Pointer to receive angle in degrees.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_sort_header_get_arrow_rotation(
    const struct md3_sort_header *header, float *out_degrees);

/**
 * @brief Sets multi-column sort priority badge (e.g. 1, 2). 0 clears priority.
 *
 * @param header Sort header instance.
 * @param priority Ranking index (1-based, or 0 for none).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_set_priority(struct md3_sort_header *header, int priority);

/**
 * @brief Gets multi-column sort priority badge.
 *
 * @param header Sort header instance.
 * @param out_priority Pointer to receive priority ranking.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_sort_header_get_priority(
    const struct md3_sort_header *header, int *out_priority);

/**
 * @brief Enables or disables Expressive spring flip animation on direction
 * inversion.
 *
 * @param header Sort header instance.
 * @param enabled 1 to enable Expressive physics, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_sort_header_set_expressive(struct md3_sort_header *header, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SORT_HEADER_H */
