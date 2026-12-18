/**
 * @file md3_accordion.h
 * @brief Material 3 Accordion and Expansion Panel components wrapping
 * ui_accordion_base and ui_disclosure_base.
 */

#ifndef MATERIAL3_MD3_ACCORDION_H
#define MATERIAL3_MD3_ACCORDION_H

/* clang-format off */
#include "ui_accordion_base.h"
#include "ui_disclosure_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_accordion & md3_expansion_panel                                       */
/* ========================================================================= */

/**
 * @struct md3_expansion_panel
 * @brief Material 3 Expansion Panel component.
 */
struct md3_expansion_panel {
  struct ui_disclosure_base *base; /**< base field. */
  int is_expanded;                 /**< is_expanded field. */
  int is_disabled;                 /**< is_disabled field. */
  char title[128];                 /**< title[128] field. */
  char subtitle[128];              /**< subtitle[128] field. */
  float elevation;                 /**< elevation field. */
};

/**
 * @struct md3_accordion
 * @brief Material 3 Accordion container managing expansion panels.
 */
struct md3_accordion {
  struct ui_accordion_base *base;         /**< base field. */
  int multi_expand;                       /**< multi_expand field. */
  struct md3_expansion_panel *panels[32]; /**< panels[32] field. */
  size_t panel_count;                     /**< panel_count field. */
};

/**
 * @brief Creates a Material 3 Accordion component.
 *
 * @param engine The UI engine context.
 * @param out_accordion Pointer to receive the allocated accordion.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_accordion_create(
    struct ui_engine *engine, struct md3_accordion **out_accordion);

/**
 * @brief Destroys a Material 3 Accordion component.
 *
 * @param accordion The accordion to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_accordion_destroy(struct md3_accordion *accordion);

/**
 * @brief Sets multi-expansion mode on the accordion.
 *
 * @param accordion The accordion.
 * @param multi_expand 1 to allow multiple panels open, 0 for mutex accordion.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_accordion_set_multi_expand(
    struct md3_accordion *accordion, int multi_expand);

/**
 * @brief Creates a Material 3 Expansion Panel.
 *
 * @param engine The UI engine context.
 * @param out_panel Pointer to receive the allocated expansion panel.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_expansion_panel_create(
    struct ui_engine *engine, struct md3_expansion_panel **out_panel);

/**
 * @brief Destroys a Material 3 Expansion Panel.
 *
 * @param panel The expansion panel to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_expansion_panel_destroy(struct md3_expansion_panel *panel);

/**
 * @brief Adds an expansion panel to the accordion.
 *
 * @param accordion The accordion.
 * @param panel The expansion panel to add.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_accordion_add_panel(
    struct md3_accordion *accordion, struct md3_expansion_panel *panel);

/**
 * @brief Sets the expanded state of an expansion panel.
 *
 * @param panel The expansion panel.
 * @param is_expanded 1 to expand, 0 to collapse.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_expansion_panel_set_expanded(
    struct md3_expansion_panel *panel, int is_expanded);

/**
 * @brief Sets the title and subtitle of an expansion panel.
 *
 * @param panel The expansion panel.
 * @param title Title string.
 * @param subtitle Optional subtitle string.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_expansion_panel_set_title(
    struct md3_expansion_panel *panel, const char *title, const char *subtitle);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_ACCORDION_H */
