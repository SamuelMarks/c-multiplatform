/**
 * @file md3_media_workspace_internal.h
 * @brief Internal shared fault-injection state for Material 3 media and
 * workspace widgets under UI_TEST_MOCK_ALLOC.
 */

#ifndef MATERIAL3_MD3_MEDIA_WORKSPACE_INTERNAL_H
#define MATERIAL3_MD3_MEDIA_WORKSPACE_INTERNAL_H

/* clang-format off */
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global fault-injection selector for Material 3 media/workspace tests.
 */
extern int g_md3_media_workspace_mock_fail;
#endif /* UI_TEST_MOCK_ALLOC */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_MEDIA_WORKSPACE_INTERNAL_H */
