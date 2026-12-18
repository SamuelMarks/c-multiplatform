/**
 * @file test_ui_layout.c
 * @brief Entry point and compute-error fault injection tests for ui_layout.
 */

/* clang-format off */
#include "test_ui_layout_common.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
static void test_layout_algorithms_compute_errors(void) {
  struct ui_layout_node parent;
  struct ui_layout_node child;

  /* 1. layout_block: block child compute failure */
  memset(&parent, 0, sizeof(parent));
  memset(&child, 0, sizeof(child));
  parent.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  parent.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLOW;
  child.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  child.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLOW;
  parent.first_child = &child;
  parent.last_child = &child;
  child.parent = &parent;
  g_layout_compute_countdown_fail = 2;
  assert(ui_layout_compute(&parent, 100.0f, 0.0f) == UI_ERROR_UNKNOWN);
  g_layout_compute_countdown_fail = 0;

  /* 2. layout_block: inline child compute failure */
  memset(&parent, 0, sizeof(parent));
  memset(&child, 0, sizeof(child));
  parent.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  parent.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLOW;
  child.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_INLINE;
  child.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLOW;
  parent.first_child = &child;
  parent.last_child = &child;
  child.parent = &parent;
  g_layout_compute_countdown_fail = 2;
  assert(ui_layout_compute(&parent, 100.0f, 0.0f) == UI_ERROR_UNKNOWN);
  g_layout_compute_countdown_fail = 0;

  /* 3. layout_flex: Pass 1 child compute failure */
  memset(&parent, 0, sizeof(parent));
  memset(&child, 0, sizeof(child));
  parent.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  parent.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLEX;
  parent.flex_direction = UI_LAYOUT_FLEX_DIRECTION_ROW;
  parent.width = 200.0f;
  parent.width_type = UI_LAYOUT_SIZE_PIXELS;
  parent.first_child = &child;
  parent.last_child = &child;
  child.parent = &parent;
  g_layout_compute_countdown_fail = 2;
  assert(ui_layout_compute(&parent, 200.0f, 0.0f) == UI_ERROR_UNKNOWN);
  g_layout_compute_countdown_fail = 0;

  /* 4. layout_flex: Pass 2 row flex-grow child compute failure */
  memset(&parent, 0, sizeof(parent));
  memset(&child, 0, sizeof(child));
  parent.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  parent.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLEX;
  parent.flex_direction = UI_LAYOUT_FLEX_DIRECTION_ROW;
  parent.width = 200.0f;
  parent.width_type = UI_LAYOUT_SIZE_PIXELS;
  child.width = 50.0f;
  child.width_type = UI_LAYOUT_SIZE_PIXELS;
  child.flex_basis_type = UI_LAYOUT_SIZE_AUTO;
  child.flex_grow = 1.0f;
  parent.first_child = &child;
  parent.last_child = &child;
  child.parent = &parent;
  g_layout_compute_countdown_fail = 3;
  assert(ui_layout_compute(&parent, 200.0f, 0.0f) == UI_ERROR_UNKNOWN);
  g_layout_compute_countdown_fail = 0;

  /* 5. layout_flex: Pass 2 row flex-shrink child compute failure */
  memset(&parent, 0, sizeof(parent));
  memset(&child, 0, sizeof(child));
  parent.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  parent.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLEX;
  parent.flex_direction = UI_LAYOUT_FLEX_DIRECTION_ROW;
  parent.flex_wrap = UI_LAYOUT_FLEX_WRAP_NOWRAP;
  parent.width = 50.0f;
  parent.width_type = UI_LAYOUT_SIZE_PIXELS;
  child.width = 200.0f;
  child.width_type = UI_LAYOUT_SIZE_PIXELS;
  child.flex_basis_type = UI_LAYOUT_SIZE_PIXELS;
  child.flex_basis = 200.0f;
  child.flex_shrink = 1.0f;
  parent.first_child = &child;
  parent.last_child = &child;
  child.parent = &parent;
  g_layout_compute_countdown_fail = 3;
  assert(ui_layout_compute(&parent, 50.0f, 0.0f) == UI_ERROR_UNKNOWN);
  g_layout_compute_countdown_fail = 0;

  /* 6. layout_flex: single-line and multi-line row align-items end */
  memset(&parent, 0, sizeof(parent));
  memset(&child, 0, sizeof(child));
  parent.display_outside = UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK;
  parent.display_inside = UI_LAYOUT_DISPLAY_INSIDE_FLEX;
  parent.flex_direction = UI_LAYOUT_FLEX_DIRECTION_ROW;
  parent.align_items = UI_LAYOUT_ALIGN_END;
  parent.width = 200.0f;
  parent.width_type = UI_LAYOUT_SIZE_PIXELS;
  parent.height = 100.0f;
  parent.height_type = UI_LAYOUT_SIZE_PIXELS;
  parent.content_height = 100.0f;
  child.width = 40.0f;
  child.width_type = UI_LAYOUT_SIZE_PIXELS;
  child.height = 20.0f;
  child.height_type = UI_LAYOUT_SIZE_PIXELS;
  parent.first_child = &child;
  parent.last_child = &child;
  child.parent = &parent;
  assert(ui_layout_compute(&parent, 200.0f, 100.0f) == UI_ERROR_NONE);
  parent.align_items = UI_LAYOUT_ALIGN_START;
  assert(ui_layout_compute(&parent, 200.0f, 100.0f) == UI_ERROR_NONE);
  parent.align_items = UI_LAYOUT_ALIGN_END;

  {
    struct ui_layout_node child2;
    memset(&child2, 0, sizeof(child2));
    parent.flex_wrap = UI_LAYOUT_FLEX_WRAP_WRAP;
    parent.width = 60.0f;
    child.flex_basis_type = UI_LAYOUT_SIZE_PIXELS;
    child.flex_basis = 40.0f;
    child2.width = 40.0f;
    child2.width_type = UI_LAYOUT_SIZE_PIXELS;
    child2.height = 20.0f;
    child2.height_type = UI_LAYOUT_SIZE_PIXELS;
    child2.flex_basis_type = UI_LAYOUT_SIZE_PIXELS;
    child2.flex_basis = 40.0f;
    child2.parent = &parent;
    child.next_sibling = &child2;
    child2.previous_sibling = &child;
    parent.last_child = &child2;
    assert(ui_layout_compute(&parent, 60.0f, 100.0f) == UI_ERROR_NONE);
  }
}
#endif

int main(void) {
  int rc = run_ui_layout_suite_main();
  if (rc != 0) {
    return rc;
  }
#ifdef UI_TEST_MOCK_ALLOC
  test_layout_algorithms_compute_errors();
#endif
  return 0;
}
