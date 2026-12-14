/**
 * @file ui_form_group.h
 * @brief Keyed hierarchical form group backed by `c-frontend-core`
 * (`cfc/form_group.h`) with aggregated status/validity signals and
 * `c_orm_validate` schema validation.
 */

#ifndef UI_FORM_GROUP_H
#define UI_FORM_GROUP_H

/* clang-format off */
#include "cfc/form_group.h"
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
 * @brief Opaque handle to a form group.
 */
typedef struct ui_form_group ui_form_group_t;

/**
 * @brief Creates a new form group backed by `cfc_form_group_t`.
 *
 * @param arena The arena.
 * @param mode The signal mode.
 * @param out_group The pointer to store the created form group.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_create(struct ui_arena *arena, enum ui_signal_mode mode,
                     ui_form_group_t **out_group);

/**
 * @brief Adds a named node to the form group.
 *
 * @param group The form group.
 * @param name The non-empty unique name of the node.
 * @param node The form node to add.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_add_node(
    ui_form_group_t *group, const char *name, ui_form_node_t node);

/**
 * @brief Removes a named child node from the form group.
 *
 * @param group The form group.
 * @param name The name of the node to remove.
 * @return UI_ERROR_NONE on success, or UI_ERROR_NOT_FOUND.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_remove(ui_form_group_t *group, const char *name);

/**
 * @brief Gets a node from the form group.
 *
 * @param group The form group.
 * @param name The name of the node.
 * @param out_node The pointer to store the retrieved node.
 * @return UI_ERROR_NONE on success, or UI_ERROR_NOT_FOUND.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_get_node(
    ui_form_group_t *group, const char *name, ui_form_node_t *out_node);

/**
 * @brief Adds a leaf control to the form group.
 *
 * @param group The form group.
 * @param name The name of the control.
 * @param control The control to add.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_add_control(
    ui_form_group_t *group, const char *name, ui_form_control_t *control);

/**
 * @brief Gets a leaf control from the form group.
 *
 * @param group The form group.
 * @param name The name of the control.
 * @param out_control The pointer to store the retrieved control.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_get_control(
    ui_form_group_t *group, const char *name, ui_form_control_t **out_control);

/**
 * @brief Retrieves the aggregated status of the form group.
 *
 * @param group The form group.
 * @param out_status The computed status.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_get_status(
    ui_form_group_t *group, enum ui_form_status *out_status);

/**
 * @brief Computes whether the form group is valid (`UI_FORM_STATUS_VALID`).
 *
 * @param group The form group.
 * @param out_valid True if valid.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_is_valid(ui_form_group_t *group, ui_bool_t *out_valid);

/**
 * @brief Flushes pending debounce timers and runs validators across all child
 * nodes in `group`.
 *
 * @param group The form group.
 * @param out_status Optional output receiving aggregated status.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_validate_all(
    ui_form_group_t *group, enum ui_form_status *out_status);

/**
 * @brief Recursively marks all leaf controls inside `group` as touched.
 *
 * @param group The form group.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_mark_all_as_touched(ui_form_group_t *group);

/**
 * @brief Recursively resets all leaf controls inside `group` to their initial
 * values and pristine/untouched state.
 *
 * @param group The form group.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_reset(ui_form_group_t *group);

/**
 * @brief Retrieves `group`'s reactive aggregated status signal (`INT32`).
 *
 * @param group The form group.
 * @param out_signal Output pointer receiving `ui_signal_t *`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_get_status_signal(
    ui_form_group_t *group, ui_signal_t **out_signal);

/**
 * @brief Retrieves `group`'s reactive validity signal (`BOOL`).
 *
 * @param group The form group.
 * @param out_signal Output pointer receiving `ui_signal_t *`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_get_is_valid_signal(
    ui_form_group_t *group, ui_signal_t **out_signal);

#ifndef CFC_NO_ROOM
/**
 * @brief Validates `group` against a `c-orm` table metadata schema
 * (`cfc_form_group_validate_orm_meta` + `c_orm_validate`), populating field
 * errors on any violating controls.
 *
 * @param group Non-NULL form group handle.
 * @param meta Non-NULL `c-orm` table metadata descriptor.
 * @param out_valid Non-NULL output receiving `UI_TRUE` if valid.
 * @return UI_ERROR_NONE on completed check, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_form_group_validate_orm_meta(
    ui_form_group_t *group, const c_orm_table_meta_t *meta,
    ui_bool_t *out_valid);
#endif

/**
 * @brief Retrieves the underlying `cfc_form_group_t *` handle.
 *
 * @param group Non-NULL UI form group.
 * @param out_cfc Non-NULL output receiving `cfc_form_group_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_get_cfc(const ui_form_group_t *group, cfc_form_group_t **out_cfc);

/**
 * @brief Destroys the form group.
 *
 * @param group The form group.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_form_group_destroy(ui_form_group_t *group);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_FORM_GROUP_H */
