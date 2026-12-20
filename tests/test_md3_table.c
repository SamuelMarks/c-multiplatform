/**
 * @file test_md3_table.c
 * @brief Lifecycle, branch coverage, mock failure, and OOM unit tests for
 * Material 3 Data Table (`md3_table`).
 */

/* clang-format off */
#include "material3/md3_table.h"
#include "ui_engine.h"
#include "ui_test_mock_mem.h"
#include "greatest.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_data_hierarchy_mock_fail;
extern int g_malloc_fail_countdown;
extern struct ui_table_model g_default_table_model;
#endif

/**
 * @brief Mock table row count callback.
 * @param[in] user_data Optional user context pointer.
 * @return Fixed row count (10).
 */
static size_t mock_get_row_count(void *user_data) {
  if (user_data != NULL) {
    return 10;
  }
  return 10;
}

/**
 * @brief Mock table column count callback.
 * @param[in] user_data Optional user context pointer.
 * @return Fixed column count (3).
 */
static size_t mock_get_col_count(void *user_data) {
  if (user_data != NULL) {
    return 3;
  }
  return 3;
}

TEST test_md3_table_lifecycle_and_features(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_table *table = NULL;
  struct ui_table_model model;
  float height = 0.0f;
  int selected = 0;
  int all_sel = 0;
  int indet = 0;
  int expanded = 0;
  ui_error_t rc;

  /* Null checks */
  rc = md3_table_create(NULL, &table);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Create table */
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(table != NULL);

  /* Density */
  rc = md3_table_set_density(NULL, MD3_TABLE_DENSITY_DENSE);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_row_height(NULL, &height);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_row_height(table, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_table_set_density(table, MD3_TABLE_DENSITY_DENSE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &height);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(40.0f, height);

  rc = md3_table_set_density(table, MD3_TABLE_DENSITY_RELAXED);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &height);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(64.0f, height);

  rc = md3_table_set_density(table, MD3_TABLE_DENSITY_NORMAL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &height);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(52.0f, height);

  /* Model */
  memset(&model, 0, sizeof(model));
  model.get_row_count = mock_get_row_count;
  model.get_column_count = mock_get_col_count;
  rc = md3_table_set_model(NULL, &model);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_model(table, &model);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(10, (int)table->total_rows);

  rc = md3_table_set_model(table, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, (int)table->total_rows);
  rc = md3_table_set_model(table, &model);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Sticky headers & columns */
  rc = md3_table_set_sticky_header(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_sticky_header(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_set_sticky_first_column(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_sticky_first_column(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_set_sticky_last_column(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_sticky_last_column(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Selectable and Row Selection */
  rc = md3_table_set_selectable(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_selectable(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_select_row(NULL, 0, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_selected(NULL, 0, &selected);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_selected(table, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_table_select_row(table, 2, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_is_row_selected(table, 2, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);

  rc = md3_table_is_row_selected(table, 1, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, selected);

  /* Selection state check */
  rc = md3_table_get_selection_state(NULL, &all_sel, &indet);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_selection_state(table, &all_sel, &indet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, all_sel);
  ASSERT_EQ(1, indet);

  rc = md3_table_select_all(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_select_all(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_selection_state(table, &all_sel, &indet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, all_sel);
  ASSERT_EQ(0, indet);

  rc = md3_table_select_all(table, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_selection_state(table, &all_sel, &indet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, all_sel);
  ASSERT_EQ(0, indet);

  /* Hover, Virtual scroll, Horizontal scroll, Glassmorphism */
  rc = md3_table_set_hovered_row(NULL, 3);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_hovered_row(table, 3);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_set_virtual_scroll(NULL, 1, 500);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_virtual_scroll(table, 1, 500);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_set_horizontal_scroll(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_horizontal_scroll(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_set_glassmorphism(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_glassmorphism(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Expandable detail row */
  rc = md3_table_toggle_row_expansion(NULL, 4);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_expanded(NULL, 4, &expanded);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_expanded(table, 4, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_table_toggle_row_expansion(table, 4);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_is_row_expanded(table, 4, &expanded);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, expanded);

  rc = md3_table_toggle_row_expansion(table, 4);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_is_row_expanded(table, 4, &expanded);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, expanded);

  /* Resize column */
  rc = md3_table_resize_column(NULL, 0, 120.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_resize_column(table, 0, 120.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Destroy */
  rc = md3_table_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_table_branches(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_table *table = NULL;
  struct ui_dom_node dummy_node;
  float f_val = 0.0f;
  int i_val = 0;
  int i_val2 = 0;
  size_t i;
  ui_error_t rc;

  memset(&dummy_node, 0, sizeof(dummy_node));

  /* 1. Table */
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  /* Invoke default table model callbacks */
  g_default_table_model.get_row_count(NULL);
  g_default_table_model.get_row_count((void *)1);
  g_default_table_model.get_column_count(NULL);
  g_default_table_model.get_column_count((void *)1);
  g_default_table_model.render_cell(0, 0, NULL, NULL);
  g_default_table_model.render_cell(1, 0, NULL, NULL);
  g_default_table_model.render_cell(0, 1, NULL, NULL);
  g_default_table_model.render_cell(0, 0, &dummy_node, NULL);
  g_default_table_model.render_cell(0, 0, NULL, (void *)1);
  g_default_table_model.render_header(0, NULL, NULL);
  g_default_table_model.render_header(1, NULL, NULL);
  g_default_table_model.render_header(0, &dummy_node, NULL);
  g_default_table_model.render_header(0, NULL, (void *)1);
#endif

  rc = md3_table_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  table->table_base = NULL;
  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  table->datagrid_base = NULL;
  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_set_density(NULL, MD3_TABLE_DENSITY_NORMAL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_density(table, (enum md3_table_density) - 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(52.0f, f_val);

  rc = md3_table_set_density(table, MD3_TABLE_DENSITY_DENSE);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(40.0f, f_val);

  rc = md3_table_set_density(table, MD3_TABLE_DENSITY_NORMAL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(52.0f, f_val);

  rc = md3_table_set_density(table, MD3_TABLE_DENSITY_RELAXED);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_get_row_height(table, &f_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(64.0f, f_val);
  rc = md3_table_get_row_height(NULL, &f_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_row_height(table, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_model(NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  {
    struct ui_table_model null_rc_model;
    memset(&null_rc_model, 0, sizeof(null_rc_model));
    rc = md3_table_set_model(table, &null_rc_model);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_table_set_sticky_header(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_sticky_first_column(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_sticky_last_column(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_selectable(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_glassmorphism(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_virtual_scroll(NULL, 1, 400);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_horizontal_scroll(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_select_row(NULL, 0, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_select_all(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_selected(NULL, 0, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_selected(table, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_selection_state(NULL, &i_val, &i_val2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_selection_state(table, NULL, &i_val2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_get_selection_state(table, &i_val, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_toggle_row_expansion(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_expanded(NULL, 0, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_is_row_expanded(table, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_set_hovered_row(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_table_resize_column(NULL, 0, 100);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  {
    struct ui_datagrid_base *saved_grid = table->datagrid_base;
    table->datagrid_base = NULL;
    rc = md3_table_resize_column(table, 0, 100);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    table->datagrid_base = saved_grid;
  }

  /* Table selection operations */
  rc = md3_table_select_row(table, 1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_select_row(table, 2, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_select_row(table, 1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_select_row(table, 1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_select_row(table, 1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 0; i < 64; ++i) {
    rc = md3_table_select_row(table, i, 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_table_select_row(table, 999, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Table select all with total_rows < 64 and >= 64 */
  table->total_rows = 10;
  rc = md3_table_select_all(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  table->total_rows = 100;
  rc = md3_table_select_all(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Table get_selection_state branches */
  table->total_rows = 0;
  rc = md3_table_get_selection_state(table, &i_val, &i_val2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);
  ASSERT_EQ(0, i_val2);

  table->total_rows = 10;
  table->selected_count = 10;
  rc = md3_table_get_selection_state(table, &i_val, &i_val2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, i_val);
  ASSERT_EQ(0, i_val2);

  table->selected_count = 5;
  rc = md3_table_get_selection_state(table, &i_val, &i_val2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);
  ASSERT_EQ(1, i_val2);

  /* Table expansion operations */
  table->expanded_count = 0;
  rc = md3_table_toggle_row_expansion(table, 5);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_is_row_expanded(table, 5, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, i_val);
  rc = md3_table_is_row_expanded(table, 999, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);
  rc = md3_table_toggle_row_expansion(table, 5);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  table->expanded_count = 0;
  rc = md3_table_toggle_row_expansion(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_toggle_row_expansion(table, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_table_toggle_row_expansion(table, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 0; i < 64; ++i) {
    rc = md3_table_toggle_row_expansion(table, i);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  table->expanded_count = 64;
  rc = md3_table_toggle_row_expansion(table, 999);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

TEST test_md3_table_mock_and_oom(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_table *table = NULL;
  ui_error_t rc;

  /* Mock 1: table base create fails */
  g_md3_data_hierarchy_mock_fail = 1;
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 2: table base destroy fails */
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 2;
  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 3: datagrid base create fails */
  g_md3_data_hierarchy_mock_fail = 3;
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 4: datagrid base destroy fails */
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 4;
  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Mock 5: datagrid resize column fails */
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 5;
  rc = md3_table_resize_column(table, 0, 100);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_table_destroy(table);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_table_create(dummy_engine, &table);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif
  PASS();
}

/**
 * @brief Test suite for Material 3 Data Table.
 */
SUITE(suite_md3_table) {
  RUN_TEST(test_md3_table_lifecycle_and_features);
  RUN_TEST(test_md3_table_branches);
  RUN_TEST(test_md3_table_mock_and_oom);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 Data Table unit tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(suite_md3_table);
  GREATEST_MAIN_END();
}
