/**
 * @file ui_scaffold_base.h
 * @brief Scaffold component providing high-level app layouts (app bars,
 * drawers).
 */

#ifndef UI_SCAFFOLD_BASE_H
#define UI_SCAFFOLD_BASE_H

struct ui_computed;

struct ui_signal;

/* clang-format off */
#include "ui_component.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @struct ui_scaffold_base
 * @brief Represents an unstyled application scaffold/shell.
 */
struct ui_scaffold_base {
  /** @brief The base component. */
  struct ui_component base;
  /** @brief Pointer to the top bar slot node. */
  struct ui_dom_node *slot_top_bar;
  /** @brief Pointer to the bottom bar slot node. */
  struct ui_dom_node *slot_bottom_bar;
  /** @brief Pointer to the side navigation slot node. */
  struct ui_dom_node *slot_side_nav;
  /** @brief Pointer to the main content slot node. */
  struct ui_dom_node *slot_main_content;
  /** @brief The signal controlling the scaffold data. */
  struct ui_signal *data_signal;
};

/**
 * @brief Creates a new base scaffold component.
 *
 * @param out_scaffold Pointer to output the initialized scaffold.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_scaffold_base_create(struct ui_scaffold_base **out_scaffold);

/**
 * @brief Destroys a base scaffold component after detaching borrowed slot child
 * shadow roots.
 *
 * @param scaffold The scaffold component to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_scaffold_base_destroy(struct ui_scaffold_base *scaffold);

/**
 * @brief Sets the top app bar component of the scaffold.
 *
 * @param scaffold The scaffold component.
 * @param top_bar The top bar component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_scaffold_base_set_top_bar(
    struct ui_scaffold_base *scaffold, struct ui_component *top_bar);

/**
 * @brief Sets the main content component of the scaffold.
 *
 * @param scaffold The scaffold component.
 * @param content The main content component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_scaffold_base_set_main_content(
    struct ui_scaffold_base *scaffold, struct ui_component *content);

/**
 * @brief Binds the data property.
 *
 * @param widget The widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_scaffold_base_bind_data(
    struct ui_scaffold_base *widget, struct ui_signal *signal);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_SCAFFOLD_BASE_H */
