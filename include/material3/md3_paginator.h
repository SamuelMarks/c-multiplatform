/**
 * @file md3_paginator.h
 * @brief Material 3 & Expressive Paginator component (wrapping
 * ui_pagination_base).
 */

#ifndef MATERIAL3_MD3_PAGINATOR_H
#define MATERIAL3_MD3_PAGINATOR_H

/* clang-format off */
#include "ui_error.h"
#include "ui_pagination_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/**
 * @struct md3_paginator
 * @brief Material 3 Paginator component wrapping ui_pagination_base.
 */
struct md3_paginator {
  struct ui_pagination_base *base; /**< Underlying pagination base widget. */
  size_t total_items;              /**< Total number of data items. */
  size_t page_size;                /**< Items displayed per page. */
  size_t current_page;             /**< Zero-based active page index. */
  size_t page_size_options[8];     /**< Selectable page size presets. */
  size_t page_size_option_count;   /**< Number of active page size presets. */
  int is_compact;                  /**< Non-zero for compact mobile layout. */
  int is_expressive;               /**< Non-zero for Expressive transitions. */
};

/**
 * @brief Creates a Material 3 Paginator.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_paginator Pointer to receive allocated paginator.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_create(
    struct ui_engine *engine, struct md3_paginator **out_paginator);

/**
 * @brief Destroys a Material 3 Paginator.
 *
 * @param paginator Paginator instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_destroy(struct md3_paginator *paginator);

/**
 * @brief Sets total item count and page size for the paginator.
 *
 * @param paginator Paginator instance.
 * @param total_items Total count of items.
 * @param page_size Items per page.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_set_config(
    struct md3_paginator *paginator, size_t total_items, size_t page_size);

/**
 * @brief Sets the active page index (0-based).
 *
 * @param paginator Paginator instance.
 * @param page_index Target page index.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_set_current_page(
    struct md3_paginator *paginator, size_t page_index);

/**
 * @brief Retrieves the active page index (0-based).
 *
 * @param paginator Paginator instance.
 * @param out_page Pointer to receive page index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_get_current_page(
    const struct md3_paginator *paginator, size_t *out_page);

/**
 * @brief Retrieves the calculated total page count.
 *
 * @param paginator Paginator instance.
 * @param out_total_pages Pointer to receive total pages.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_get_total_pages(
    const struct md3_paginator *paginator, size_t *out_total_pages);

/**
 * @brief Navigates to the next page.
 *
 * @param paginator Paginator instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_next(struct md3_paginator *paginator);

/**
 * @brief Navigates to the previous page.
 *
 * @param paginator Paginator instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_prev(struct md3_paginator *paginator);

/**
 * @brief Navigates to the first page (index 0).
 *
 * @param paginator Paginator instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_first(struct md3_paginator *paginator);

/**
 * @brief Navigates to the last page.
 *
 * @param paginator Paginator instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_last(struct md3_paginator *paginator);

/**
 * @brief Configures selectable page size options (e.g. 5, 10, 25, 100).
 *
 * @param paginator Paginator instance.
 * @param options Array of page size integers.
 * @param count Number of options in the array (max 8).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_set_page_size_options(
    struct md3_paginator *paginator, const size_t *options, size_t count);

/**
 * @brief Retrieves the active page size.
 *
 * @param paginator Paginator instance.
 * @param out_page_size Pointer to receive active page size.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_get_page_size(
    const struct md3_paginator *paginator, size_t *out_page_size);

/**
 * @brief Sets the active page size.
 *
 * @param paginator Paginator instance.
 * @param page_size Target page size.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_set_page_size(struct md3_paginator *paginator, size_t page_size);

/**
 * @brief Formats localized item range label display (e.g. "1 - 10 of 100").
 *
 * @param paginator Paginator instance.
 * @param buffer Output char buffer to receive formatted text.
 * @param buffer_size Size of output buffer.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_paginator_get_range_label(
    const struct md3_paginator *paginator, char *buffer, size_t buffer_size);

/**
 * @brief Enables or disables compact mobile presentation mode.
 *
 * @param paginator Paginator instance.
 * @param compact 1 for compact mode, 0 for standard mode.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_set_compact(struct md3_paginator *paginator, int compact);

/**
 * @brief Enables or disables Expressive sliding pill indicator and spring
 * transitions.
 *
 * @param paginator Paginator instance.
 * @param enabled 1 to enable Expressive animations, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_paginator_set_expressive(struct md3_paginator *paginator, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_PAGINATOR_H */
