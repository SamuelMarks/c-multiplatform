/**
 * @file test_md3_panes_docking.c
 * @brief Branch coverage and mock dependency fault-injection tests for Material
 * 3 shell, canonical panes, stepper, breadcrumbs, and page indicator widgets.
 */

/* clang-format off */
#include "greatest.h"
#include "material3/md3_shell_layout.h"
#include "ui_component.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_shell_layout_mock_fail;
#endif

TEST test_md3_shell_layout_branches(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_loading_indicator *ind = NULL;
  struct md3_stepper *stp = NULL;
  struct md3_scaffold *scaffold = NULL;
  struct md3_canonical_layout *layout = NULL;
  struct md3_breadcrumbs *bc = NULL;
  struct md3_page_indicator *pi = NULL;
  struct ui_component comp;
  struct ui_component comp_tb1;
  struct ui_component comp_tb2;
  struct ui_component comp_mc1;
  struct ui_component comp_mc2;
  struct ui_component comp_fab;
  enum ui_stepper_step_state step_state;
  enum ui_window_size_class sc;
  int cur_page = 0;
  int act_idx = 0;
  int i;
  ui_error_t rc;

  memset(&comp_tb1, 0, sizeof(comp_tb1));
  memset(&comp_tb2, 0, sizeof(comp_tb2));
  memset(&comp_mc1, 0, sizeof(comp_mc1));
  memset(&comp_mc2, 0, sizeof(comp_mc2));
  memset(&comp_fab, 0, sizeof(comp_fab));

  /* 1. Loading indicator */
  rc = md3_loading_indicator_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_loading_indicator_set_reduced_motion(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      md3_loading_indicator_set_size(NULL, MD3_LOADING_INDICATOR_SIZE_STANDARD);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_loading_indicator_update(NULL, 1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_set_size(ind, MD3_LOADING_INDICATOR_SIZE_STANDARD);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_set_reduced_motion(ind, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_update(ind, 0.05f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_update(ind, 0.05f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_set_reduced_motion(ind, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_update(ind, 0.05f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ind->base = NULL;
  rc = md3_loading_indicator_destroy(ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 2. Stepper */
  rc = md3_stepper_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_VERTICAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_NON_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  stp->base = NULL;
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_add_step(NULL, "id", "t", "s");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_add_step(stp, NULL, "t", "s");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_add_step(stp, "id", NULL, "s");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_add_step(stp, "id0", "t0", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 1; i < 32; i++) {
    rc = md3_stepper_add_step(stp, "step", "title", "sub");
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_stepper_add_step(stp, "overflow", "title", "sub");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_set_step_state(NULL, 0, UI_STEPPER_STEP_STATE_DEFAULT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_step_state(stp, -1, UI_STEPPER_STEP_STATE_DEFAULT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_step_state(stp, 32, UI_STEPPER_STEP_STATE_DEFAULT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_step_state(stp, 0, (enum ui_stepper_step_state)99);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_step_state(stp, 0, UI_STEPPER_STEP_STATE_DEFAULT);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_set_step_state(stp, 0, UI_STEPPER_STEP_STATE_ACTIVE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_set_step_state(stp, 0, UI_STEPPER_STEP_STATE_ERROR);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_get_step_state(NULL, 0, &step_state);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_get_step_state(stp, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_get_step_state(stp, -1, &step_state);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_get_step_state(stp, 32, &step_state);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_get_step_state(stp, 0, &step_state);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_get_active_index(NULL, &act_idx);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_get_active_index(stp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_get_active_index(stp, &act_idx);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_set_active_index(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_active_index(stp, -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_active_index(stp, 32);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Next & prev bounds */
  rc = md3_stepper_next_step(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_prev_step(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  stp->active_index = 0;
  rc = md3_stepper_prev_step(stp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  stp->active_index = 31;
  rc = md3_stepper_next_step(stp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_set_validate_hook(NULL, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_set_editable(NULL, 0, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_editable(stp, -1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_editable(stp, 32, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_stepper_set_editable(stp, 0, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_set_editable(stp, 0, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* set_active_index when index == active_index */
  stp->active_index = 0;
  rc = md3_stepper_set_active_index(stp, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* set_active_index when old active step is not ACTIVE */
  stp->steps[0].state = UI_STEPPER_STEP_STATE_DEFAULT;
  rc = md3_stepper_set_active_index(stp, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 3. Scaffold */
  rc = md3_scaffold_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  scaffold->base = NULL;
  rc = md3_scaffold_destroy(scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_top_bar(NULL, &comp_tb1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_top_bar(scaffold, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_bottom_bar(NULL, &comp_tb1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_bottom_bar(scaffold, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_side_nav(NULL, &comp_tb1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_side_nav(scaffold, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_main_content(NULL, &comp_mc1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_main_content(scaffold, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_scaffold_set_top_bar(scaffold, &comp_tb1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &comp_tb2.shadow_root);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_top_bar(scaffold, &comp_tb2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_scaffold_set_main_content(scaffold, &comp_mc1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &comp_mc2.shadow_root);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_main_content(scaffold, &comp_mc2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_scaffold_set_fab(NULL, &comp_fab, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_fab(scaffold, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_fab(scaffold, &comp_fab, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_scaffold_set_safe_area(NULL, 0.0f, 0.0f, 0.0f, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_safe_area(scaffold, -1.0f, 0.0f, 0.0f, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_safe_area(scaffold, 0.0f, -1.0f, 0.0f, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_safe_area(scaffold, 0.0f, 0.0f, -1.0f, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_set_safe_area(scaffold, 0.0f, 0.0f, 0.0f, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_scaffold_on_scroll(NULL, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_scaffold_on_scroll(scaffold, 1.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_on_scroll(scaffold, 10.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_scaffold_destroy(scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_destroy(comp_tb1.shadow_root);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_destroy(comp_tb2.shadow_root);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_destroy(comp_mc1.shadow_root);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_destroy(comp_mc2.shadow_root);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 4. Canonical Layout */
  rc = md3_canonical_layout_create(
      dummy_engine, MD3_CANONICAL_LAYOUT_SUPPORTING_PANE, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_create(dummy_engine, MD3_CANONICAL_LAYOUT_FEED,
                                   &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_set_size_class(NULL, UI_WINDOW_SIZE_CLASS_MEDIUM);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_size_class(layout,
                                           (enum ui_window_size_class)99);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      md3_canonical_layout_set_size_class(layout, UI_WINDOW_SIZE_CLASS_COMPACT);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_set_size_class(layout, UI_WINDOW_SIZE_CLASS_MEDIUM);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_set_size_class(layout,
                                           UI_WINDOW_SIZE_CLASS_EXPANDED);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_canonical_layout_get_size_class(NULL, &sc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_get_size_class(layout, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_set_body(NULL, &comp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_body(layout, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_set_leading_pane(NULL, &comp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_leading_pane(layout, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_set_trailing_pane(NULL, &comp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_trailing_pane(layout, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_set_split_ratio(NULL, 0.5f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_split_ratio(layout, 0.05f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_split_ratio(layout, 0.95f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  layout->base = NULL;
  layout->arena = NULL;
  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 5. Breadcrumbs */
  rc = md3_breadcrumbs_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  bc->base = NULL;
  rc = md3_breadcrumbs_destroy(bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_breadcrumbs_add_item(NULL, "l", "h");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_add_item(bc, NULL, "h");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_add_item(bc, "home", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 1; i < 32; i++) {
    rc = md3_breadcrumbs_add_item(bc, "sub", "url");
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_breadcrumbs_add_item(bc, "overflow", "url");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_breadcrumbs_set_separator(NULL, "/");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_set_separator(bc, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_breadcrumbs_set_max_items(NULL, 5);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_set_max_items(bc, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_set_max_items(bc, 5);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_breadcrumbs_simulate_click(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_simulate_click(bc, 50);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_breadcrumbs_destroy(bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 6. Page indicator */
  rc = md3_page_indicator_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_create(NULL, 5, &pi);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_create(dummy_engine, 5, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_create(dummy_engine, 5, &pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  pi->base->base.shadow_root = NULL;
  rc = md3_page_indicator_destroy(pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_page_indicator_create(dummy_engine, 5, &pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  pi->base = NULL;
  rc = md3_page_indicator_destroy(pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_page_indicator_create(dummy_engine, 5, &pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_page_indicator_set_page_count(NULL, 5);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_set_page_count(pi, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_set_page_count(pi, -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_set_current_page(pi, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_page_indicator_set_page_count(pi, 5);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_page_indicator_set_current_page(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_set_current_page(pi, -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_set_current_page(pi, 10);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_get_current_page(NULL, &cur_page);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_page_indicator_get_current_page(pi, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_destroy(pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_shell_layout_mock_failures(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_loading_indicator *ind = NULL;
  struct md3_stepper *stp = NULL;
  struct md3_scaffold *scaffold = NULL;
  struct md3_canonical_layout *layout = NULL;
  struct md3_breadcrumbs *bc = NULL;
  struct md3_page_indicator *pi = NULL;
  struct ui_component comp;
  ui_error_t rc;

  memset(&comp, 0, sizeof(comp));

  /* Mock 1: loading indicator progress create fails */
  g_md3_shell_layout_mock_fail = 1;
  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 2: loading indicator progress set_indeterminate fails */
  g_md3_shell_layout_mock_fail = 2;
  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 3: loading indicator progress destroy fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 3;
  rc = md3_loading_indicator_destroy(ind);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

  /* Mock 4: stepper create fails */
  g_md3_shell_layout_mock_fail = 4;
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 5: stepper set_mode fails */
  g_md3_shell_layout_mock_fail = 5;
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 6: stepper destroy fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 6;
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

  /* Mock 7: stepper dom_node_create fails */
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 7;
  rc = md3_stepper_add_step(stp, "s1", "t1", "d1");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 32: stepper 2nd dom_node_create fails */
  g_md3_shell_layout_mock_fail = 32;
  rc = md3_stepper_add_step(stp, "s2", "t2", "d2");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

  /* Mock 8: stepper add_step fails */
  g_md3_shell_layout_mock_fail = 8;
  rc = md3_stepper_add_step(stp, "s1", "t1", "d1");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_stepper_add_step(stp, "s1", "t1", "d1");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 9: stepper set_step_state fails */
  g_md3_shell_layout_mock_fail = 9;
  rc = md3_stepper_set_step_state(stp, 0, UI_STEPPER_STEP_STATE_COMPLETED);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 10: stepper set_active_index fails */
  g_md3_shell_layout_mock_fail = 10;
  rc = md3_stepper_set_active_index(stp, 0);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 11: stepper set_validate_hook fails */
  g_md3_shell_layout_mock_fail = 11;
  rc = md3_stepper_set_validate_hook(stp, NULL, NULL);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 12: scaffold create fails */
  g_md3_shell_layout_mock_fail = 12;
  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 13: scaffold destroy component fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 13;
  rc = md3_scaffold_destroy(scaffold);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

  /* Mock 14: scaffold set_top_bar fails */
  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 14;
  rc = md3_scaffold_set_top_bar(scaffold, &comp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Scaffold set_top_bar dom_node_create fails */
  {
    struct ui_component comp_no_shadow;
    memset(&comp_no_shadow, 0, sizeof(comp_no_shadow));
    g_md3_shell_layout_mock_fail = 7;
    rc = md3_scaffold_set_top_bar(scaffold, &comp_no_shadow);
    ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
    g_md3_shell_layout_mock_fail = 0;
  }

  /* Mock 15: scaffold set_main_content fails */
  g_md3_shell_layout_mock_fail = 15;
  rc = md3_scaffold_set_main_content(scaffold, &comp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Scaffold set_main_content dom_node_create fails */
  {
    struct ui_component comp_no_shadow;
    memset(&comp_no_shadow, 0, sizeof(comp_no_shadow));
    g_md3_shell_layout_mock_fail = 7;
    rc = md3_scaffold_set_main_content(scaffold, &comp_no_shadow);
    ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
    g_md3_shell_layout_mock_fail = 0;
  }

  g_md3_shell_layout_mock_fail = 0;
  rc = md3_scaffold_destroy(scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 16: canonical layout arena create fails */
  g_md3_shell_layout_mock_fail = 16;
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 17: canonical layout base create fails */
  g_md3_shell_layout_mock_fail = 17;
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 18: canonical layout base destroy fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 18;
  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 19: canonical layout arena destroy fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 19;
  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

  /* Mock 20: canonical layout set_size_class fails */
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 20;
  rc = md3_canonical_layout_set_size_class(layout, UI_WINDOW_SIZE_CLASS_MEDIUM);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 21: canonical layout set_body fails */
  g_md3_shell_layout_mock_fail = 21;
  rc = md3_canonical_layout_set_body(layout, &comp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 22: canonical layout set_leading_pane fails */
  g_md3_shell_layout_mock_fail = 22;
  rc = md3_canonical_layout_set_leading_pane(layout, &comp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 23: canonical layout set_trailing_pane fails */
  g_md3_shell_layout_mock_fail = 23;
  rc = md3_canonical_layout_set_trailing_pane(layout, &comp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 24: breadcrumbs base create fails */
  g_md3_shell_layout_mock_fail = 24;
  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 25: breadcrumbs base destroy fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 25;
  rc = md3_breadcrumbs_destroy(bc);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 26: breadcrumbs set_path fails */
  g_md3_shell_layout_mock_fail = 26;
  rc = md3_breadcrumbs_add_item(bc, "home", "url");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_breadcrumbs_add_item(bc, "home", "url");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 27: breadcrumbs simulate_click fails */
  g_md3_shell_layout_mock_fail = 27;
  rc = md3_breadcrumbs_simulate_click(bc, 0);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_breadcrumbs_destroy(bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 28: page indicator create fails */
  g_md3_shell_layout_mock_fail = 28;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 29: page indicator set_number_of_pages fails */
  g_md3_shell_layout_mock_fail = 29;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 30: page indicator set_current_page fails */
  g_md3_shell_layout_mock_fail = 30;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 29 on set_page_count */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 29;
  rc = md3_page_indicator_set_page_count(pi, 5);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 30 on set_current_page */
  g_md3_shell_layout_mock_fail = 30;
  rc = md3_page_indicator_set_current_page(pi, 1);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_page_indicator_destroy(pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 33: page indicator set_number_of_pages fails when shadow_root is NULL
   */
  g_md3_shell_layout_mock_fail = 33;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 34: page indicator set_current_page fails when shadow_root is NULL */
  g_md3_shell_layout_mock_fail = 34;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

  /* Mock 31: page indicator destroy dom_node_destroy fails */
  g_md3_shell_layout_mock_fail = 0;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_shell_layout_mock_fail = 31;
  rc = md3_page_indicator_destroy(pi);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_shell_layout_mock_fail = 0;

#endif
  PASS();
}

/**
 * @brief Test suite for Material 3 shell layout branches and mock failures.
 */
SUITE(md3_panes_docking_suite) {
  RUN_TEST(test_md3_shell_layout_branches);
  RUN_TEST(test_md3_shell_layout_mock_failures);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 shell branch and mock failure tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_panes_docking_suite);
  GREATEST_MAIN_END();
}
