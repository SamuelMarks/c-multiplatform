/**
 * @file md3_transfer_list.h
 * @brief Material 3 & Expressive Dual-List Transfer component (wrapping
 * ui_transfer_list_base).
 */

#ifndef MATERIAL3_MD3_TRANSFER_LIST_H
#define MATERIAL3_MD3_TRANSFER_LIST_H

/* clang-format off */
#include "ui_component.h"
#include "ui_error.h"
#include "ui_transfer_list_base.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/**
 * @struct md3_transfer_item
 * @brief Item entry held within an md3_transfer_list.
 */
struct md3_transfer_item {
  int id;                         /**< Unique item identifier. */
  char label[64];                 /**< Null-terminated display label. */
  void *data;                     /**< Opaque user payload pointer. */
  int selected;                   /**< Non-zero when item is selected. */
  struct md3_transfer_item *next; /**< Next item in singly-linked list. */
};

/**
 * @struct md3_transfer_list
 * @brief Material 3 Dual-List Transfer component wrapping
 * ui_transfer_list_base.
 */
struct md3_transfer_list {
  struct ui_transfer_list_base base;    /**< Embedded transfer list base. */
  struct ui_component comp;             /**< Embedded root UI component. */
  struct md3_transfer_item *left_head;  /**< Head of left ("Available") list. */
  struct md3_transfer_item *right_head; /**< Head of right ("Selected") list. */
  char left_filter[64];                 /**< Active filter query for left. */
  char right_filter[64];                /**< Active filter query for right. */
  int is_expressive;                    /**< Non-zero for Expressive springs. */
};

/**
 * @brief Creates a Material 3 Transfer List.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_transfer_list Pointer to receive allocated transfer list.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_transfer_list_create(
    struct ui_engine *engine, struct md3_transfer_list **out_transfer_list);

/**
 * @brief Destroys a Material 3 Transfer List.
 *
 * @param tl Transfer list instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_destroy(struct md3_transfer_list *tl);

/**
 * @brief Adds an item to either the left or right list.
 *
 * @param tl Transfer list instance.
 * @param to_right 1 to add to the right ("Selected") list, 0 to add to the left
 * ("Available") list.
 * @param id Unique item identifier.
 * @param label Text label for item.
 * @param data Opaque user data payload.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_add_item(struct md3_transfer_list *tl, int to_right, int id,
                           const char *label, void *data);

/**
 * @brief Selects or deselects an item in either list.
 *
 * @param tl Transfer list instance.
 * @param is_right 1 if target is in the right list, 0 if in the left list.
 * @param id Unique item identifier.
 * @param selected 1 to select, 0 to deselect.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_transfer_list_set_item_selected(
    struct md3_transfer_list *tl, int is_right, int id, int selected);

/**
 * @brief Transfers all selected items from the left list to the right list.
 *
 * @param tl Transfer list instance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_move_selected_right(struct md3_transfer_list *tl);

/**
 * @brief Transfers all items from the left list to the right list.
 *
 * @param tl Transfer list instance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_move_all_right(struct md3_transfer_list *tl);

/**
 * @brief Transfers all selected items from the right list to the left list.
 *
 * @param tl Transfer list instance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_move_selected_left(struct md3_transfer_list *tl);

/**
 * @brief Transfers all items from the right list to the left list.
 *
 * @param tl Transfer list instance.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_move_all_left(struct md3_transfer_list *tl);

/**
 * @brief Sets filter query string for the left list.
 *
 * @param tl Transfer list instance.
 * @param query Filter string, or empty/NULL to clear.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_transfer_list_set_left_filter(
    struct md3_transfer_list *tl, const char *query);

/**
 * @brief Sets filter query string for the right list.
 *
 * @param tl Transfer list instance.
 * @param query Filter string, or empty/NULL to clear.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_transfer_list_set_right_filter(
    struct md3_transfer_list *tl, const char *query);

/**
 * @brief Retrieves counts of selected and total items in the left list.
 *
 * @param tl Transfer list instance.
 * @param out_selected Pointer to receive selected count.
 * @param out_total Pointer to receive total count.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_get_left_counts(const struct md3_transfer_list *tl,
                                  size_t *out_selected, size_t *out_total);

/**
 * @brief Retrieves counts of selected and total items in the right list.
 *
 * @param tl Transfer list instance.
 * @param out_selected Pointer to receive selected count.
 * @param out_total Pointer to receive total count.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_get_right_counts(const struct md3_transfer_list *tl,
                                   size_t *out_selected, size_t *out_total);

/**
 * @brief Enables or disables Expressive staggered spring animations and pill
 * highlights.
 *
 * @param tl Transfer list instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_transfer_list_set_expressive(struct md3_transfer_list *tl, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_TRANSFER_LIST_H */
