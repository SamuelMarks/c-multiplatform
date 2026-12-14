/**
 * @file ui_form_node_internal.h
 * @brief Internal declarations bridging `ui_form_node_t`, `ui_form_control_t`,
 * `ui_form_group_t`, and `ui_form_array_t` onto `cfc_form_node_t`.
 */

#ifndef UI_FORM_NODE_INTERNAL_H
#define UI_FORM_NODE_INTERNAL_H

/* clang-format off */
#include "cfc/form_array.h"
#include "cfc/form_control.h"
#include "cfc/form_group.h"
#include "ui_form_node.h"
#include "ui_form_control.h"
#include "ui_form_group.h"
#include "ui_form_array.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @def UI_FORM_MAX_DEPTH
 * @brief Maximum recursion depth for form node status queries.
 */
#define UI_FORM_MAX_DEPTH 64

/**
 * @brief Gets the status of a generic `ui_form_node_t` with recursion depth
 * guard.
 *
 * @param node Generic form node.
 * @param out_status Non-NULL output receiving `enum ui_form_status`.
 * @param depth Current 0-based recursion depth.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t _ui_form_node_get_status_internal(ui_form_node_t node,
                                             enum ui_form_status *out_status,
                                             size_t depth);

/**
 * @brief Internal function to get the status of a form group.
 *
 * @param group The form group.
 * @param out_status Pointer to store the status.
 * @param depth The current recursion depth.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t _ui_form_group_get_status_internal(struct ui_form_group *group,
                                              enum ui_form_status *out_status,
                                              size_t depth);

/**
 * @brief Internal function to get the status of a form array.
 *
 * @param array The form array.
 * @param out_status Pointer to store the status.
 * @param depth The current recursion depth.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t _ui_form_array_get_status_internal(struct ui_form_array *array,
                                              enum ui_form_status *out_status,
                                              size_t depth);

/**
 * @brief Converts a `ui_form_node_t` into its underlying `cfc_form_node_t`.
 *
 * @param node Source UI form node.
 * @param out_cfc_node Non-NULL output receiving `cfc_form_node_t`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t _ui_form_node_to_cfc(ui_form_node_t node,
                                cfc_form_node_t *out_cfc_node);

/**
 * @brief Returns whether a `ui_form_control_t` was created as a
 * `CFC_SIGNAL_TYPE_STRING` control.
 *
 * @param control Non-NULL form control.
 * @param out_is_string Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t _ui_form_control_is_string(const ui_form_control_t *control,
                                      ui_bool_t *out_is_string);

/**
 * @brief Sets or clears parent container tracking on a `ui_form_control_t`.
 *
 * @param control Non-NULL control.
 * @param parent_group Optional parent group (or NULL).
 * @param parent_key Optional key in `parent_group` (or NULL).
 * @param parent_array Optional parent array (or NULL).
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
ui_error_t _ui_form_control_set_parent(ui_form_control_t *control,
                                       ui_form_group_t *parent_group,
                                       const char *parent_key,
                                       ui_form_array_t *parent_array);

/**
 * @brief Sets or clears parent container tracking on a `ui_form_group_t`.
 *
 * @param group Non-NULL group.
 * @param parent_group Optional parent group (or NULL).
 * @param parent_key Optional key in `parent_group` (or NULL).
 * @param parent_array Optional parent array (or NULL).
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
ui_error_t _ui_form_group_set_parent(ui_form_group_t *group,
                                     ui_form_group_t *parent_group,
                                     const char *parent_key,
                                     ui_form_array_t *parent_array);

/**
 * @brief Sets or clears parent container tracking on a `ui_form_array_t`.
 *
 * @param array Non-NULL array.
 * @param parent_group Optional parent group (or NULL).
 * @param parent_key Optional key in `parent_group` (or NULL).
 * @param parent_array Optional parent array (or NULL).
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
ui_error_t _ui_form_array_set_parent(ui_form_array_t *array,
                                     ui_form_group_t *parent_group,
                                     const char *parent_key,
                                     ui_form_array_t *parent_array);

/**
 * @brief Records or clears parent container attachment on a `ui_form_node_t` so
 * destroying a child before its parent container cleanly detaches from `cfc`
 * first.
 *
 * @param node Child UI form node.
 * @param parent_group Optional owning `ui_form_group_t *` (or NULL).
 * @param parent_key Optional key in `parent_group` (or NULL).
 * @param parent_array Optional owning `ui_form_array_t *` (or NULL).
 * @return UI_ERROR_NONE on success.
 */
ui_error_t _ui_form_node_bind_parent(ui_form_node_t node,
                                     ui_form_group_t *parent_group,
                                     const char *parent_key,
                                     ui_form_array_t *parent_array);

/**
 * @brief Detaches a specific `ui_form_node_t` child from `array` without
 * destroying the child itself (called when a child is destroyed while still
 * inside `array`).
 *
 * @param array Non-NULL parent UI form array.
 * @param child Child UI form node being destroyed.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t _ui_form_array_detach_child_node(ui_form_array_t *array,
                                            ui_form_node_t child);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_FORM_NODE_INTERNAL_H */
