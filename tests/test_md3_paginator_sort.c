/**
 * @file test_md3_paginator_sort.c
 * @brief Lifecycle, branch coverage, mock failure, and OOM unit tests for
 * Material 3 Paginator (`md3_paginator`) and Sort Header (`md3_sort_header`).
 */

/* clang-format off */
#include "material3/md3_paginator.h"
#include "material3/md3_sort_header.h"
#include "ui_engine.h"
#include "ui_test_mock_mem.h"
#include "greatest.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_data_hierarchy_mock_fail;
extern int g_malloc_fail_countdown;
#endif

TEST test_md3_paginator_lifecycle_and_navigation(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_paginator *paginator = NULL;
  size_t page = 0;
  size_t total_pages = 0;
  size_t page_size = 0;
  size_t options[3] = {5, 10, 20};
  char label[64];
  ui_error_t rc;

  /* Null checks */
  rc = md3_paginator_create(NULL, &paginator);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(paginator != NULL);

  /* Config */
  rc = md3_paginator_set_config(NULL, 100, 10);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_config(paginator, 100, 10);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_paginator_get_total_pages(NULL, &total_pages);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_total_pages(paginator, &total_pages);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(10, (int)total_pages);

  /* Page navigation */
  rc = md3_paginator_set_current_page(NULL, 2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_current_page(paginator, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_paginator_get_current_page(NULL, &page);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_current_page(paginator, &page);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, (int)page);

  rc = md3_paginator_next(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_next(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, (int)paginator->current_page);

  rc = md3_paginator_prev(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_prev(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, (int)paginator->current_page);

  rc = md3_paginator_first(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, (int)paginator->current_page);

  rc = md3_paginator_last(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(9, (int)paginator->current_page);

  /* Page size & options */
  rc = md3_paginator_set_page_size_options(NULL, options, 3);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_page_size_options(paginator, options, 3);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_paginator_get_page_size(NULL, &page_size);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_page_size(paginator, &page_size);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(10, (int)page_size);

  rc = md3_paginator_set_page_size(NULL, 25);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_page_size(paginator, 25);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(25, (int)paginator->page_size);

  /* Range label */
  rc = md3_paginator_set_current_page(paginator, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_paginator_get_range_label(NULL, label, sizeof(label));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_range_label(paginator, label, sizeof(label));
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(strlen(label) > 0);

  /* Compact and Expressive */
  rc = md3_paginator_set_compact(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_compact(paginator, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, paginator->is_compact);

  rc = md3_paginator_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_expressive(paginator, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, paginator->is_expressive);

  /* Clean up */
  rc = md3_paginator_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_destroy(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_sort_header_lifecycle_and_cycling(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_sort_header *header = NULL;
  enum ui_sort_direction dir;
  float degrees = 0.0f;
  int priority = 0;
  ui_error_t rc;

  /* Null checks */
  rc = md3_sort_header_create(NULL, "name", &header);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_create(dummy_engine, NULL, &header);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_create(dummy_engine, "name", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_sort_header_create(dummy_engine, "name", &header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(header != NULL);
  ASSERT_STR_EQ("name", header->column_id);

  /* Cycle: None -> Ascending -> Descending -> None */
  rc = md3_sort_header_get_direction(header, &dir);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_SORT_NONE, dir);

  rc = md3_sort_header_cycle(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_cycle(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_SORT_ASCENDING, header->direction);

  rc = md3_sort_header_get_arrow_rotation(header, &degrees);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0.0f, degrees);

  rc = md3_sort_header_cycle(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_SORT_DESCENDING, header->direction);

  rc = md3_sort_header_get_arrow_rotation(header, &degrees);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(180.0f, degrees);

  rc = md3_sort_header_cycle(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_SORT_NONE, header->direction);

  rc = md3_sort_header_get_arrow_rotation(header, &degrees);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(-1.0f, degrees);

  /* Bi-state cycle mode */
  rc = md3_sort_header_set_cycle_mode(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_cycle_mode(header, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_sort_header_set_direction(NULL, UI_SORT_DESCENDING);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_direction(header, UI_SORT_DESCENDING);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_sort_header_cycle(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_SORT_ASCENDING, header->direction);

  /* Multi-column priority */
  rc = md3_sort_header_set_priority(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_priority(header, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_sort_header_get_priority(NULL, &priority);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_get_priority(header, &priority);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, priority);

  /* Expressive */
  rc = md3_sort_header_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_expressive(header, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, header->is_expressive);

  /* Clean up */
  rc = md3_sort_header_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_destroy(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_paginator_sort_branches(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_paginator *paginator = NULL;
  struct md3_sort_header *header = NULL;
  char hex_buf[64];
  float f_val = 0.0f;
  size_t s_val = 0;
  int i_val = 0;
  enum ui_sort_direction dir;
  ui_error_t rc;

  /* 2. Paginator */
  rc = md3_paginator_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  paginator->base = NULL;
  rc = md3_paginator_destroy(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_paginator_set_config(NULL, 100, 10);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_config(paginator, 100, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_current_page(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_current_page(NULL, &s_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_current_page(paginator, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_total_pages(NULL, &s_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_total_pages(paginator, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_next(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_prev(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_first(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_last(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_page_size(NULL, 10);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_page_size(paginator, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_page_size(NULL, &s_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_page_size(paginator, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_range_label(NULL, hex_buf, sizeof(hex_buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_range_label(paginator, NULL, sizeof(hex_buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_get_range_label(paginator, hex_buf, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  paginator->total_items = 0;
  rc = md3_paginator_get_range_label(paginator, hex_buf, sizeof(hex_buf));
  ASSERT_EQ(UI_ERROR_NONE, rc);
  paginator->total_items = 25;
  paginator->page_size = 10;
  paginator->current_page = 0;
  rc = md3_paginator_get_range_label(paginator, hex_buf, sizeof(hex_buf));
  ASSERT_EQ(UI_ERROR_NONE, rc);
  paginator->current_page = 2;
  rc = md3_paginator_get_range_label(paginator, hex_buf, sizeof(hex_buf));
  ASSERT_EQ(UI_ERROR_NONE, rc);
  {
    size_t opts[10] = {5, 10, 20, 25, 50, 100, 200, 500, 1000, 2000};
    rc = md3_paginator_set_page_size_options(NULL, opts, 3);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_set_page_size_options(paginator, NULL, 3);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_set_page_size_options(paginator, opts, 0);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_set_page_size_options(paginator, opts, 9);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_set_page_size_options(paginator, opts, 3);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_paginator_set_compact(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_paginator_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Paginator NULL base checks */
  {
    struct ui_pagination_base *saved_pbase = paginator->base;
    paginator->base = NULL;
    rc = md3_paginator_set_config(paginator, 100, 10);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_set_current_page(paginator, 0);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_get_current_page(paginator, &s_val);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_get_total_pages(paginator, &s_val);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_next(paginator);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_prev(paginator);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_first(paginator);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_last(paginator);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_paginator_set_page_size(paginator, 10);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    paginator->base = saved_pbase;
  }

  rc = md3_paginator_destroy(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 3. Sort Header */
  rc = md3_sort_header_create(dummy_engine, NULL, &header);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_create(dummy_engine, "col", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_sort_header_create(dummy_engine, "col", &header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  header->base = NULL;
  rc = md3_sort_header_destroy(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_sort_header_create(dummy_engine, "col", &header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_sort_header_cycle(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_direction(NULL, UI_SORT_ASCENDING);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_direction(header, UI_SORT_ASCENDING);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_sort_header_get_arrow_rotation(header, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0.0f, f_val);
  rc = md3_sort_header_set_direction(header, UI_SORT_DESCENDING);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_sort_header_get_arrow_rotation(header, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(180.0f, f_val);
  rc = md3_sort_header_set_direction(header, UI_SORT_NONE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_sort_header_get_arrow_rotation(header, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(-1.0f, f_val);
  rc = md3_sort_header_get_direction(NULL, &dir);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_get_direction(header, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_cycle_mode(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_set_priority(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_get_priority(NULL, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_get_priority(header, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_get_arrow_rotation(NULL, &f_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_get_arrow_rotation(header, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  {
    struct ui_sort_header_base *saved_hbase = header->base;
    header->base = NULL;
    rc = md3_sort_header_cycle(header);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    header->base = saved_hbase;
  }

  rc = md3_sort_header_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_sort_header_destroy(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

TEST test_md3_paginator_sort_mock_and_oom(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_paginator *paginator = NULL;
  struct md3_sort_header *header = NULL;
  size_t s_val;
  ui_error_t rc;

  /* Mock 6: pagination base create fails */
  g_md3_data_hierarchy_mock_fail = 6;
  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 7: pagination base destroy fails */
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 7;
  rc = md3_paginator_destroy(paginator);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 8: pagination set_config fails */
  g_md3_data_hierarchy_mock_fail = 8;
  rc = md3_paginator_set_config(paginator, 100, 10);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 9: pagination get_current_page fails */
  g_md3_data_hierarchy_mock_fail = 9;
  rc = md3_paginator_get_current_page(paginator, &s_val);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  rc = md3_paginator_set_config(paginator, 100, 10);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 10: pagination set_current_page fails */
  g_md3_data_hierarchy_mock_fail = 10;
  rc = md3_paginator_set_current_page(paginator, 2);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 11: pagination get_total_pages fails */
  g_md3_data_hierarchy_mock_fail = 11;
  rc = md3_paginator_get_total_pages(paginator, &s_val);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 12: pagination next fails */
  g_md3_data_hierarchy_mock_fail = 12;
  rc = md3_paginator_next(paginator);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 13: pagination previous fails */
  g_md3_data_hierarchy_mock_fail = 13;
  rc = md3_paginator_prev(paginator);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 14: pagination first fails */
  g_md3_data_hierarchy_mock_fail = 14;
  rc = md3_paginator_first(paginator);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 15: pagination last fails */
  g_md3_data_hierarchy_mock_fail = 15;
  rc = md3_paginator_last(paginator);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_paginator_destroy(paginator);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 16: sort header base create fails */
  g_md3_data_hierarchy_mock_fail = 16;
  rc = md3_sort_header_create(dummy_engine, "col", &header);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 17: sort header base destroy fails */
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_sort_header_create(dummy_engine, "col", &header);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 17;
  rc = md3_sort_header_destroy(header);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_sort_header_create(dummy_engine, "col", &header);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 18: sort header base toggle fails */
  g_md3_data_hierarchy_mock_fail = 18;
  rc = md3_sort_header_cycle(header);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_sort_header_destroy(header);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_paginator_create(dummy_engine, &paginator);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  g_malloc_fail_countdown = 0;
  rc = md3_sort_header_create(dummy_engine, "col", &header);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif
  PASS();
}

/**
 * @brief Test suite for Material 3 Paginator and Sort Header.
 */
SUITE(suite_md3_paginator_sort) {
  RUN_TEST(test_md3_paginator_lifecycle_and_navigation);
  RUN_TEST(test_md3_sort_header_lifecycle_and_cycling);
  RUN_TEST(test_md3_paginator_sort_branches);
  RUN_TEST(test_md3_paginator_sort_mock_and_oom);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 Paginator and Sort Header unit tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(suite_md3_paginator_sort);
  GREATEST_MAIN_END();
}
