/**
 * @file test_ui_form_array.c
 * @brief Unit tests for `ui_form_array` backed by `cfc_form_array_t`
 * (`greatest.h`, child/parent detachment, and OOM coverage).
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "greatest.h"
#include "../src/ui_form_node_internal.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
#endif

TEST test_form_array_operations_and_aggregation(void) {
  struct ui_arena *arena = NULL;
  ui_form_array_t *arr = NULL;
  ui_form_array_t *sub_arr = NULL;
  ui_form_array_t *arr_in_grp = NULL;
  ui_form_array_t *arr_in_arr0 = NULL;
  ui_form_array_t *arr_in_arr1 = NULL;
  ui_form_group_t *pgrp = NULL;
  ui_form_group_t *grp0 = NULL;
  ui_form_group_t *grp1 = NULL;
  ui_form_control_t *ctrls[6];
  ui_form_node_t node;
  ui_form_node_t out_node;
  union ui_signal_payload val;
  enum ui_form_status status = UI_FORM_STATUS_INVALID;
  ui_signal_t *st_sig = NULL;
  cfc_form_array_t *cfc_arr = NULL;
  size_t cnt = 0;
  int i;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(16384, &arena));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));
  ASSERT_EQ(
      UI_ERROR_NONE,
      ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &sub_arr));
  ASSERT_EQ(
      UI_ERROR_NONE,
      ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr_in_grp));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED,
                                 &arr_in_arr0));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED,
                                 &arr_in_arr1));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &pgrp));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &grp0));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &grp1));

  /* Detaching an array child from a parent group */
  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_ARRAY;
  node.node.array = arr_in_grp;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_add_node(pgrp, "arr_child", node));
  ASSERT_EQ(UI_ERROR_NONE,
            _ui_form_array_set_parent(arr_in_grp, pgrp, "arr_child", NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(arr_in_grp));

  memset(&val, 0, sizeof(val));
  for (i = 0; i < 6; ++i) {
    val.int_val = (ui_int32)(i * 10);
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &ctrls[i]));
  }

  for (i = 0; i < 4; ++i) {
    memset(&node, 0, sizeof(node));
    node.type = UI_FORM_NODE_CONTROL;
    node.node.control = ctrls[i];
    ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(arr, node));
  }

  /* Insert at index 1 & bounds check (also triggers capacity 4 -> 8) */
  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_CONTROL;
  node.node.control = ctrls[4];
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, ui_form_array_insert_at(arr, 99, node));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_insert_at(arr, 1, node));

  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_count(arr, &cnt));
  ASSERT_EQ(5u, cnt);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_get_cfc(arr, &cfc_arr));
  ASSERT(cfc_arr != NULL);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_get_node(arr, 1, &out_node));
  ASSERT(out_node.node.control == ctrls[4]);
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, ui_form_array_get_node(arr, 99, &out_node));

  /* Cycle detection */
  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_ARRAY;
  node.node.array = sub_arr;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(arr, node));

  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_ARRAY;
  node.node.array = arr;
  ASSERT_EQ(UI_ERROR_CYCLE, ui_form_array_push(sub_arr, node));

  /* Exercise ui_form_node_same across CONTROL, GROUP, and ARRAY comparisons +
   * non-matching _ui_form_array_detach_child_node + mid-array shift */
  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_GROUP;
  node.node.group = grp0;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(sub_arr, node));
  node.node.group = grp1;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(sub_arr, node));

  node.type = UI_FORM_NODE_ARRAY;
  node.node.array = arr_in_arr0;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(sub_arr, node));
  node.node.array = arr_in_arr1;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(sub_arr, node));

  node.type = UI_FORM_NODE_CONTROL;
  node.node.control = ctrls[5];
  /* Unattached node lookup traverses full sub_arr without match */
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_array_detach_child_node(sub_arr, node));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(sub_arr, node));

  /* Destroy grp1 and arr_in_arr1 while inside sub_arr (mid-array shifts) */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(grp1));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(arr_in_arr1));

  /* Status aggregation: VALID -> PENDING -> INVALID -> reset -> VALID */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_get_status(arr, &status));
  ASSERT_EQ(UI_FORM_STATUS_VALID, status);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_get_status_signal(arr, &st_sig));
  ASSERT(st_sig != NULL);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_debounce_ms(ctrls[0], 250));
  val.int_val = 77;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(ctrls[0], val));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_get_status(arr, &status));
  ASSERT_EQ(UI_FORM_STATUS_PENDING, status);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_error(ctrls[2], "bad item"));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_get_status(arr, &status));
  ASSERT_EQ(UI_FORM_STATUS_INVALID, status);

  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_mark_all_as_touched(arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_reset(arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_validate_all(arr, &status));
  ASSERT_EQ(UI_FORM_STATUS_VALID, status);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_validate_all(arr, NULL));

  /* Remove & clear */
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, ui_form_array_remove_at(arr, 99));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_remove_at(arr, 0));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_clear(arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_count(arr, &cnt));
  ASSERT_EQ(0u, cnt);

  /* Destroy non-empty sub_arr (exercises teardown child unbind loop) &
   * idempotent second destroy */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(sub_arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(sub_arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

TEST test_form_array_null_and_oom(void) {
  struct ui_arena *arena = NULL;
  ui_form_array_t *arr = NULL;
  ui_form_array_t *dead_arr = NULL;
  ui_form_node_t bad_node;
  ui_form_node_t out_node;
  ui_signal_t *sig = NULL;
  cfc_form_array_t *cfc_arr = NULL;
  enum ui_form_status st = UI_FORM_STATUS_VALID;
  size_t cnt = 0;
  union ui_signal_payload val;
#ifdef UI_TEST_MOCK_ALLOC
  ui_form_control_t *ctrl = NULL;
  ui_form_node_t good_node;
  int i;
#endif

  memset(&bad_node, 0, sizeof(bad_node));
  bad_node.type = UI_FORM_NODE_CONTROL;
  bad_node.node.control = NULL;
  memset(&val, 0, sizeof(val));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));
  ASSERT_EQ(
      UI_ERROR_NONE,
      ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &dead_arr));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(dead_arr));

  /* Exhaustive NULL and destroyed-handle checks */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_create(NULL, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_destroy(NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_push(NULL, bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_push(dead_arr, bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_push(arr, bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_insert_at(NULL, 0, bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_insert_at(dead_arr, 0, bad_node));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_remove_at(NULL, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_remove_at(dead_arr, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_clear(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_clear(dead_arr));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_get_node(NULL, 0, &out_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_get_node(arr, 0, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_count(NULL, &cnt));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_count(arr, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_get_status(arr, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_get_status(NULL, &st));
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, _ui_form_array_get_status_internal(
                                        arr, &st, UI_FORM_MAX_DEPTH + 1u));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_validate_all(NULL, &st));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_mark_all_as_touched(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_reset(NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_get_status_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_get_status_signal(arr, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_get_cfc(NULL, &cfc_arr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_array_get_cfc(dead_arr, &cfc_arr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_array_get_cfc(arr, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_array_set_parent(NULL, NULL, NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_array_detach_child_node(NULL, bad_node));
  ASSERT_EQ(UI_ERROR_NONE,
            _ui_form_array_detach_child_node(dead_arr, bad_node));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));

#ifdef UI_TEST_MOCK_ALLOC
  /* OOM on default graph init + every allocation inside ui_form_array_create */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  for (i = 0; i < 25; ++i) {
    ui_error_t rc;
    arena = NULL;
    arr = NULL;
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(24, &arena));

    g_malloc_fail_countdown = i;
    rc = ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_form_array_destroy(arr));
      ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  }

  /* OOM inside ui_form_array_insert_at (nodes realloc &
   * cfc_form_array_insert_at) */
  for (i = 0; i < 10; ++i) {
    ui_error_t rc;
    arena = NULL;
    arr = NULL;
    ctrl = NULL;
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_array_create(
                                 arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));
    memset(&good_node, 0, sizeof(good_node));
    good_node.type = UI_FORM_NODE_CONTROL;
    good_node.node.control = ctrl;

    g_malloc_fail_countdown = i;
    rc = ui_form_array_insert_at(arr, 0, good_node);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  /* OOM inside _ui_form_array_set_parent preserves existing parent_key */
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(1024, &arena));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));
  ASSERT_EQ(UI_ERROR_NONE,
            _ui_form_array_set_parent(arr, NULL, "orig_k", NULL));
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            _ui_form_array_set_parent(arr, NULL, "parent_k", NULL));
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
#endif

  PASS();
}

SUITE(ui_form_array_suite) {
  RUN_TEST(test_form_array_operations_and_aggregation);
  RUN_TEST(test_form_array_null_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_array_suite);
  GREATEST_MAIN_END();
}
