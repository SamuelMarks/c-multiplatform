/**
 * @file test_md3_transfer_list.c
 * @brief Lifecycle, branch coverage, mock failure, and OOM unit tests for
 * Material 3 Transfer List (`md3_transfer_list`).
 */

/* clang-format off */
#include "material3/md3_transfer_list.h"
#include "ui_engine.h"
#include "ui_test_mock_mem.h"
#include "greatest.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_data_hierarchy_mock_fail;
extern int g_malloc_fail_countdown;
#endif

TEST test_md3_transfer_list_lifecycle_and_moves(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_transfer_list *tl = NULL;
  size_t sel_cnt = 0;
  size_t tot_cnt = 0;
  ui_error_t rc;

  /* Null checks */
  rc = md3_transfer_list_create(NULL, &tl);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_transfer_list_create(dummy_engine, &tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tl != NULL);

  /* Add items */
  rc = md3_transfer_list_add_item(NULL, 0, 1, "Item 1", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_add_item(tl, 0, 1, "Item 1", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_add_item(tl, 0, 2, "Item 2", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_add_item(tl, 1, 3, "Item 3", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Counts */
  rc = md3_transfer_list_get_left_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, (int)sel_cnt);
  ASSERT_EQ(2, (int)tot_cnt);

  rc = md3_transfer_list_get_right_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, (int)sel_cnt);
  ASSERT_EQ(1, (int)tot_cnt);

  /* Select and move right */
  rc = md3_transfer_list_set_item_selected(tl, 0, 1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_get_left_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, (int)sel_cnt);

  rc = md3_transfer_list_move_selected_right(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_get_left_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, (int)tot_cnt);
  rc = md3_transfer_list_get_right_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, (int)tot_cnt);

  /* Move all right */
  rc = md3_transfer_list_move_all_right(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_get_left_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, (int)tot_cnt);
  rc = md3_transfer_list_get_right_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, (int)tot_cnt);

  /* Move all left */
  rc = md3_transfer_list_move_all_left(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_get_left_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, (int)tot_cnt);
  rc = md3_transfer_list_get_right_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, (int)tot_cnt);

  /* Move selected left */
  rc = md3_transfer_list_move_all_right(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_set_item_selected(tl, 1, 2, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_move_selected_left(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_get_left_counts(tl, &sel_cnt, &tot_cnt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, (int)tot_cnt);

  /* Filters */
  rc = md3_transfer_list_set_left_filter(tl, "Item");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_set_right_filter(tl, "Item");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Expressive */
  rc = md3_transfer_list_set_expressive(tl, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, tl->is_expressive);

  /* Clean up */
  rc = md3_transfer_list_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_destroy(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_transfer_list_branches(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_transfer_list *tl = NULL;
  size_t s_val = 0;
  size_t s_val2 = 0;
  ui_error_t rc;

  /* 6. Transfer list */
  rc = md3_transfer_list_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_create(dummy_engine, &tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_transfer_list_add_item(NULL, 0, 1, "label", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_add_item(tl, 0, 1, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_transfer_list_add_item(tl, 0, 1, "Left 1", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_add_item(tl, 0, 2, "Left 2", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_add_item(tl, 1, 3, "Right 1", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_add_item(tl, 1, 4, "Right 2", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_transfer_list_set_item_selected(NULL, 0, 1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_set_item_selected(tl, 0, 999, 1);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);
  rc = md3_transfer_list_set_item_selected(tl, 1, 999, 1);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);

  /* Select 2nd item (not head) to test prev != NULL */
  rc = md3_transfer_list_set_item_selected(tl, 0, 1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_move_selected_right(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_transfer_list_set_item_selected(tl, 1, 3, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_move_selected_left(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_transfer_list_move_selected_right(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_move_all_right(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_move_selected_left(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_move_all_left(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_transfer_list_set_left_filter(NULL, "q");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_set_left_filter(tl, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_set_right_filter(NULL, "q");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_set_right_filter(tl, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_transfer_list_get_left_counts(NULL, &s_val, &s_val2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_get_left_counts(tl, NULL, &s_val2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_get_left_counts(tl, &s_val, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_transfer_list_get_right_counts(NULL, &s_val, &s_val2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_get_right_counts(tl, NULL, &s_val2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_transfer_list_get_right_counts(tl, &s_val, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Select right item and test right count with selection */
  rc = md3_transfer_list_set_item_selected(tl, 1, 4, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_transfer_list_get_right_counts(tl, &s_val, &s_val2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, (int)s_val);

  rc = md3_transfer_list_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_transfer_list_destroy(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Transfer list move selected when item is not head */
  {
    struct md3_transfer_list *tl2 = NULL;
    rc = md3_transfer_list_create(dummy_engine, &tl2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_add_item(tl2, 0, 1, "A", NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_add_item(tl2, 0, 2, "B", NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_add_item(tl2, 0, 3, "C", NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    /* Select C (head) and move right */
    rc = md3_transfer_list_set_item_selected(tl2, 0, 3, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_move_selected_right(tl2);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* Select A (not head) and move right */
    rc = md3_transfer_list_set_item_selected(tl2, 0, 1, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_move_selected_right(tl2);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* On right side, add D, E */
    rc = md3_transfer_list_add_item(tl2, 1, 10, "D", NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_add_item(tl2, 1, 11, "E", NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    /* E is head on right */
    rc = md3_transfer_list_set_item_selected(tl2, 1, 11, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_move_selected_left(tl2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    /* D is not head */
    rc = md3_transfer_list_set_item_selected(tl2, 1, 10, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_transfer_list_move_selected_left(tl2);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    rc = md3_transfer_list_destroy(tl2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  PASS();
}

TEST test_md3_transfer_list_mock_and_oom(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_transfer_list *tl = NULL;
  ui_error_t rc;

  /* Mock 21: transfer list base init fails */
  g_md3_data_hierarchy_mock_fail = 21;
  rc = md3_transfer_list_create(dummy_engine, &tl);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  g_malloc_fail_countdown = 0;
  rc = md3_transfer_list_create(dummy_engine, &tl);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  rc = md3_transfer_list_create(dummy_engine, &tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_malloc_fail_countdown = 0;
  rc = md3_transfer_list_add_item(tl, 0, 1, "test", NULL);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
  rc = md3_transfer_list_destroy(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#endif
  PASS();
}

/**
 * @brief Test suite for Material 3 Transfer List.
 */
SUITE(suite_md3_transfer_list) {
  RUN_TEST(test_md3_transfer_list_lifecycle_and_moves);
  RUN_TEST(test_md3_transfer_list_branches);
  RUN_TEST(test_md3_transfer_list_mock_and_oom);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 Transfer List unit tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(suite_md3_transfer_list);
  GREATEST_MAIN_END();
}
