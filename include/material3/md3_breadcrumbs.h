/**
 * @file md3_breadcrumbs.h
 * @brief Material 3 Breadcrumbs Navigation component wrapping
 * ui_breadcrumbs_base.
 */

#ifndef MATERIAL3_MD3_BREADCRUMBS_H
#define MATERIAL3_MD3_BREADCRUMBS_H

/* clang-format off */
#include "ui_breadcrumbs_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_breadcrumbs                                                           */
/* ========================================================================= */

/**
 * @struct md3_breadcrumb_item
 * @brief Breadcrumb link destination item.
 */
struct md3_breadcrumb_item {
  char label[64]; /**< label[64] field. */
  char href[128]; /**< href[128] field. */
};

/**
 * @struct md3_breadcrumbs
 * @brief Material 3 Breadcrumbs trail wrapping ui_breadcrumbs_base.
 */
struct md3_breadcrumbs {
  struct ui_breadcrumbs_base *base;     /**< base field. */
  struct md3_breadcrumb_item items[32]; /**< items[32] field. */
  size_t item_count;                    /**< item_count field. */
  size_t max_items;                     /**< max_items field. */
  char separator[16];                   /**< separator[16] field. */
  size_t active_index;                  /**< active_index field. */
};

/**
 * @brief Creates a Material 3 Breadcrumbs navigation component.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_breadcrumbs Pointer to receive allocated breadcrumbs.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_breadcrumbs_create(
    struct ui_engine *engine, struct md3_breadcrumbs **out_breadcrumbs);

/**
 * @brief Destroys a Material 3 Breadcrumbs instance.
 *
 * @param breadcrumbs Breadcrumbs instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_breadcrumbs_destroy(struct md3_breadcrumbs *breadcrumbs);

/**
 * @brief Appends a path item to the breadcrumbs trail.
 *
 * @param breadcrumbs Breadcrumbs instance.
 * @param label Text display label.
 * @param href Destination URL or route path.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_breadcrumbs_add_item(
    struct md3_breadcrumbs *breadcrumbs, const char *label, const char *href);

/**
 * @brief Sets custom separator glyph (e.g. ">", "/", "•").
 *
 * @param breadcrumbs Breadcrumbs instance.
 * @param separator Separator glyph string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_breadcrumbs_set_separator(
    struct md3_breadcrumbs *breadcrumbs, const char *separator);

/**
 * @brief Sets maximum visible items before middle truncation collapses.
 *
 * @param breadcrumbs Breadcrumbs instance.
 * @param max_items Maximum items limit (minimum 2).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_breadcrumbs_set_max_items(
    struct md3_breadcrumbs *breadcrumbs, size_t max_items);

/**
 * @brief Simulates clicking a breadcrumb item by index.
 *
 * @param breadcrumbs Breadcrumbs instance.
 * @param index 0-based index of item clicked.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_breadcrumbs_simulate_click(
    struct md3_breadcrumbs *breadcrumbs, size_t index);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_BREADCRUMBS_H */
