/**
 * @file ui_form_array.h
 * @brief Dynamic indexed form array backed by `c-frontend-core`
 * (`cfc/form_array.h`).
 */

#ifndef UI_FORM_ARRAY_H
#define UI_FORM_ARRAY_H

/* clang-format off */
#include "cfc/form_array.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_arena.h"
#include "ui_signal.h"
#include "ui_form_control.h"
#include "ui_form_node.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle to a form array.
 */
typedef struct ui_form_array ui_form_array_t;

/**
 * @brief Creates a new form array backed by `cfc_form_array_t`.
 *
 * @param arena The arena to allocate from.
 * @param mode The signal mode.
 * @param out_array The pointer to store the created form array.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_create(struct ui_arena *arena, enum ui_signal_mode mode,
                     ui_form_array_t **out_array);

/**
 * @brief Pushes a node to the end of the form array.
 *
 * @param array The form array.
 * @param node The form node to push.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_push(ui_form_array_t *array, ui_form_node_t node);

/**
 * @brief Inserts a node at the specified index.
 *
 * @param array The form array.
 * @param index The index to insert at (`<= count`).
 * @param node The form node to insert.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_BOUNDS.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_array_insert_at(
    ui_form_array_t *array, size_t index, ui_form_node_t node);

/**
 * @brief Removes a node at the specified index.
 *
 * @param array The form array.
 * @param index The index to remove (`< count`).
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_BOUNDS.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_remove_at(ui_form_array_t *array, size_t index);

/**
 * @brief Clears all nodes from the form array.
 *
 * @param array The form array.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_clear(ui_form_array_t *array);

/**
 * @brief Gets a node from the form array.
 *
 * @param array The form array.
 * @param index The index of the node (`< count`).
 * @param out_node The pointer to store the retrieved node.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_BOUNDS.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_array_get_node(
    ui_form_array_t *array, size_t index, ui_form_node_t *out_node);

/**
 * @brief Retrieves the number of child nodes in the form array.
 *
 * @param array The form array.
 * @param out_count Output receiving child node count.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_count(const ui_form_array_t *array, size_t *out_count);

/**
 * @brief Retrieves the aggregated status of the form array.
 *
 * @param array The form array.
 * @param out_status The computed status.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_array_get_status(
    ui_form_array_t *array, enum ui_form_status *out_status);

/**
 * @brief Flushes pending debounce timers and runs validators across all child
 * nodes in `array`.
 *
 * @param array The form array.
 * @param out_status Optional output receiving aggregated status.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_array_validate_all(
    ui_form_array_t *array, enum ui_form_status *out_status);

/**
 * @brief Recursively marks all leaf controls inside `array` as touched.
 *
 * @param array The form array.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_mark_all_as_touched(ui_form_array_t *array);

/**
 * @brief Recursively resets all leaf controls inside `array` to their initial
 * values and pristine/untouched state.
 *
 * @param array The form array.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_reset(ui_form_array_t *array);

/**
 * @brief Retrieves `array`'s reactive aggregated status signal (`INT32`).
 *
 * @param array The form array.
 * @param out_signal Output pointer receiving `ui_signal_t *`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_array_get_status_signal(
    ui_form_array_t *array, ui_signal_t **out_signal);

/**
 * @brief Retrieves the underlying `cfc_form_array_t *` handle.
 *
 * @param array Non-NULL UI form array.
 * @param out_cfc Non-NULL output receiving `cfc_form_array_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_get_cfc(const ui_form_array_t *array, cfc_form_array_t **out_cfc);

/**
 * @brief Destroys the form array.
 *
 * @param array The form array.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_array_destroy(ui_form_array_t *array);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_FORM_ARRAY_H */
