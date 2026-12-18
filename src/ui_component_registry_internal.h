/**
 * @file ui_component_registry_internal.h
 * @brief Internal data structures and teardown hooks for the UI component
 * registry.
 */

#ifndef UI_COMPONENT_REGISTRY_INTERNAL_H
#define UI_COMPONENT_REGISTRY_INTERNAL_H

/* clang-format off */
#include "ui_component_registry.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct ui_registry_entry
 * @brief Linked list entry for a registered component type.
 */
struct ui_registry_entry {
  char *type_name;                   /**< Name of the component type */
  struct ui_component_vtable vtable; /**< Vtable operations */
  struct ui_registry_entry *next;    /**< Next entry */
};

/**
 * @struct ui_component_registry
 * @brief Internal registry structure holding registered component types.
 */
struct ui_component_registry {
  struct ui_registry_entry *head; /**< Head of registered entries linked list */
};

/**
 * @brief Releases all tracked built-in button click event adapter allocations.
 * @return UI_ERROR_NONE on completion.
 */
ui_error_t ui_component_registry_clear_btn_adapters_destroy(void);

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for built-in component registry adapters. */
extern int g_component_registry_mock_fail;
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_COMPONENT_REGISTRY_INTERNAL_H */
