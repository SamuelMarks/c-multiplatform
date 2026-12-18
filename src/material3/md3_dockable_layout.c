/**
 * @file md3_dockable_layout.c
 * @brief Implementation of Material 3 Desktop Dockable Workspace Layout
 * component wrapping ui_dockable_layout_base.
 */

/* clang-format off */
#include "material3/md3_dockable_layout.h"
#include "material3/md3_media_workspace_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_dockable_layout_base_create.
 * @param out Output layout pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_dockable_layout_base_create(struct ui_dockable_layout_base **out) {
  if (g_md3_media_workspace_mock_fail == 20) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dockable_layout_base_create(out);
}

/**
 * @brief Mock for ui_dockable_layout_base_destroy.
 * @param b Layout pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_dockable_layout_base_destroy(struct ui_dockable_layout_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 21) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc,
                                   (ui_dockable_layout_base_destroy)(b));
}
/** @cond */
#undef ui_dockable_layout_base_create
#define ui_dockable_layout_base_create mock_dockable_layout_base_create
#undef ui_dockable_layout_base_destroy
#define ui_dockable_layout_base_destroy mock_dockable_layout_base_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_dockable_layout                                                       */
/* ========================================================================= */

/** @brief md3_dockable_layout_create function. */
ui_error_t md3_dockable_layout_create(struct ui_engine *engine,
                                      struct md3_dockable_layout **out_layout) {
  struct md3_dockable_layout *dl;
  ui_error_t rc;

  if (engine == NULL || out_layout == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dl = (struct md3_dockable_layout *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_dockable_layout));
  if (dl == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(dl, 0, sizeof(struct md3_dockable_layout));

  rc = ui_dockable_layout_base_create(&dl->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(dl);
    return rc;
  }

  dl->is_expressive = 0;

  *out_layout = dl;
  return UI_ERROR_NONE;
}

/** @brief md3_dockable_layout_destroy function. */
ui_error_t md3_dockable_layout_destroy(struct md3_dockable_layout *layout) {
  ui_error_t rc = UI_ERROR_NONE;

  if (layout == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (layout->base != NULL) {
    rc = ui_error_coalesce_destroy(
        rc, ui_dockable_layout_base_destroy(layout->base));
    layout->base = NULL;
  }

  C_MULTIPLATFORM_FREE(layout);
  return rc;
}

/** @brief md3_dockable_layout_dock_panel function. */
ui_error_t md3_dockable_layout_dock_panel(struct md3_dockable_layout *layout,
                                          int panel_id, int target_panel_id,
                                          enum ui_dock_edge edge) {
  if (layout == NULL || layout->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dockable_layout_base_dock_panel(layout->base, panel_id,
                                            target_panel_id, edge);
}

/** @brief md3_dockable_layout_remove_panel function. */
ui_error_t md3_dockable_layout_remove_panel(struct md3_dockable_layout *layout,
                                            int panel_id) {
  if (layout == NULL || layout->base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dockable_layout_base_remove_panel(layout->base, panel_id);
}

/** @brief md3_dockable_layout_serialize function. */
ui_error_t md3_dockable_layout_serialize(struct md3_dockable_layout *layout,
                                         char *out_buffer, size_t buffer_size) {
  if (layout == NULL || layout->base == NULL || out_buffer == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dockable_layout_base_serialize(layout->base, out_buffer,
                                           buffer_size);
}

/** @brief md3_dockable_layout_set_expressive function. */
ui_error_t
md3_dockable_layout_set_expressive(struct md3_dockable_layout *layout,
                                   int enabled) {
  if (layout == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  layout->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
