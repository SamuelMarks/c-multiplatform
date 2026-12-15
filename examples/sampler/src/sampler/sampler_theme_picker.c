/**
 * @file sampler_theme_picker.c
 * @brief Implementation of Theme Picker Modal Bottom Sheet.
 */

/* clang-format off */
#include "sampler/sampler_theme_picker.h"
#include "material3/md3_overlay.h"
#include "material3/md3_selection_controls.h"
#include "material3/md3_action_widgets.h"
#include "ui_bottom_sheet_base.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @struct sampler_theme_picker
 * @brief Theme Picker modal bottom sheet wrapper.
 */
struct sampler_theme_picker {
  struct md3_bottom_sheet *sheet; /**< Underlying Material 3 bottom sheet. */
  struct ui_dom_node *root_node;  /**< Root DOM node owned by bottom sheet. */
};

/**
 * @brief Maps a UI engine error code to a sampler error code.
 *
 * @param u_rc UI engine error code.
 * @param fallback Fallback sampler error code.
 * @return Mapped sampler error code.
 */
static sampler_error_t sampler_from_ui_error(ui_error_t u_rc,
                                             sampler_error_t fallback) {
  if (u_rc == UI_ERROR_NONE) {
    return SAMPLER_SUCCESS;
  }
  return (u_rc == UI_ERROR_OUT_OF_MEMORY) ? SAMPLER_ERROR_OUT_OF_MEMORY
                                          : fallback;
}

/**
 * @brief Creates the Theme Picker Modal Bottom Sheet.
 *
 * @param engine UI engine instance.
 * @param out_picker Pointer receiving the allocated theme picker.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_theme_picker_create(struct ui_engine *engine,
                            struct sampler_theme_picker **out_picker) {
  struct sampler_theme_picker *picker = NULL;
  struct ui_component *comp = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (engine == NULL || out_picker == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  picker = (struct sampler_theme_picker *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct sampler_theme_picker));
  if (picker == NULL) {
    return SAMPLER_ERROR_OUT_OF_MEMORY;
  }
  memset(picker, 0, sizeof(*picker));

  rc = sampler_from_ui_error(
      md3_bottom_sheet_create(engine, MD3_BOTTOM_SHEET_MODAL, &picker->sheet),
      SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  if (picker->sheet != NULL && picker->sheet->base != NULL) {
    rc = sampler_from_ui_error(
        ui_bottom_sheet_base_get_component(picker->sheet->base, &comp),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    if (comp != NULL) {
      picker->root_node = comp->shadow_root;
    }
  }

  *out_picker = picker;
  picker = NULL;

cleanup:
  if (picker != NULL) {
    rc = sampler_error_coalesce_destroy(rc,
                                        sampler_theme_picker_destroy(&picker));
  }
  return rc;
}

/**
 * @brief Retrieves the root DOM node of the theme picker bottom sheet.
 *
 * @param picker Theme picker instance.
 * @param out_root Pointer receiving the root DOM node.
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER.
 */
sampler_error_t
sampler_theme_picker_get_root(const struct sampler_theme_picker *picker,
                              struct ui_dom_node **out_root) {
  if (picker == NULL || out_root == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  *out_root = picker->root_node;
  return SAMPLER_SUCCESS;
}

/**
 * @brief Destroys the theme picker and its underlying Material 3 bottom sheet.
 *
 * @param picker Pointer to theme picker pointer (set to NULL on completion).
 * @return SAMPLER_SUCCESS on success, or the first teardown error code.
 */
sampler_error_t
sampler_theme_picker_destroy(struct sampler_theme_picker **picker) {
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (picker == NULL || *picker == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if ((*picker)->sheet != NULL) {
    rc = sampler_error_coalesce_ui_destroy(
        rc, md3_bottom_sheet_destroy((*picker)->sheet),
        SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }

  C_MULTIPLATFORM_FREE(*picker);
  *picker = NULL;

  return rc;
}
