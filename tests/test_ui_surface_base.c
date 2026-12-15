/**
 * @file test_ui_surface_base.c
 * @brief Unit tests for ui_surface_base.
 */
/* clang-format off */
#include "ui_surface_base.h"
#include "ui_error.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
/* clang-format on */

extern int g_surface_mock_fail;
extern int g_malloc_fail_countdown;

/** @brief Asserts expression returns UI_ERROR_NONE. */
#define ASSERT_SUCCESS(expr)                                                   \
  do {                                                                         \
    ui_error_t err = (expr);                                                   \
    if (err != UI_ERROR_NONE) {                                                \
      printf("Failed at line %d: %d\n", __LINE__, err);                        \
      return 1;                                                                \
    }                                                                          \
  } while (0)

/** @brief Asserts expression returns expected ui_error_t. */
#define ASSERT_EQ(expr, expected)                                              \
  do {                                                                         \
    ui_error_t err = (expr);                                                   \
    if (err != (expected)) {                                                   \
      printf("Failed at line %d: expected %d, got %d\n", __LINE__, (expected), \
             err);                                                             \
      return 1;                                                                \
    }                                                                          \
  } while (0)

/**
 * @brief Runs normal lifecycle, elevation, and signal binding tests.
 *
 * @return 0 on success, 1 on failure.
 */
static int run_normal_tests(void) {
  struct ui_surface_base *surface = NULL;

  ASSERT_EQ(ui_surface_base_create(NULL), UI_ERROR_INVALID_ARGUMENT);
  ASSERT_EQ(ui_surface_base_destroy(NULL), UI_ERROR_INVALID_ARGUMENT);
  ASSERT_EQ(ui_surface_base_set_elevation(NULL, UI_ELEVATION_LEVEL_1),
            UI_ERROR_INVALID_ARGUMENT);
  ASSERT_EQ(ui_surface_base_bind_data(NULL, NULL), UI_ERROR_INVALID_ARGUMENT);

  ASSERT_SUCCESS(ui_surface_base_create(&surface));
  if (!surface) {
    return 1;
  }

  ASSERT_SUCCESS(ui_surface_base_set_elevation(surface, UI_ELEVATION_LEVEL_3));
  ASSERT_SUCCESS(ui_surface_base_bind_data(surface, NULL));
  ASSERT_SUCCESS(ui_surface_base_destroy(surface));

  return 0;
}

/**
 * @brief Runs OOM and mock destructor failure tests.
 *
 * @return 0 on success, 1 on failure.
 */
static int run_oom_tests(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_surface_base *surface = NULL;
  int i = 0;

  for (i = 0; i < 8; i++) {
    ui_error_t rc = UI_ERROR_NONE;
    g_malloc_fail_countdown = i;
    rc = ui_surface_base_create(&surface);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_SUCCESS(ui_surface_base_destroy(surface));
      surface = NULL;
    }
  }

  g_surface_mock_fail = 1;
  g_malloc_fail_countdown = 1;
  ASSERT_EQ(ui_surface_base_create(&surface), UI_ERROR_OUT_OF_MEMORY);
  g_surface_mock_fail = 0;
  g_malloc_fail_countdown = -1;

  g_surface_mock_fail = 2;
  g_malloc_fail_countdown = 3;
  ASSERT_EQ(ui_surface_base_create(&surface), UI_ERROR_OUT_OF_MEMORY);
  g_surface_mock_fail = 0;
  g_malloc_fail_countdown = -1;

  ASSERT_SUCCESS(ui_surface_base_create(&surface));
  g_surface_mock_fail = 1;
  ASSERT_EQ(ui_surface_base_destroy(surface), UI_ERROR_UNKNOWN);
  g_surface_mock_fail = 0;
  surface = NULL;

  ASSERT_SUCCESS(ui_surface_base_create(&surface));
  g_surface_mock_fail = 2;
  ASSERT_EQ(ui_surface_base_destroy(surface), UI_ERROR_UNKNOWN);
  g_surface_mock_fail = 0;
  surface = NULL;
#endif
  return 0;
}

/**
 * @brief Entry point for ui_surface_base unit tests.
 *
 * @return 0 on success, 1 on failure.
 */
int main(void) {
  if (run_normal_tests() != 0) {
    return 1;
  }
  if (run_oom_tests() != 0) {
    return 1;
  }
  printf("All ui_surface_base tests passed.\n");
  return 0;
}
