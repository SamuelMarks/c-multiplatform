/**
 * @file test_md3_scaffold_nav.c
 * @brief Lifecycle and OOM allocation unit tests for Material 3 shell,
 * scaffold, stepper, canonical layout, breadcrumbs, and page indicator widgets.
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
extern int g_malloc_fail_countdown;
#endif

/**
 * @brief Sample stepper validation callback used during lifecycle tests.
 * @param[in] base Stepper base pointer.
 * @param[in] step_index Target step index.
 * @param[in] user_data Pointer to maximum allowed step index.
 * @return Non-zero when transition is permitted, zero otherwise.
 */
static int sample_stepper_validator(struct ui_stepper_base *base,
                                    int step_index, void *user_data) {
  int *allowed_step = (int *)user_data;
  if (base != NULL) {
  }
  if (allowed_step && step_index >= *allowed_step) {
    return 0;
  }
  return 1;
}

TEST test_md3_loading_indicator_lifecycle(void) {
  struct ui_engine *dummy_engine;
  struct md3_loading_indicator *ind;
  ui_error_t rc;

  dummy_engine = (struct ui_engine *)0x1234;

  /* Invalid args */
  rc =
      md3_loading_indicator_create(NULL, MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_loading_indicator_create(
      dummy_engine, (enum md3_loading_indicator_style) - 1, &ind);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Valid creation: Contained */
  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ind != NULL);
  ASSERT_EQ(MD3_LOADING_INDICATOR_CONTAINED, ind->style);
  ASSERT_EQ(MD3_LOADING_INDICATOR_SIZE_STANDARD, ind->size);
  ASSERT_EQ(0, ind->is_reduced_motion);

  /* Size configuration */
  rc = md3_loading_indicator_set_size(ind,
                                      (enum md3_loading_indicator_size) - 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_loading_indicator_set_size(ind, MD3_LOADING_INDICATOR_SIZE_COMPACT);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(MD3_LOADING_INDICATOR_SIZE_COMPACT, ind->size);

  rc = md3_loading_indicator_set_size(ind, MD3_LOADING_INDICATOR_SIZE_LARGE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(MD3_LOADING_INDICATOR_SIZE_LARGE, ind->size);

  /* Animation update normal */
  rc = md3_loading_indicator_update(ind, -0.5f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_loading_indicator_update(ind, 0.5f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_loading_indicator_update(ind, 1.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Reduced motion mode */
  rc = md3_loading_indicator_set_reduced_motion(ind, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, ind->is_reduced_motion);

  rc = md3_loading_indicator_update(ind, 0.4f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_loading_indicator_update(ind, 1.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Destroy */
  rc = md3_loading_indicator_destroy(ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Valid creation: Uncontained */
  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_UNCONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_loading_indicator_destroy(ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_stepper_lifecycle(void) {
  struct ui_engine *dummy_engine;
  struct md3_stepper *stp;
  enum ui_stepper_step_state state;
  int active;
  int allowed;
  ui_error_t rc;

  dummy_engine = (struct ui_engine *)0x1234;

  /* Invalid args */
  rc = md3_stepper_create(NULL, UI_STEPPER_MODE_LINEAR, MD3_STEPPER_HORIZONTAL,
                          &stp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_create(dummy_engine, (enum ui_stepper_mode) - 1,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          (enum md3_stepper_orientation) - 1, &stp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Valid creation */
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(stp != NULL);

  /* Add steps */
  rc = md3_stepper_add_step(stp, "step1", "Account Info", "Enter credentials");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc =
      md3_stepper_add_step(stp, "step2", "Personal Profile", "Contact details");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_add_step(stp, "step3", "Confirmation", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, (int)stp->step_count);

  /* Check initial state of step 0 and 1 */
  rc = md3_stepper_get_step_state(stp, 0, &state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_STEPPER_STEP_STATE_ACTIVE, state);

  rc = md3_stepper_get_step_state(stp, 1, &state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_STEPPER_STEP_STATE_DEFAULT, state);

  /* Set state */
  rc = md3_stepper_set_step_state(stp, 1, UI_STEPPER_STEP_STATE_COMPLETED);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_get_step_state(stp, 1, &state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_STEPPER_STEP_STATE_COMPLETED, state);

  /* Set editable */
  rc = md3_stepper_set_editable(stp, 0, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Active index navigation */
  rc = md3_stepper_get_active_index(stp, &active);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, active);

  rc = md3_stepper_next_step(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_get_active_index(stp, &active);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, active);

  rc = md3_stepper_prev_step(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_get_active_index(stp, &active);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, active);

  /* Validation hook test */
  allowed = 1; /* Step 1 will fail validation */
  rc = md3_stepper_set_validate_hook(stp, sample_stepper_validator, &allowed);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Advancing from 0 to 2 requires validating 0 and 1; 1 fails */
  rc = md3_stepper_set_active_index(stp, 2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Destroy */
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Non-linear vertical stepper */
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_NON_LINEAR,
                          MD3_STEPPER_VERTICAL, &stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_add_step(stp, "s1", "First", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_add_step(stp, "s2", "Second", NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_set_active_index(stp, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_stepper_destroy(stp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_scaffold_lifecycle(void) {
  struct ui_engine *dummy_engine;
  struct md3_scaffold *scaffold;
  struct ui_component *top_bar;
  struct ui_component *content;
  struct ui_component *side_nav;
  struct ui_component *bottom_bar;
  struct ui_component *fab;
  ui_error_t rc;

  dummy_engine = (struct ui_engine *)0x1234;

  /* Invalid args */
  rc = md3_scaffold_create(NULL, &scaffold);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Create scaffold */
  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(scaffold != NULL);

  /* Create child components */
  rc = ui_component_create(&top_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_create(&content);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_create(&side_nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_create(&bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_create(&fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Assign slots */
  rc = md3_scaffold_set_top_bar(scaffold, top_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_main_content(scaffold, content);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_side_nav(scaffold, side_nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_bottom_bar(scaffold, bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_scaffold_set_fab(scaffold, fab, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, scaffold->fab_cradle_docked);

  /* Safe area */
  rc = md3_scaffold_set_safe_area(scaffold, 24.0f, 16.0f, 0.0f, 0.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(24.0f, scaffold->safe_area_top, "%f");
  ASSERT_EQ_FMT(16.0f, scaffold->safe_area_bottom, "%f");

  /* Scroll elevation coordination */
  rc = md3_scaffold_on_scroll(scaffold, 0.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(0.0f, scaffold->top_bar_elevation, "%f");

  rc = md3_scaffold_on_scroll(scaffold, 12.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(2.0f, scaffold->top_bar_elevation, "%f");
  ASSERT_EQ_FMT(2.0f, scaffold->bottom_bar_elevation, "%f");

  /* Cleanup */
  rc = md3_scaffold_destroy(scaffold);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_component_destroy(top_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_destroy(content);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_destroy(side_nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_destroy(bottom_bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_destroy(fab);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_canonical_layout_lifecycle(void) {
  struct ui_engine *dummy_engine;
  struct md3_canonical_layout *layout;
  struct ui_component *body;
  struct ui_component *leading;
  struct ui_component *trailing;
  enum ui_window_size_class sc;
  ui_error_t rc;

  dummy_engine = (struct ui_engine *)0x1234;

  /* Invalid args */
  rc = md3_canonical_layout_create(NULL, MD3_CANONICAL_LAYOUT_LIST_DETAIL,
                                   &layout);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_canonical_layout_create(
      dummy_engine, (enum md3_canonical_layout_type) - 1, &layout);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* List-Detail creation */
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(layout != NULL);
  ASSERT_EQ(MD3_CANONICAL_LAYOUT_LIST_DETAIL, layout->type);

  rc = ui_component_create(&body);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_create(&leading);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_create(&trailing);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_canonical_layout_set_body(layout, body);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_set_leading_pane(layout, leading);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_set_trailing_pane(layout, trailing);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Split ratio */
  rc = md3_canonical_layout_set_split_ratio(layout, 0.05f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_canonical_layout_set_split_ratio(layout, 0.40f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Size classes */
  rc =
      md3_canonical_layout_set_size_class(layout, UI_WINDOW_SIZE_CLASS_COMPACT);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_canonical_layout_get_size_class(layout, &sc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_WINDOW_SIZE_CLASS_COMPACT, sc);

  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Feed Layout columns adaptation */
  rc = md3_canonical_layout_create(dummy_engine, MD3_CANONICAL_LAYOUT_FEED,
                                   &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc =
      md3_canonical_layout_set_size_class(layout, UI_WINDOW_SIZE_CLASS_COMPACT);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, layout->feed_columns);

  rc = md3_canonical_layout_set_size_class(layout, UI_WINDOW_SIZE_CLASS_MEDIUM);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, layout->feed_columns);

  rc = md3_canonical_layout_set_size_class(layout,
                                           UI_WINDOW_SIZE_CLASS_EXPANDED);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, layout->feed_columns);

  rc = md3_canonical_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_component_destroy(body);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_destroy(leading);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_component_destroy(trailing);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_breadcrumbs_lifecycle(void) {
  struct ui_engine *dummy_engine;
  struct md3_breadcrumbs *bc;
  ui_error_t rc;

  dummy_engine = (struct ui_engine *)0x1234;

  /* Invalid args */
  rc = md3_breadcrumbs_create(NULL, &bc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Valid creation */
  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(bc != NULL);
  ASSERT_EQ(0, (int)bc->item_count);
  ASSERT_EQ(8, (int)bc->max_items);

  /* Add items */
  rc = md3_breadcrumbs_add_item(bc, "Home", "/home");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_breadcrumbs_add_item(bc, "Settings", "/settings");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_breadcrumbs_add_item(bc, "Security", "/settings/security");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, (int)bc->item_count);
  ASSERT_EQ(2, (int)bc->active_index);

  /* Separator */
  rc = md3_breadcrumbs_set_separator(bc, "•");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("•", bc->separator);

  /* Max items limit */
  rc = md3_breadcrumbs_set_max_items(bc, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_breadcrumbs_set_max_items(bc, 5);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(5, (int)bc->max_items);

  /* Simulate click */
  rc = md3_breadcrumbs_simulate_click(bc, 10);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_breadcrumbs_simulate_click(bc, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, (int)bc->active_index);

  /* Destroy */
  rc = md3_breadcrumbs_destroy(bc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_page_indicator_lifecycle(void) {
  struct ui_engine *dummy_engine;
  struct md3_page_indicator *ind;
  int current;
  ui_error_t rc;

  dummy_engine = (struct ui_engine *)0x1234;

  /* Invalid args */
  rc = md3_page_indicator_create(NULL, 5, &ind);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_create(dummy_engine, 0, &ind);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Valid creation */
  rc = md3_page_indicator_create(dummy_engine, 5, &ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ind != NULL);
  ASSERT_EQ(5, ind->page_count);

  rc = md3_page_indicator_get_current_page(ind, &current);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, current);

  /* Set current page */
  rc = md3_page_indicator_set_current_page(ind, -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_set_current_page(ind, 5);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_set_current_page(ind, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_page_indicator_get_current_page(ind, &current);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, current);

  /* Set page count */
  rc = md3_page_indicator_set_page_count(ind, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_page_indicator_set_page_count(ind, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, ind->page_count);
  /* Clamped current page because 2 >= 2 */
  ASSERT_EQ(1, ind->current_page);

  /* Destroy */
  rc = md3_page_indicator_destroy(ind);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_shell_layout_oom_alloc(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_loading_indicator *ind = NULL;
  struct md3_stepper *stp = NULL;
  struct md3_scaffold *scaffold = NULL;
  struct md3_canonical_layout *layout = NULL;
  struct md3_breadcrumbs *bc = NULL;
  struct md3_page_indicator *pi = NULL;
  ui_error_t rc;

  /* Loading indicator OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_loading_indicator_create(dummy_engine,
                                    MD3_LOADING_INDICATOR_CONTAINED, &ind);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Stepper OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_stepper_create(dummy_engine, UI_STEPPER_MODE_LINEAR,
                          MD3_STEPPER_HORIZONTAL, &stp);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Scaffold OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_scaffold_create(dummy_engine, &scaffold);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Canonical layout OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_canonical_layout_create(dummy_engine,
                                   MD3_CANONICAL_LAYOUT_LIST_DETAIL, &layout);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Breadcrumbs OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_breadcrumbs_create(dummy_engine, &bc);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Page indicator OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = 1;
  rc = md3_page_indicator_create(dummy_engine, 3, &pi);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif
  PASS();
}

/**
 * @brief Test suite for Material 3 scaffold and shell widget lifecycles.
 */
SUITE(md3_scaffold_nav_suite) {
  RUN_TEST(test_md3_loading_indicator_lifecycle);
  RUN_TEST(test_md3_stepper_lifecycle);
  RUN_TEST(test_md3_scaffold_lifecycle);
  RUN_TEST(test_md3_canonical_layout_lifecycle);
  RUN_TEST(test_md3_breadcrumbs_lifecycle);
  RUN_TEST(test_md3_page_indicator_lifecycle);
  RUN_TEST(test_md3_shell_layout_oom_alloc);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 scaffold and navigation lifecycle tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_scaffold_nav_suite);
  GREATEST_MAIN_END();
}
