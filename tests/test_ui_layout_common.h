/**
 * @file test_ui_layout_common.h
 * @brief Shared declarations and mock allocator hooks for modular layout engine
 * unit test compilation units.
 */

#ifndef TEST_UI_LAYOUT_COMMON_H
#define TEST_UI_LAYOUT_COMMON_H

/* clang-format off */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/ui_cssom.h"
#include "../include/ui_dom_node.h"
#include "../include/ui_layout.h"
#include "../src/ui_internal_mem.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

extern int g_malloc_fail_countdown;
extern int g_malloc_called;
extern int g_layout_compute_mock_fail;
#ifdef UI_TEST_MOCK_ALLOC
extern int g_layout_compute_countdown_fail;
#endif
extern ui_error_t run_layout_tree_coverage(void);

void test_anonymous_box_cleanup(void);
void test_more_layout_coverage6(void);
void test_more_layout_coverage5(void);
void test_css_parsers2(void);
void test_css_parsers_part1(struct ui_dom_node *root);
void test_css_parsers_part2(struct ui_dom_node *root);
void test_css_parsers_part3(struct ui_dom_node *root);
void test_css_parsers(void);
void test_layout_flex_and_shorthands(void);
void test_null_parsers(void);
void test_border_image(void);
void test_numeric_parsers(void);
void test_more_aspect_ratios(void);
void test_margin_3(void);
void test_lengths(void);
void test_flex_coverage(void);
void test_anonymous_box(void);
void test_display_none(void);
void test_anonymous_box_oom(void);
void test_sanity_check_violation(void);
void test_viewport_edge_cases(void);
void test_sanity_recursive(void);
void test_flex_shrink(void);
void test_flex_grow(void);

void test_extra_coverage(void);
void test_nested_overflow_violation(void);
int test_overflow_violation(void);
void test_extra_coverage_2(void);

void test_more_layout(void);
void test_coverage_layout(void);
void test_bounds(void);
void test_sequences_and_overflow(void);
void test_null_api_calls(void);
void test_percentage_negative(void);
void test_percentage_negative_block(void);

void test_content_negative(void);
void test_flex_grow_shrink(void);
void test_oom_loop(void);
void test_clamp_negative_content(void);
void test_flex_col_justify(void);
void test_all_invalid_properties(void);

int run_ui_layout_suite_main(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* TEST_UI_LAYOUT_COMMON_H */
