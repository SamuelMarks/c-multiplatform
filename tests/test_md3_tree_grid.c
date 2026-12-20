/**
 * @file test_md3_tree_grid.c
 * @brief Lifecycle, branch coverage, mock failure, and OOM unit tests for
 * Material 3 Tree (`md3_tree`) and Tree Grid (`md3_tree_grid`).
 */

/* clang-format off */
#include "material3/md3_tree.h"
#include "material3/md3_tree_grid.h"
#include "ui_engine.h"
#include "ui_test_mock_mem.h"
#include "greatest.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_data_hierarchy_mock_fail;
extern int g_malloc_fail_countdown;
extern struct ui_tree_model g_default_tree_model;
#endif

/**
 * @brief Mock tree root count callback.
 * @param[in] user_data Optional user context pointer.
 * @return Fixed root count (2).
 */
static size_t mock_tree_root_count(void *user_data) {
  if (user_data != NULL) {
    return 2;
  }
  return 2;
}

TEST test_md3_tree_lifecycle_and_features(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_tree *tree = NULL;
  struct ui_tree_model model;
  void *node1 = (void *)0x100;
  void *node2 = (void *)0x200;
  int expanded = 0;
  int selected = 0;
  int chk_state = 0;
  float indent = 0.0f;
  ui_error_t rc;

  memset(&model, 0, sizeof(model));
  model.get_root_count = mock_tree_root_count;

  /* Null checks */
  rc = md3_tree_create(NULL, &model, &tree);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_create(dummy_engine, &model, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tree_create(dummy_engine, &model, &tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tree != NULL);

  /* Expansion */
  rc = md3_tree_set_node_expanded(NULL, node1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_expanded(tree, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tree_set_node_expanded(tree, node1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_is_node_expanded(tree, node1, &expanded);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, expanded);

  rc = md3_tree_toggle_node_expanded(NULL, node1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_toggle_node_expanded(tree, node1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_is_node_expanded(tree, node1, &expanded);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, expanded);

  /* Indentation & guide lines */
  rc = md3_tree_set_indent(NULL, 16.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_indent(tree, -5.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_indent(tree, 32.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_get_indent(tree, &indent);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(32.0f, indent);

  rc = md3_tree_set_guide_lines(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_guide_lines(tree, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, tree->guide_lines_enabled);

  /* Selection: single & multi */
  rc = md3_tree_select_node(NULL, node1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_select_node(tree, node1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_is_node_selected(tree, node1, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);

  rc = md3_tree_select_node(tree, node2, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_is_node_selected(tree, node1, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, selected); /* Single select cleared node1 */

  rc = md3_tree_set_multi_select(tree, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, node1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_is_node_selected(tree, node1, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);
  rc = md3_tree_is_node_selected(tree, node2, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);

  /* Tri-state checkboxes */
  rc = md3_tree_set_node_checked_state(NULL, node1, 2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_checked_state(tree, node1, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_get_node_checked_state(tree, node1, &chk_state);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, chk_state);

  /* Virtual scroll & Expressive */
  rc = md3_tree_set_virtual_scroll(tree, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_expressive(tree, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Clean up */
  rc = md3_tree_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_destroy(tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_tree_grid_lifecycle_and_features(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_tree_grid *tg = NULL;
  struct ui_tree_model model;
  void *node1 = (void *)0x100;
  int expanded = 0;
  int selected = 0;
  ui_error_t rc;

  memset(&model, 0, sizeof(model));
  model.get_root_count = mock_tree_root_count;

  /* Null checks */
  rc = md3_tree_grid_create(NULL, &model, &tg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_create(dummy_engine, &model, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tree_grid_create(dummy_engine, &model, &tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tg != NULL);

  /* Column count */
  rc = md3_tree_grid_set_column_count(NULL, 4);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_column_count(tg, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_column_count(tg, 4);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(4, (int)tg->column_count);

  /* Expansion & selection */
  rc = md3_tree_grid_set_node_expanded(tg, node1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_is_node_expanded(tg, node1, &expanded);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, expanded);

  rc = md3_tree_grid_select_row(tg, node1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_is_row_selected(tg, node1, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);

  /* Indent, sticky headers, zebra shading, expressive */
  rc = md3_tree_grid_set_indent(tg, 20.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_sticky_headers(tg, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_zebra_shading(tg, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, tg->zebra_shading);
  rc = md3_tree_grid_set_expressive(tg, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, tg->is_expressive);

  /* Clean up */
  rc = md3_tree_grid_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_destroy(tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_tree_and_grid_branches(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_tree *tree = NULL;
  struct md3_tree_grid *tg = NULL;
  struct ui_dom_node dummy_node;
  float f_val = 0.0f;
  int i_val = 0;
  size_t i;
  ui_error_t rc;

  memset(&dummy_node, 0, sizeof(dummy_node));

  /* 4. Tree with NULL model */
  rc = md3_tree_create(dummy_engine, NULL, &tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tree != NULL);

#ifdef UI_TEST_MOCK_ALLOC
  /* Invoke default tree callbacks */
  g_default_tree_model.get_root_count(NULL);
  g_default_tree_model.get_root_count((void *)1);
  g_default_tree_model.get_root_node(0, NULL);
  g_default_tree_model.get_root_node(1, NULL);
  g_default_tree_model.get_root_node(0, (void *)1);
  g_default_tree_model.get_parent(NULL, NULL);
  g_default_tree_model.get_parent((void *)1, NULL);
  g_default_tree_model.get_parent(NULL, (void *)1);
  g_default_tree_model.get_child_count(NULL, NULL);
  g_default_tree_model.get_child_count((void *)1, NULL);
  g_default_tree_model.get_child_count(NULL, (void *)1);
  g_default_tree_model.get_child(NULL, 0, NULL);
  g_default_tree_model.get_child((void *)1, 0, NULL);
  g_default_tree_model.get_child(NULL, 1, NULL);
  g_default_tree_model.get_child(NULL, 0, (void *)1);
  g_default_tree_model.render_node(NULL, NULL, NULL);
  g_default_tree_model.render_node((void *)1, NULL, NULL);
  g_default_tree_model.render_node(NULL, &dummy_node, NULL);
  g_default_tree_model.render_node(NULL, NULL, (void *)1);
#endif

  rc = md3_tree_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  tree->base = NULL;
  rc = md3_tree_destroy(tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Partial models */
  {
    struct ui_tree_model part_model;
    struct md3_tree *ptree = NULL;

    /* 1. Missing get_root_count */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_node = (void *(*)(size_t, void *))0x1;
    part_model.get_parent = (void *(*)(void *, void *))0x1;
    part_model.get_child_count = (size_t(*)(void *, void *))0x1;
    part_model.get_child = (void *(*)(void *, size_t, void *))0x1;
    part_model.render_node =
        (ui_error_t(*)(void *, struct ui_dom_node *, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 2. Missing get_root_node */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_count = mock_tree_root_count;
    part_model.get_parent = (void *(*)(void *, void *))0x1;
    part_model.get_child_count = (size_t(*)(void *, void *))0x1;
    part_model.get_child = (void *(*)(void *, size_t, void *))0x1;
    part_model.render_node =
        (ui_error_t(*)(void *, struct ui_dom_node *, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 3. Missing get_parent */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_count = mock_tree_root_count;
    part_model.get_root_node = (void *(*)(size_t, void *))0x1;
    part_model.get_child_count = (size_t(*)(void *, void *))0x1;
    part_model.get_child = (void *(*)(void *, size_t, void *))0x1;
    part_model.render_node =
        (ui_error_t(*)(void *, struct ui_dom_node *, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 4. Missing get_child_count */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_count = mock_tree_root_count;
    part_model.get_root_node = (void *(*)(size_t, void *))0x1;
    part_model.get_parent = (void *(*)(void *, void *))0x1;
    part_model.get_child = (void *(*)(void *, size_t, void *))0x1;
    part_model.render_node =
        (ui_error_t(*)(void *, struct ui_dom_node *, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 5. Missing get_child */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_count = mock_tree_root_count;
    part_model.get_root_node = (void *(*)(size_t, void *))0x1;
    part_model.get_parent = (void *(*)(void *, void *))0x1;
    part_model.get_child_count = (size_t(*)(void *, void *))0x1;
    part_model.render_node =
        (ui_error_t(*)(void *, struct ui_dom_node *, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 6. Missing render_node */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_count = mock_tree_root_count;
    part_model.get_root_node = (void *(*)(size_t, void *))0x1;
    part_model.get_parent = (void *(*)(void *, void *))0x1;
    part_model.get_child_count = (size_t(*)(void *, void *))0x1;
    part_model.get_child = (void *(*)(void *, size_t, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 7. All fields non-null with NULL user_data */
    memset(&part_model, 0, sizeof(part_model));
    part_model.get_root_count = mock_tree_root_count;
    part_model.get_root_node = (void *(*)(size_t, void *))0x1;
    part_model.get_parent = (void *(*)(void *, void *))0x1;
    part_model.get_child_count = (size_t(*)(void *, void *))0x1;
    part_model.get_child = (void *(*)(void *, size_t, void *))0x1;
    part_model.render_node =
        (ui_error_t(*)(void *, struct ui_dom_node *, void *))0x1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    /* 8. All fields non-null with non-null user_data */
    part_model.user_data = (void *)1;
    rc = md3_tree_create(dummy_engine, &part_model, &ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_tree_destroy(ptree);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_tree_create(dummy_engine, NULL, &tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Tree expansion with shift */
  rc = md3_tree_set_node_expanded(tree, (void *)100, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_node_expanded(tree, (void *)101, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_node_expanded(tree, (void *)100, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Tree expansion */
  rc = md3_tree_set_node_expanded(NULL, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_expanded(tree, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_expanded(tree, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_node_expanded(tree, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_node_expanded(tree, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_node_expanded(tree, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 0; i < 128; ++i) {
    rc = md3_tree_set_node_expanded(tree, (void *)(size_t)(i + 1), 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_tree_set_node_expanded(tree, (void *)9999, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_is_node_expanded(NULL, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_is_node_expanded(tree, NULL, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_is_node_expanded(tree, (void *)1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_is_node_expanded(tree, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, i_val);
  rc = md3_tree_is_node_expanded(tree, (void *)9999, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);

  rc = md3_tree_toggle_node_expanded(NULL, (void *)1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_toggle_node_expanded(tree, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_toggle_node_expanded(tree, (void *)1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_set_indent(NULL, 10.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_indent(tree, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_get_indent(NULL, &f_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_get_indent(tree, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_guide_lines(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Tree selection */
  rc = md3_tree_select_node(NULL, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_select_node(tree, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_select_node(tree, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_set_multi_select(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_multi_select(tree, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, (void *)100, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, (void *)101, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_select_node(tree, (void *)100, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 0; i < 128; ++i) {
    rc = md3_tree_select_node(tree, (void *)(size_t)(i + 1), 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_tree_select_node(tree, (void *)9999, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_is_node_selected(NULL, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_is_node_selected(tree, NULL, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_is_node_selected(tree, (void *)1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_is_node_selected(tree, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, i_val);
  rc = md3_tree_is_node_selected(tree, (void *)9999, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);

  /* Tree checked state */
  rc = md3_tree_set_node_checked_state(NULL, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_checked_state(tree, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_checked_state(tree, (void *)1, -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_checked_state(tree, (void *)1, 3);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_node_checked_state(tree, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_set_node_checked_state(tree, (void *)1, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 1; i < 128; ++i) {
    rc = md3_tree_set_node_checked_state(tree, (void *)(size_t)(i + 1), 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_tree_set_node_checked_state(tree, (void *)9999, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_get_node_checked_state(NULL, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_get_node_checked_state(tree, NULL, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_get_node_checked_state(tree, (void *)1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_get_node_checked_state(tree, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, i_val);
  rc = md3_tree_get_node_checked_state(tree, (void *)9999, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);

  rc = md3_tree_set_virtual_scroll(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tree_destroy(tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 5. Tree Grid */
  rc = md3_tree_grid_create(dummy_engine, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tree_grid_create(dummy_engine, NULL, &tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  tg->datagrid = NULL;
  rc = md3_tree_grid_destroy(tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_grid_create(dummy_engine, NULL, &tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_column_count(NULL, 5);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_column_count(tg, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Tree Grid expansion */
  rc = md3_tree_grid_set_node_expanded(tg, (void *)100, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_node_expanded(tg, (void *)101, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_node_expanded(tg, (void *)100, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_grid_set_node_expanded(NULL, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_node_expanded(tg, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_node_expanded(tg, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_node_expanded(tg, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_node_expanded(tg, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_set_node_expanded(tg, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 0; i < 128; ++i) {
    rc = md3_tree_grid_set_node_expanded(tg, (void *)(size_t)(i + 1), 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_tree_grid_set_node_expanded(tg, (void *)9999, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_grid_is_node_expanded(NULL, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_is_node_expanded(tg, NULL, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_is_node_expanded(tg, (void *)1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_is_node_expanded(tg, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, i_val);
  rc = md3_tree_grid_is_node_expanded(tg, (void *)9999, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);

  /* Tree Grid row selection */
  rc = md3_tree_grid_select_row(tg, (void *)100, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_select_row(tg, (void *)101, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_select_row(tg, (void *)100, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_grid_select_row(NULL, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_select_row(tg, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_select_row(tg, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_select_row(tg, (void *)1, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_select_row(tg, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_tree_grid_select_row(tg, (void *)1, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (i = 0; i < 128; ++i) {
    rc = md3_tree_grid_select_row(tg, (void *)(size_t)(i + 1), 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_tree_grid_select_row(tg, (void *)9999, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_tree_grid_is_row_selected(NULL, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_is_row_selected(tg, NULL, &i_val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_is_row_selected(tg, (void *)1, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_is_row_selected(tg, (void *)1, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, i_val);
  rc = md3_tree_grid_is_row_selected(tg, (void *)9999, &i_val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, i_val);

  rc = md3_tree_grid_set_indent(NULL, 10.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_indent(tg, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_sticky_headers(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_zebra_shading(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_tree_grid_set_expressive(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_tree_grid_destroy(tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

TEST test_md3_tree_and_grid_mock_and_oom(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_tree *tree = NULL;
  struct md3_tree_grid *tg = NULL;
  ui_error_t rc;

  /* Mock 19: tree base create fails */
  g_md3_data_hierarchy_mock_fail = 19;
  rc = md3_tree_create(dummy_engine, NULL, &tree);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 20: tree base destroy fails */
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_tree_create(dummy_engine, NULL, &tree);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 20;
  rc = md3_tree_destroy(tree);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  /* Tree Grid datagrid base create fails */
  g_md3_data_hierarchy_mock_fail = 3;
  rc = md3_tree_grid_create(dummy_engine, NULL, &tg);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Tree Grid datagrid base destroy fails */
  g_md3_data_hierarchy_mock_fail = 0;
  rc = md3_tree_grid_create(dummy_engine, NULL, &tg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_data_hierarchy_mock_fail = 4;
  rc = md3_tree_grid_destroy(tg);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_data_hierarchy_mock_fail = 0;

  g_malloc_fail_countdown = 0;
  rc = md3_tree_create(dummy_engine, NULL, &tree);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  g_malloc_fail_countdown = 0;
  rc = md3_tree_grid_create(dummy_engine, NULL, &tg);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif
  PASS();
}

/**
 * @brief Test suite for Material 3 Tree and Tree Grid.
 */
SUITE(suite_md3_tree_grid) {
  RUN_TEST(test_md3_tree_lifecycle_and_features);
  RUN_TEST(test_md3_tree_grid_lifecycle_and_features);
  RUN_TEST(test_md3_tree_and_grid_branches);
  RUN_TEST(test_md3_tree_and_grid_mock_and_oom);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 Tree and Tree Grid unit tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(suite_md3_tree_grid);
  GREATEST_MAIN_END();
}
