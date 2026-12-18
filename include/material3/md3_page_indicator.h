/**
 * @file md3_page_indicator.h
 * @brief Material 3 Page Indicator component wrapping ui_page_control_base.
 */

#ifndef MATERIAL3_MD3_PAGE_INDICATOR_H
#define MATERIAL3_MD3_PAGE_INDICATOR_H

/* clang-format off */
#include "ui_error.h"
#include "ui_page_control_base.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_page_indicator                                                        */
/* ========================================================================= */

/**
 * @struct md3_page_indicator
 * @brief Material 3 Page Indicator wrapping ui_page_control_base.
 */
struct md3_page_indicator {
  struct ui_page_control_base *base; /**< base field. */
  int page_count;                    /**< page_count field. */
  int current_page;                  /**< current_page field. */
  float pill_width;                  /**< pill_width field. */
};

/**
 * @brief Creates a Material 3 Page Indicator.
 *
 * @param engine Pointer to ui_engine instance.
 * @param page_count Total number of pages.
 * @param out_indicator Pointer to receive allocated indicator.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_page_indicator_create(struct ui_engine *engine, int page_count,
                          struct md3_page_indicator **out_indicator);

/**
 * @brief Destroys a Material 3 Page Indicator.
 *
 * @param indicator Page indicator instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_page_indicator_destroy(struct md3_page_indicator *indicator);

/**
 * @brief Sets total page count.
 *
 * @param indicator Page indicator instance.
 * @param page_count Number of pages (positive integer).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_page_indicator_set_page_count(
    struct md3_page_indicator *indicator, int page_count);

/**
 * @brief Sets active page index.
 *
 * @param indicator Page indicator instance.
 * @param current_page Active 0-based page index.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_page_indicator_set_current_page(
    struct md3_page_indicator *indicator, int current_page);

/**
 * @brief Gets active page index.
 *
 * @param indicator Page indicator instance.
 * @param out_page Pointer to receive active page index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_page_indicator_get_current_page(
    const struct md3_page_indicator *indicator, int *out_page);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_PAGE_INDICATOR_H */
