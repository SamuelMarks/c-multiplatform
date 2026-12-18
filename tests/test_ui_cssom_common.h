/**
 * @file test_ui_cssom_common.h
 * @brief Shared declarations and assertion macros for CSSOM unit test modules.
 */

#ifndef TEST_UI_CSSOM_COMMON_H
#define TEST_UI_CSSOM_COMMON_H

/* clang-format off */
#include "../include/ui_cssom.h"
#include "../include/ui_dom_node.h"
#include "../src/ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

extern int g_malloc_fail_countdown;

#ifndef TEST_ASSERT
#define TEST_ASSERT(cond)                                                      \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "Assert failed: %s at %d\n", #cond, __LINE__);           \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)
#endif

struct ui_css_selector *create_mock_selector(enum ui_css_selector_type type,
                                             const char *val);
void test_malformed_selector(void);
void test_cssom_oom(void);
void test_coverage_ui_cssom(void);

int test_cssom_part1_selectors(void);
int test_cssom_part1b_selectors(struct ui_css_stylesheet *sheet);
int test_cssom_part2_rules(void);
int test_cssom_part2b_rules(void);
int test_cssom_part3_declarations(void);
int test_cssom_part3b_declarations(void);
int test_cssom_part4_stylesheets(void);
int test_cssom_part4b_stylesheets(void);
int test_cssom_part5_serialization(void);
int test_cssom_part5b_serialization(void);
int test_cssom_part6_memory(void);
int test_cssom_part6b_memory(void);
int test_cssom_part7_vars(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* TEST_UI_CSSOM_COMMON_H */
