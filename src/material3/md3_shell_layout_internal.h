/**
 * @file md3_shell_layout_internal.h
 * @brief Internal shared fault-injection hooks for Material 3 shell and layout
 * widgets under UI_TEST_MOCK_ALLOC.
 */

#ifndef MATERIAL3_MD3_SHELL_LAYOUT_INTERNAL_H
#define MATERIAL3_MD3_SHELL_LAYOUT_INTERNAL_H

/* clang-format off */
#include "ui_dom_node.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global fault-injection selector for Material 3 shell/layout tests. */
extern int g_md3_shell_layout_mock_fail;

/**
 * @brief Fault-injecting wrapper around `ui_dom_node_create`.
 * @param[in] t DOM node type.
 * @param[out] out Output DOM node pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_UNKNOWN` when faulted.
 */
ui_error_t md3_shell_mock_dom_node_create(enum ui_dom_node_type t,
                                          struct ui_dom_node **out);

/**
 * @brief Fault-injecting wrapper around `ui_dom_node_destroy`.
 * @param[in] n DOM node pointer to destroy.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_UNKNOWN` when faulted.
 */
ui_error_t md3_shell_mock_dom_node_destroy(struct ui_dom_node *n);
#endif /* UI_TEST_MOCK_ALLOC */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_SHELL_LAYOUT_INTERNAL_H */
