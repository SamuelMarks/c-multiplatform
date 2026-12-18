/**
 * @file md3_section_index.h
 * @brief Material 3 Alphabetical Section Index scrubber wrapping
 * ui_section_index_base.
 */

#ifndef MATERIAL3_MD3_SECTION_INDEX_H
#define MATERIAL3_MD3_SECTION_INDEX_H

/* clang-format off */
#include "ui_error.h"
#include "ui_section_index_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_section_index                                                         */
/* ========================================================================= */

/**
 * @struct md3_section_index
 * @brief Material 3 Alphabetical Section Jump Index wrapping
 * ui_section_index_base.
 */
struct md3_section_index {
  struct ui_section_index_base *base; /**< base field. */
  int active_section;                 /**< active_section field. */
  int show_magnifier;                 /**< show_magnifier field. */
  int is_rtl;                         /**< is_rtl field. */
  int is_expressive;                  /**< is_expressive field. */
  size_t section_count;               /**< section_count field. */
};

/**
 * @brief Creates a Material 3 Section Index.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_index Pointer to receive allocated section index.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_section_index_create(
    struct ui_engine *engine, struct md3_section_index **out_index);

/**
 * @brief Destroys a Material 3 Section Index.
 *
 * @param index Section index instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_section_index_destroy(struct md3_section_index *index);

/**
 * @brief Sets the list of section labels (e.g. "A", "B", ... "Z").
 *
 * @param index Section index instance.
 * @param sections Array of section string pointers.
 * @param count Number of sections.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_section_index_set_sections(
    struct md3_section_index *index, const char **sections, size_t count);

/**
 * @brief Sets active highlighted section index (-1 to clear).
 *
 * @param index Section index instance.
 * @param active_idx Active index in sections array.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_section_index_set_active_section(
    struct md3_section_index *index, int active_idx);

/**
 * @brief Gets active highlighted section index.
 *
 * @param index Section index instance.
 * @param out_active_idx Pointer to receive active section index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_section_index_get_active_section(
    const struct md3_section_index *index, int *out_active_idx);

/**
 * @brief Configures display of the floating magnifier letter bubble during
 * scrubbing.
 *
 * @param index Section index instance.
 * @param show_magnifier 1 to display magnifier bubble, 0 to hide.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_section_index_set_magnifier(
    struct md3_section_index *index, int show_magnifier);

/**
 * @brief Configures RTL orientation (index moves to leading screen edge).
 *
 * @param index Section index instance.
 * @param is_rtl 1 if layout is RTL, 0 for standard LTR.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_section_index_set_rtl(struct md3_section_index *index, int is_rtl);

/**
 * @brief Enables or disables Expressive elastic letter magnification.
 *
 * @param index Section index instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_section_index_set_expressive(struct md3_section_index *index, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SECTION_INDEX_H */
