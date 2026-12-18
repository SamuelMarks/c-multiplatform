/**
 * @file md3_dockable_layout.h
 * @brief Material 3 Desktop Dockable Workspace Layout component wrapping
 * ui_dockable_layout_base.
 */

#ifndef MATERIAL3_MD3_DOCKABLE_LAYOUT_H
#define MATERIAL3_MD3_DOCKABLE_LAYOUT_H

/* clang-format off */
#include "ui_component.h"
#include "ui_dockable_layout_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_dockable_layout                                                       */
/* ========================================================================= */

/**
 * @struct md3_dockable_layout
 * @brief Material 3 Desktop Dockable Workspace Shell wrapping
 * ui_dockable_layout_base.
 */
struct md3_dockable_layout {
  struct ui_dockable_layout_base *base; /**< base field. */
  int is_expressive;                    /**< is_expressive field. */
};

/**
 * @brief Creates a Material 3 Dockable Layout.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_layout Pointer to receive allocated layout.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_dockable_layout_create(
    struct ui_engine *engine, struct md3_dockable_layout **out_layout);

/**
 * @brief Destroys a Material 3 Dockable Layout.
 *
 * @param layout Layout instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_dockable_layout_destroy(struct md3_dockable_layout *layout);

/**
 * @brief Docks a panel into one of the layout edges or center.
 *
 * @param layout Layout instance.
 * @param panel_id Unique panel identifier.
 * @param target_panel_id Existing panel ID to dock against (or 0 for root).
 * @param edge Target edge (Left, Right, Top, Bottom, Center).
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_dockable_layout_dock_panel(struct md3_dockable_layout *layout, int panel_id,
                               int target_panel_id, enum ui_dock_edge edge);

/**
 * @brief Removes a panel from the dockable layout.
 *
 * @param layout Layout instance.
 * @param panel_id Panel identifier to remove.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_dockable_layout_remove_panel(
    struct md3_dockable_layout *layout, int panel_id);

/**
 * @brief Serializes workspace docking configuration state to string.
 *
 * @param layout Layout instance.
 * @param out_buffer Output buffer to receive serialized text.
 * @param buffer_size Size of output buffer.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_dockable_layout_serialize(
    struct md3_dockable_layout *layout, char *out_buffer, size_t buffer_size);

/**
 * @brief Enables or disables Expressive spring snapping and ghost drop
 * previews.
 *
 * @param layout Layout instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_dockable_layout_set_expressive(
    struct md3_dockable_layout *layout, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_DOCKABLE_LAYOUT_H */
