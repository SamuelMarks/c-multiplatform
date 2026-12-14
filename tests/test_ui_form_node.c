/**
 * @file test_ui_form_node.c
 * @brief Unit tests for `ui_form_node` internal status and `cfc_form_node_t`
 * conversion utilities (`greatest.h`).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../src/ui_form_node_internal.h"
/* clang-format on */

TEST test_form_node_status_and_bounds(void) {
  struct ui_arena *arena = NULL;
  ui_form_control_t *ctrl = NULL;
  ui_form_group_t *grp = NULL;
  ui_form_array_t *arr = NULL;
  ui_form_node_t node;
  cfc_form_node_t cfc_node;
  union ui_signal_payload val;
  enum ui_form_status status = UI_FORM_STATUS_INVALID;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
  memset(&val, 0, sizeof(val));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &grp));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));

  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_CONTROL;
  node.node.control = ctrl;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, _ui_form_node_to_cfc(node, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_node_get_status_internal(node, NULL, 0));
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, _ui_form_node_get_status_internal(
                                        node, &status, UI_FORM_MAX_DEPTH + 1u));
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_get_status_internal(node, &status, 0));
  ASSERT_EQ(UI_FORM_STATUS_VALID, status);
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_to_cfc(node, &cfc_node));
  ASSERT_EQ(CFC_FORM_NODE_CONTROL, cfc_node.type);
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_bind_parent(node, NULL, NULL, NULL));

  node.node.control = NULL;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_node_get_status_internal(node, &status, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, _ui_form_node_to_cfc(node, &cfc_node));

  node.type = UI_FORM_NODE_GROUP;
  node.node.group = grp;
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_get_status_internal(node, &status, 0));
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_to_cfc(node, &cfc_node));
  ASSERT_EQ(CFC_FORM_NODE_GROUP, cfc_node.type);
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_bind_parent(node, NULL, NULL, NULL));
  node.node.group = NULL;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, _ui_form_node_to_cfc(node, &cfc_node));

  node.type = UI_FORM_NODE_ARRAY;
  node.node.array = arr;
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_get_status_internal(node, &status, 0));
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_to_cfc(node, &cfc_node));
  ASSERT_EQ(CFC_FORM_NODE_ARRAY, cfc_node.type);
  ASSERT_EQ(UI_ERROR_NONE, _ui_form_node_bind_parent(node, NULL, NULL, NULL));
  node.node.array = NULL;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, _ui_form_node_to_cfc(node, &cfc_node));

  node.type = (enum ui_form_node_type)999;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_node_get_status_internal(node, &status, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, _ui_form_node_to_cfc(node, &cfc_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_node_bind_parent(node, NULL, NULL, NULL));

  /* Verify LIFO arena teardown without explicit destroy calls */
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

SUITE(ui_form_node_suite) { RUN_TEST(test_form_node_status_and_bounds); }

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_node_suite);
  GREATEST_MAIN_END();
}
