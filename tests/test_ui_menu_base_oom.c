/**
 * @file test_ui_menu_base_oom.c
 * @brief Argument validation, OOM exhaustion, and fault-injection tests for
 * ui_menu_base.
 */

/* clang-format off */
#include "ui_test_greatest_oom.h"
#include "../include/ui_dom_node.h"
#include "../include/ui_error.h"
#include "../include/ui_menu_base.h"
#include "../include/ui_signal.h"
#include "../include/ui_overlay_director.h"
#include "../src/ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
/* clang-format on */

extern int g_malloc_fail_countdown;
extern int g_menu_mock_fail;
extern int g_menu_mock_attr_countdown;

static void test_menu_errors(void) {
  struct ui_menu_base *menu = NULL;
  struct ui_component *comp = NULL;

  struct ui_overlay_director *director = NULL;
  struct ui_dom_node *root = NULL;
  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_overlay_director_create(root, &director);

  assert(ui_menu_base_create(NULL) == UI_ERROR_INVALID_ARGUMENT);
  {
    ui_error_t rc_cleanup = ui_menu_base_destroy(NULL);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ui_menu_base_create(&menu);

  ui_menu_base_bind_active_index(NULL, NULL);
  ui_menu_base_bind_active_index(menu, NULL);

  assert(ui_menu_base_get_component(NULL, &comp) == UI_ERROR_INVALID_ARGUMENT);
  assert(ui_menu_base_get_component(menu, NULL) == UI_ERROR_INVALID_ARGUMENT);

  {
    int is_open;
    assert(ui_menu_base_is_open(NULL, &is_open) == UI_ERROR_INVALID_ARGUMENT);
    assert(ui_menu_base_is_open(menu, NULL) == UI_ERROR_INVALID_ARGUMENT);

    assert(ui_menu_base_open_at(NULL, director, 0, 0) ==
           UI_ERROR_INVALID_ARGUMENT);
    assert(ui_menu_base_open_at(menu, NULL, 0, 0) == UI_ERROR_INVALID_ARGUMENT);

    assert(ui_menu_base_close(NULL) == UI_ERROR_INVALID_ARGUMENT);
    ui_menu_base_close(menu);

    assert(ui_menu_base_add_item(NULL, NULL, NULL, NULL) ==
           UI_ERROR_INVALID_ARGUMENT);
    assert(ui_menu_base_add_item(menu, NULL, NULL, NULL) ==
           UI_ERROR_INVALID_ARGUMENT);
    assert(ui_menu_base_add_item(menu, "test", NULL, NULL) ==
           UI_ERROR_INVALID_ARGUMENT);

    assert(ui_menu_base_set_on_action(NULL, NULL, NULL) ==
           UI_ERROR_INVALID_ARGUMENT);

    {
      struct ui_event valid_ev;
      memset(&valid_ev, 0, sizeof(valid_ev));

      assert(ui_menu_base_intercept_context_menu(NULL, director, &valid_ev) ==
             UI_ERROR_INVALID_ARGUMENT);
      assert(ui_menu_base_intercept_context_menu(menu, NULL, &valid_ev) ==
             UI_ERROR_INVALID_ARGUMENT);
      assert(ui_menu_base_intercept_context_menu(menu, director, NULL) ==
             UI_ERROR_INVALID_ARGUMENT);

      assert(ui_menu_base_process_event(NULL, &valid_ev) ==
             UI_ERROR_INVALID_ARGUMENT);
      assert(ui_menu_base_process_event(menu, NULL) ==
             UI_ERROR_INVALID_ARGUMENT);

      ui_menu_base_bind_active_index(NULL, NULL);

      ui_menu_base_destroy(menu);
      ui_overlay_director_destroy(director);
      ui_dom_node_destroy(root);

#ifdef UI_TEST_MOCK_ALLOC
      {
        int i;
        for (i = 0; i < 5; i++) {
          ui_error_t rc_m = UI_ERROR_NONE;
          menu = NULL;
          g_malloc_fail_countdown = i;
          rc_m = ui_menu_base_create(&menu);
          g_malloc_fail_countdown = -1;
          if (rc_m == UI_ERROR_NONE && menu) {
            ui_menu_base_destroy(menu);
            menu = NULL;
          }
        }
      }
#endif
    }
  }
}

#ifdef UI_TEST_MOCK_ALLOC
static ui_error_t mock_fail_action(struct ui_menu_base *menu, const char *id,
                                   void *data) {
  if (menu) {
  }
  if (id) {
  }
  if (data) {
  }
  return UI_ERROR_UNKNOWN;
}

static void test_menu_mock_coverage(void) {
  struct ui_menu_base *menu = NULL, *sub = NULL;
  struct ui_dom_node *root = NULL, *n1 = NULL, *n2 = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_event ev;
  ui_error_t rc;

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_overlay_director_create(root, &director);

  g_menu_mock_fail = 1;
  rc = ui_menu_base_create(&menu);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  g_menu_mock_fail = 2;
  rc = ui_menu_base_create(&menu);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  g_menu_mock_fail = 3;
  rc = ui_menu_base_create(&menu);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  {
    int k;
    for (k = 0; k < 2; k++) {
      g_menu_mock_attr_countdown = k;
      rc = ui_menu_base_create(&menu);
      assert(rc != UI_ERROR_NONE);
      g_menu_mock_attr_countdown = -1;
    }
  }

  rc = ui_menu_base_create(&menu);
  assert(rc == UI_ERROR_NONE);
  rc = ui_menu_base_create(&sub);
  assert(rc == UI_ERROR_NONE);

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n1);
  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n2);

  {
    int k;
    for (k = 0; k < 7; k++) {
      struct ui_menu_base *empty_m = NULL;
      struct ui_dom_node *tmp_node = NULL;
      ui_menu_base_create(&empty_m);
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &tmp_node);
      g_menu_mock_attr_countdown = k;
      rc = ui_menu_base_add_item(empty_m, "item_fail", tmp_node, sub);
      if (rc != UI_ERROR_NONE) {
      }
      g_menu_mock_attr_countdown = -1;
      if (tmp_node && !tmp_node->parent) {
        ui_dom_node_destroy(tmp_node);
      }
      ui_menu_base_destroy(empty_m);
    }
  }

  {
    int cd;
    for (cd = 0; cd < 15; cd++) {
      struct ui_menu_base *m_cap = NULL;
      struct ui_dom_node *t1 = NULL, *t2 = NULL;
      ui_menu_base_create(&m_cap);
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &t1);
      ui_menu_base_add_item(m_cap, "init", t1, NULL);
      ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &t2);
      g_malloc_fail_countdown = cd;
      rc = ui_menu_base_add_item(m_cap, "target_oom", t2, NULL);
      g_malloc_fail_countdown = -1;
      if (t2 && !t2->parent) {
        ui_dom_node_destroy(t2);
      }
      ui_menu_base_destroy(m_cap);
    }
  }

  {
    struct ui_dom_node *tmp_node = NULL;
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &tmp_node);
    g_menu_mock_fail = 4;
    rc = ui_menu_base_add_item(menu, "item1", tmp_node, sub);
    assert(rc != UI_ERROR_NONE);
    g_menu_mock_fail = 0;
    ui_dom_node_destroy(tmp_node);
  }

  rc = ui_menu_base_add_item(menu, "item1", n1, sub);
  assert(rc == UI_ERROR_NONE);
  rc = ui_menu_base_add_item(sub, "sub_item", n2, NULL);
  assert(rc == UI_ERROR_NONE);

  g_menu_mock_fail = 1;
  rc = ui_menu_base_open_at(menu, director, 10, 10);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  g_menu_mock_fail = 5;
  rc = ui_menu_base_open_at(menu, director, 10, 10);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_open_at(menu, director, 10, 10);
  assert(rc == UI_ERROR_NONE);

  g_menu_mock_fail = 6;
  rc = ui_menu_base_close(menu);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_open_at(menu, director, 10, 10);
  assert(rc == UI_ERROR_NONE);

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;
  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  {
    int k;
    for (k = 0; k < 4; k++) {
      g_menu_mock_attr_countdown = k;
      rc = ui_menu_base_process_event(menu, &ev);
      assert(rc != UI_ERROR_NONE);
      g_menu_mock_attr_countdown = -1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_UP;
  {
    int k;
    for (k = 0; k < 4; k++) {
      g_menu_mock_attr_countdown = k;
      rc = ui_menu_base_process_event(menu, &ev);
      assert(rc != UI_ERROR_NONE);
      g_menu_mock_attr_countdown = -1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
  g_menu_mock_fail = 5;
  rc = ui_menu_base_process_event(menu, &ev);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_process_event(menu, &ev);
  assert(rc == UI_ERROR_NONE);

  ev.event_data.keyboard.key_code = UI_KEY_LEFT;
  g_menu_mock_fail = 6;
  rc = ui_menu_base_process_event(sub, &ev);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_process_event(sub, &ev);
  assert(rc == UI_ERROR_NONE);

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  g_menu_mock_fail = 5;
  rc = ui_menu_base_process_event(menu, &ev);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_process_event(menu, &ev);
  assert(rc == UI_ERROR_NONE);

  rc = ui_menu_base_open_at(sub, director, 20, 20);
  assert(rc == UI_ERROR_NONE);

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  rc = ui_menu_base_process_event(sub, &ev);
  assert(rc == UI_ERROR_NONE);

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  ui_menu_base_set_on_action(sub, mock_fail_action, NULL);
  rc = ui_menu_base_process_event(sub, &ev);
  assert(rc != UI_ERROR_NONE);

  ui_menu_base_set_on_action(sub, NULL, NULL);
  g_menu_mock_fail = 6;
  rc = ui_menu_base_process_event(sub, &ev);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_open_at(menu, director, 10, 10);
  assert(rc == UI_ERROR_NONE);
  rc = ui_menu_base_open_at(sub, director, 20, 20);
  assert(rc == UI_ERROR_NONE);
  g_menu_mock_fail = 6;
  rc = ui_menu_base_close(menu);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  rc = ui_menu_base_open_at(menu, director, 10, 10);
  assert(rc == UI_ERROR_NONE);

  ev.event_data.keyboard.key_code = UI_KEY_ESCAPE;
  g_menu_mock_fail = 6;
  rc = ui_menu_base_process_event(menu, &ev);
  assert(rc != UI_ERROR_NONE);
  g_menu_mock_fail = 0;

  {
    struct ui_menu_base *m2 = NULL, *s_a = NULL, *s_b = NULL;
    struct ui_dom_node *na = NULL, *nb = NULL;
    ui_menu_base_create(&m2);
    ui_menu_base_create(&s_a);
    ui_menu_base_create(&s_b);
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &na);
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &nb);
    ui_menu_base_add_item(m2, "ia", na, s_a);
    ui_menu_base_add_item(m2, "ib", nb, s_b);
    ui_menu_base_open_at(m2, director, 10, 10);
    ui_menu_base_open_at(s_a, director, 20, 20);
    ui_menu_base_open_at(s_b, director, 30, 30);
    g_menu_mock_fail = 6;
    rc = ui_menu_base_close(m2);
    assert(rc != UI_ERROR_NONE);
    g_menu_mock_fail = 0;
    ui_menu_base_destroy(s_b);
    ui_menu_base_destroy(s_a);
    ui_menu_base_destroy(m2);
  }

  ui_menu_base_destroy(sub);
  ui_menu_base_destroy(menu);
  ui_overlay_director_destroy(director);
  ui_dom_node_destroy(root);
}
#endif

static greatest_err_t sweep_menu_base_lifecycle(void *udata) {
  void *unused_udata = udata;
  struct ui_menu_base *menu = NULL;
  struct ui_dom_node *item_node = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t d_rc = UI_ERROR_NONE;

  udata = unused_udata;
  rc = ui_menu_base_create(&menu);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item_node);
  if (rc != UI_ERROR_NONE) {
    d_rc = ui_menu_base_destroy(menu);
    if (d_rc != UI_ERROR_NONE) {
      return GREATEST_ERR_FAILURE;
    }
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  rc = ui_menu_base_add_item(menu, "open_file", item_node, NULL);
  if (rc != UI_ERROR_NONE && item_node->parent == NULL) {
    d_rc = ui_dom_node_destroy(item_node);
    if (d_rc != UI_ERROR_NONE) {
      return GREATEST_ERR_FAILURE;
    }
  }
  d_rc = ui_menu_base_destroy(menu);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return UI_GREATEST_OOM_MAP_ERR(rc);
}

TEST test_menu_errors_and_oom_sweeps(void) {
  test_menu_errors();
#ifdef UI_TEST_MOCK_ALLOC
  UI_ASSERT_OOM_SWEEP(sweep_menu_base_lifecycle, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_menu_base_lifecycle, NULL, 0);
#endif
  PASS();
}

#ifdef UI_TEST_MOCK_ALLOC
TEST test_menu_mock_coverage_case(void) {
  test_menu_mock_coverage();
  PASS();
}
#endif

SUITE(ui_menu_base_oom_suite) {
  RUN_TEST(test_menu_errors_and_oom_sweeps);
#ifdef UI_TEST_MOCK_ALLOC
  RUN_TEST(test_menu_mock_coverage_case);
#endif
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_menu_base_oom_suite);
  GREATEST_MAIN_END();
}
