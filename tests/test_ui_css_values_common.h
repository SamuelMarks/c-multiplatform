/**
 * @file test_ui_css_values_common.h
 * @brief Shared declarations and assertion macros for CSS values unit tests.
 */

#ifndef TEST_UI_CSS_VALUES_COMMON_H
#define TEST_UI_CSS_VALUES_COMMON_H

/* clang-format off */
#include "../include/ui_css_values.h"
#include "../src/ui_internal_mem.h"
#include "ui_types.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

extern int g_malloc_fail_countdown;
extern int g_mock_strcpy_fail;

extern struct ui_css_value val;
extern struct ui_css_value_ext *ext_val;
extern ui_error_t rc;

#define EXPECT_EQ(expected, actual)                                            \
  {                                                                            \
    if ((expected) != (actual)) {                                              \
      fprintf(stderr, "%s:%d: EXPECT_EQ failed: %ld != %ld\n", __FILE__,       \
              __LINE__, (long)(ui_intptr)(expected),                           \
              (long)(ui_intptr)(actual));                                      \
      exit(1);                                                                 \
    }                                                                          \
  }

#define float_eq(a, b) (fabs((double)(a) - (double)(b)) < 0.001)

void test_colors_extended(void);
void test_fill_stroke(void);
void test_easing_extended(void);
void test_more_branches(void);
void test_more_branches_2(void);
void test_more_branches_3(void);
void test_more_branches_4(void);
void test_more_branches_5(void);
void test_more_branches_6(void);
void test_coverage_gaps(void);
void test_missing_branches(void);

int test_css_values_animation(void);
int test_css_values_clip_math(void);
int test_css_values_colors_easing(void);
int test_css_values_scalar_calc(void);
int test_css_values_shape_outside(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* TEST_UI_CSS_VALUES_COMMON_H */
