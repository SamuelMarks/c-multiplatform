/**
 * @file md3_data_hierarchy_internal.h
 * @brief Internal shared fault-injection hooks for Material 3 data and
 * hierarchy widgets under UI_TEST_MOCK_ALLOC.
 */

#ifndef MATERIAL3_MD3_DATA_HIERARCHY_INTERNAL_H
#define MATERIAL3_MD3_DATA_HIERARCHY_INTERNAL_H

/* clang-format off */
#include "ui_datagrid_base.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global fault-injection selector for Material 3 data/hierarchy tests.
 */
extern int g_md3_data_hierarchy_mock_fail;

/**
 * @brief Fault-injecting wrapper around ui_datagrid_base_create (fails when
 * g_md3_data_hierarchy_mock_fail == 3).
 *
 * @param out Output datagrid pointer.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when faulted.
 */
ui_error_t md3_mock_datagrid_base_create(struct ui_datagrid_base **out);

/**
 * @brief Fault-injecting wrapper around ui_datagrid_base_destroy (fails when
 * g_md3_data_hierarchy_mock_fail == 4).
 *
 * @param b Datagrid instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when faulted.
 */
ui_error_t md3_mock_datagrid_base_destroy(struct ui_datagrid_base *b);
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_DATA_HIERARCHY_INTERNAL_H */
