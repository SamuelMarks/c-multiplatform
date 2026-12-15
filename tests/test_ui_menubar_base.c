/**
 * @file test_ui_menubar_base.c
 * @brief Unit tests for ui_menubar_base.
 */
/* clang-format off */
#include "ui_menubar_base.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_menubar_mock_fail;
extern int g_malloc_fail_countdown;

/**
 * @brief Tests normal menubar creation, item appending, and borrowed item
 * detachment on destroy.
 *
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t test_menubar_base(void) {
  struct ui_menubar_base *menubar = NULL;
  struct ui_component *menu_item = NULL;
  ui_error_t err = UI_ERROR_NONE;
  const char *attr_val = NULL;

  err = ui_menubar_base_create(&menubar);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "ui_menubar_base_create failed\n");
    exit(1);
  }

  err = ui_dom_node_get_attribute(menubar->base.shadow_root, "role", &attr_val);
  if (err != UI_ERROR_NONE || strcmp(attr_val, "menubar") != 0) {
    fprintf(stderr, "menubar role not set correctly\n");
    exit(1);
  }

  err = ui_component_create(&menu_item);
  assert(err == UI_ERROR_NONE);
  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &menu_item->shadow_root);
  assert(err == UI_ERROR_NONE);
  err = ui_dom_node_set_tag_name(menu_item->shadow_root, "ui-menu-item");
  assert(err == UI_ERROR_NONE);

  err = ui_menubar_base_append_item(menubar, menu_item);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "ui_menubar_base_append_item failed\n");
    exit(1);
  }

  if (menubar->base.shadow_root->first_child != menu_item->shadow_root) {
    fprintf(stderr, "menu item not appended correctly\n");
    exit(1);
  }

  err = ui_menubar_base_destroy(menubar);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  assert(menu_item->shadow_root != NULL);
  assert(menu_item->shadow_root->parent == NULL);

  err = ui_component_destroy(menu_item);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Tests invalid arguments, OOM paths, and mock teardown failure paths.
 *
 * @return 0 on success.
 */
static int test_edge_cases(void) {
  struct ui_menubar_base *menubar = NULL;
  struct ui_component item;
  int i = 0;
  ui_error_t err = UI_ERROR_NONE;

  memset(&item, 0, sizeof(item));

  err = ui_menubar_base_create(NULL);
  assert(err == UI_ERROR_INVALID_ARGUMENT);
  err = ui_menubar_base_destroy(NULL);
  assert(err == UI_ERROR_INVALID_ARGUMENT);
  err = ui_menubar_base_append_item(NULL, &item);
  assert(err == UI_ERROR_INVALID_ARGUMENT);
  err = ui_menubar_base_append_item((struct ui_menubar_base *)&item, NULL);
  assert(err == UI_ERROR_INVALID_ARGUMENT);
  err = ui_menubar_base_bind_active_index(NULL, NULL);
  assert(err == UI_ERROR_INVALID_ARGUMENT);

  err = ui_menubar_base_create(&menubar);
  assert(err == UI_ERROR_NONE);
  err = ui_menubar_base_bind_active_index(menubar, (struct ui_signal *)1);
  assert(err == UI_ERROR_NONE);
  err = ui_menubar_base_destroy(menubar);
  assert(err == UI_ERROR_NONE);

  for (i = 0; i < 15; i++) {
    g_malloc_fail_countdown = i;
    err = ui_menubar_base_create(&menubar);
    if (err == UI_ERROR_NONE) {
      g_malloc_fail_countdown = -1;
      err = ui_menubar_base_destroy(menubar);
      assert(err == UI_ERROR_NONE);
    }
  }
  g_malloc_fail_countdown = -1;

#ifdef UI_TEST_MOCK_ALLOC
  {
    g_menubar_mock_fail = 1;
    g_malloc_fail_countdown = 1;
    err = ui_menubar_base_create(&menubar);
    assert(err == UI_ERROR_OUT_OF_MEMORY);
    g_menubar_mock_fail = 0;
    g_malloc_fail_countdown = -1;

    err = ui_menubar_base_create(&menubar);
    assert(err == UI_ERROR_NONE);
    g_menubar_mock_fail = 1;
    err = ui_menubar_base_destroy(menubar);
    assert(err == UI_ERROR_UNKNOWN);
    g_menubar_mock_fail = 0;
  }
#endif
  return 0;
}

/**
 * @brief Entry point for ui_menubar_base unit tests.
 *
 * @return 0 on success, non-zero on failure.
 */
int main(void) {
  ui_error_t rc = test_menubar_base();
  assert(rc == UI_ERROR_NONE);
  if (test_edge_cases() != 0) {
    return 1;
  }
  printf("test_ui_menubar_base passed\n");
  return 0;
}
