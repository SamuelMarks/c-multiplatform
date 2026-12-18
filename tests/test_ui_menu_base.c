/**
 * @file test_ui_menu_base.c
 * @brief Core lifecycle, cascading submenus, and keyboard navigation tests for
 * ui_menu_base.
 */

/* clang-format off */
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

static int g_test_failures = 0;

static void test_menu_missing_coverage(void) {
  struct ui_menu_base *menu = NULL;
  ui_menu_base_create(&menu);

  {
    struct ui_dom_node *root = NULL;
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
    {
      struct ui_overlay_director *director = NULL;
      ui_overlay_director_create(root, &director);

      {
        struct ui_event ev;
        memset(&ev, 0, sizeof(ev));
        ui_menu_base_process_event(menu, &ev);

        {
          struct ui_dom_node *node = NULL;
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
          {
#ifdef UI_TEST_MOCK_ALLOC
            int i;
            for (i = 0; i < 5; i++) {
              g_malloc_fail_countdown = i;
              ui_menu_base_add_item(menu, "test_id", node, NULL);
              g_malloc_fail_countdown = -1;
            }
#endif
            g_malloc_fail_countdown = -1;
            ui_menu_base_add_item(menu, NULL, node, NULL);
            if (node && !node->parent) {
              ui_dom_node_destroy(node);
            }

            {
              struct ui_signal *sig = NULL;
              union ui_signal_payload p;
              memset(&p, 0, sizeof(p));
              ui_signal_create(NULL, p, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
              ui_menu_base_bind_active_index(menu, sig);

              ui_menu_base_open_at(menu, director, 10, 10);
              ev.type = UI_EVENT_MOUSE_DOWN;
              ev.event_data.mouse.button = 2;
              ui_menu_base_intercept_context_menu(menu, director, &ev);

              {
                struct ui_menu_base *sub1 = NULL;
                struct ui_menu_base *sub2 = NULL;

                g_malloc_fail_countdown = -1;
                {
                  ui_error_t rc_cleanup = ui_signal_destroy(sig);
                  assert(rc_cleanup == UI_ERROR_NONE);
                }
                {
                  ui_error_t rc_cleanup = ui_menu_base_destroy(menu);
                  assert(rc_cleanup == UI_ERROR_NONE);
                }
                ui_menu_base_create(&menu);

                ui_menu_base_create(&sub1);
                ui_menu_base_create(&sub2);
                {
                  struct ui_dom_node *n1 = NULL, *n2 = NULL, *n3 = NULL;
                  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n1);
                  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n2);
                  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n3);
                  ui_menu_base_add_item(menu, "m_s1", n1, sub1);
                  ui_menu_base_add_item(sub1, "s1_s2", n2, sub2);
                  ui_menu_base_add_item(sub2, "s2_item", n3, NULL);
                  ui_menu_base_open_at(menu, director, 0, 0);
                  ev.type = UI_EVENT_KEY_DOWN;
                  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
                  ui_menu_base_process_event(menu, &ev);
                  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
                  ui_menu_base_process_event(menu, &ev);
                  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
                  ui_menu_base_process_event(sub1, &ev);
                  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
                  ui_menu_base_process_event(sub1, &ev);
                  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
                  ui_menu_base_process_event(sub2, &ev);
                  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
                  ui_menu_base_process_event(sub2, &ev);

                  {
                    ui_error_t rc_cleanup = ui_menu_base_destroy(sub2);
                    assert(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup = ui_menu_base_destroy(sub1);
                    assert(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup = ui_menu_base_destroy(menu);
                    assert(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_overlay_director_destroy(director);
                    assert(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup = ui_dom_node_destroy(root);
                    assert(rc_cleanup == UI_ERROR_NONE);
                  }
                }
              }
            }
          }
        }
      }
    }
  }
}

static int g_action_triggered = 0;
static char g_last_action_id[256];

#define EXPECT_EQ(expected, actual, msg)                                       \
  do {                                                                         \
    if ((expected) != (actual)) {                                              \
      printf("FAIL: %s (Expected %d, got %d) at %s:%d\n", msg,                 \
             (int)(expected), (int)(actual), __FILE__, __LINE__);              \
      g_test_failures++;                                                       \
    }                                                                          \
  } while (0)

static ui_error_t test_on_action(struct ui_menu_base *menu, const char *item_id,
                                 void *user_data) {
  if (menu) {
  }
  if (user_data) {
  }
  g_action_triggered++;
  if (item_id) {
#if defined(_MSC_VER)
    strcpy_s(g_last_action_id, sizeof(g_last_action_id), item_id);
#else
    UI_STRNCPY(g_last_action_id, sizeof(g_last_action_id), item_id,
               sizeof(g_last_action_id) - 1);
    g_last_action_id[sizeof(g_last_action_id) - 1] = '\0';
#endif
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}

static ui_error_t test_menu_creation_and_open(void) {
  struct ui_menu_base *menu = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_dom_node *root = NULL;
  struct ui_dom_node *item1 = NULL;
  ui_error_t rc;

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_overlay_director_create(root, &director);

  rc = ui_menu_base_create(&menu);
  EXPECT_EQ(UI_ERROR_NONE, rc, "create menu");

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item1);
  ui_menu_base_add_item(menu, "item1", item1, NULL);

  {
    int is_open = 0;
    ui_menu_base_is_open(menu, &is_open);
    EXPECT_EQ(0, is_open, "should be closed initially");
  }

  rc = ui_menu_base_open_at(menu, director, 100, 200);
  EXPECT_EQ(UI_ERROR_NONE, rc, "open menu");
  {
    int is_open = 0;
    ui_menu_base_is_open(menu, &is_open);
    EXPECT_EQ(1, is_open, "should be open");
  }

  rc = ui_menu_base_close(menu);
  EXPECT_EQ(UI_ERROR_NONE, rc, "close menu");
  {
    int is_open = 0;
    ui_menu_base_is_open(menu, &is_open);
    EXPECT_EQ(0, is_open, "should be closed");
  }

  {
    struct ui_component *comp;
    if (ui_menu_base_get_component(menu, &comp) != UI_ERROR_NONE)
      return UI_ERROR_NONE;
    EXPECT_EQ(1, comp != NULL, "component not null");
  }

  {
    struct ui_event context_ev;
    context_ev.type = UI_EVENT_MOUSE_DOWN;
    context_ev.event_data.mouse.button = 2;
    rc = ui_menu_base_intercept_context_menu(menu, director, &context_ev);
    EXPECT_EQ(UI_ERROR_NONE, rc, "intercept_context_menu");
  }

  {
    ui_error_t rc_cleanup = ui_menu_base_destroy(menu);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(root);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return UI_ERROR_NONE;
}

static ui_error_t test_menu_cascading(void) {
  struct ui_menu_base *main_menu = NULL;
  struct ui_menu_base *sub_menu = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_dom_node *root = NULL;
  struct ui_dom_node *item1 = NULL, *sub1 = NULL;
  struct ui_event ev;

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_overlay_director_create(root, &director);

  ui_menu_base_create(&main_menu);
  ui_menu_base_create(&sub_menu);

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &sub1);
  ui_menu_base_add_item(sub_menu, "sub1", sub1, NULL);

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item1);
  ui_menu_base_add_item(main_menu, "item1", item1, sub_menu);

  ui_menu_base_open_at(main_menu, director, 0, 0);

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_menu_base_process_event(main_menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
  ui_menu_base_process_event(main_menu, &ev);
  {
    int is_open = 0;
    ui_menu_base_is_open(sub_menu, &is_open);
    EXPECT_EQ(1, is_open, "submenu should be open");
  }

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_menu_base_process_event(main_menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_menu_base_process_event(main_menu, &ev);
  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
  ui_menu_base_process_event(main_menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_UP;
  ui_menu_base_process_event(main_menu, &ev);
  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
  ui_menu_base_process_event(main_menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_LEFT;
  ui_menu_base_process_event(sub_menu, &ev);
  {
    int is_open = 0;
    ui_menu_base_is_open(sub_menu, &is_open);
    EXPECT_EQ(0, is_open, "submenu should be closed directly");
  }

  ev.event_data.keyboard.key_code = UI_KEY_LEFT;
  ui_menu_base_process_event(main_menu, &ev);

  {
    ui_error_t rc_cleanup = ui_menu_base_destroy(main_menu);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_menu_base_destroy(sub_menu);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    struct ui_menu_base *m_first = NULL;
    struct ui_menu_base *m_second = NULL;
    struct ui_menu_base *shared_sub = NULL;
    struct ui_dom_node *n_first = NULL;
    struct ui_dom_node *n_second = NULL;
    ui_error_t rc_rep;
    rc_rep = ui_menu_base_create(&m_first);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_create(&m_second);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_create(&shared_sub);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n_first);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n_second);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_add_item(m_first, "first", n_first, shared_sub);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_add_item(m_second, "second", n_second, shared_sub);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_destroy(m_first);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_destroy(m_second);
    assert(rc_rep == UI_ERROR_NONE);
    rc_rep = ui_menu_base_destroy(shared_sub);
    assert(rc_rep == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(root);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return UI_ERROR_NONE;
}

static ui_error_t test_menu_keyboard_nav(void) {
  struct ui_menu_base *menu = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_dom_node *root = NULL;
  struct ui_dom_node *item1 = NULL, *item2 = NULL;
  struct ui_event ev;

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_overlay_director_create(root, &director);
  ui_menu_base_create(&menu);

  ui_menu_base_set_on_action(menu, test_on_action, NULL);

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item1);
  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item2);
  ui_menu_base_add_item(menu, "i1", item1, NULL);
  ui_menu_base_add_item(menu, "i2", item2, NULL);

  ui_menu_base_open_at(menu, director, 0, 0);

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;
  ev.event_data.keyboard.key_code = UI_KEY_DOWN;

  ui_menu_base_process_event(menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  g_action_triggered = 0;
  ui_menu_base_process_event(menu, &ev);

  EXPECT_EQ(1, g_action_triggered, "action triggered");
  EXPECT_EQ(0, strcmp(g_last_action_id, "i2"), "correct action id");
  {
    int is_open = 0;
    ui_menu_base_is_open(menu, &is_open);
    EXPECT_EQ(0, is_open, "menu auto-closed");
  }

  {
    ui_error_t rc_cleanup = ui_menu_base_destroy(menu);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(root);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return UI_ERROR_NONE;
}

static void test_menu_missing_branches(void) {
  struct ui_menu_base *menu = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_dom_node *root = NULL;
  struct ui_dom_node *item1 = NULL;
  struct ui_event ev;

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_overlay_director_create(root, &director);
  ui_menu_base_create(&menu);

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item1);
  ui_menu_base_add_item(menu, "i1", item1, NULL);

  ui_menu_base_open_at(menu, director, 0, 0);

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;

  ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
  ui_menu_base_process_event(menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  ui_menu_base_process_event(menu, &ev);

  ev.type = UI_EVENT_KEY_UP;
  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  ui_menu_base_process_event(menu, &ev);
  ev.type = UI_EVENT_KEY_DOWN;

  ui_menu_base_close(menu);
  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_menu_base_process_event(menu, &ev);
  ui_menu_base_open_at(menu, director, 0, 0);

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_menu_base_process_event(menu, &ev);
  ui_menu_base_process_event(menu, &ev);
  ev.event_data.keyboard.key_code = UI_KEY_UP;
  ui_menu_base_process_event(menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_ESCAPE;
  ui_menu_base_process_event(menu, &ev);

  ev.event_data.keyboard.key_code = UI_KEY_LEFT;
  ui_menu_base_process_event(menu, &ev);

  {
    struct ui_menu_base *empty_menu = NULL;
    ui_menu_base_create(&empty_menu);
    ui_menu_base_open_at(empty_menu, director, 0, 0);
    ev.type = UI_EVENT_KEY_DOWN;
    ev.event_data.keyboard.key_code = UI_KEY_DOWN;
    ui_menu_base_process_event(empty_menu, &ev);
    ui_menu_base_destroy(empty_menu);

    {
      struct ui_menu_base *sub = NULL;
      ui_menu_base_create(&sub);

      ui_menu_base_open_at(menu, director, 0, 0);

      ev.type = UI_EVENT_KEY_UP;
      ev.event_data.keyboard.key_code = UI_KEY_ENTER;
      ui_menu_base_process_event(menu, &ev);
      ev.type = UI_EVENT_KEY_DOWN;

      ev.event_data.keyboard.key_code = UI_KEY_DOWN;
      ui_menu_base_process_event(menu, &ev);
      ev.event_data.keyboard.key_code = UI_KEY_DOWN;
      ui_menu_base_process_event(menu, &ev);
      ev.event_data.keyboard.key_code = UI_KEY_UP;
      ui_menu_base_process_event(menu, &ev);

      ui_menu_base_close(menu);
      ui_menu_base_open_at(menu, director, 0, 0);

      ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
      ui_menu_base_process_event(menu, &ev);

      ev.event_data.keyboard.key_code = UI_KEY_ENTER;
      ui_menu_base_process_event(menu, &ev);

      {
        struct ui_dom_node *item2 = NULL;
        ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item2);
        ui_menu_base_add_item(menu, "i2", item2, sub);

        ui_menu_base_open_at(menu, director, 0, 0);
        ui_menu_base_open_at(menu, director, 0, 0);
        ev.type = UI_EVENT_KEY_DOWN;
        ev.event_data.keyboard.key_code = UI_KEY_DOWN;
        ui_menu_base_process_event(menu, &ev);
        ev.event_data.keyboard.key_code = UI_KEY_DOWN;
        ui_menu_base_process_event(menu, &ev);
        ev.event_data.keyboard.key_code = UI_KEY_ENTER;
        ui_menu_base_process_event(menu, &ev);

        ui_menu_base_close(menu);
        ui_menu_base_open_at(menu, director, 0, 0);
        ev.event_data.keyboard.key_code = UI_KEY_ESCAPE;
        ui_menu_base_process_event(menu, &ev);

        ui_menu_base_open_at(menu, director, 0, 0);
        ev.event_data.keyboard.key_code = 'x';
        ui_menu_base_process_event(menu, &ev);

        {
          struct ui_dom_node *dummy1 = NULL, *dummy2 = NULL, *dummy3 = NULL;
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dummy1);
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dummy2);
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dummy3);
          ui_menu_base_add_item(menu, "dummy1", dummy1, NULL);
          ui_menu_base_add_item(menu, "dummy2", dummy2, NULL);
          ui_menu_base_add_item(menu, "dummy3", dummy3, NULL);

          ui_menu_base_open_at(menu, director, 0, 0);

          ev.event_data.keyboard.key_code = UI_KEY_DOWN;
          ui_menu_base_process_event(menu, &ev);
          ev.event_data.keyboard.key_code = UI_KEY_DOWN;
          ui_menu_base_process_event(menu, &ev);
          ev.event_data.keyboard.key_code = UI_KEY_UP;
          ui_menu_base_process_event(menu, &ev);

          ui_menu_base_close(menu);
          ui_menu_base_open_at(menu, director, 0, 0);

          ev.event_data.keyboard.key_code = UI_KEY_DOWN;
          ui_menu_base_process_event(menu, &ev);
          ev.event_data.keyboard.key_code = UI_KEY_SPACE;
          ui_menu_base_process_event(menu, &ev);

          ev.event_data.keyboard.key_code = UI_KEY_DOWN;
          ui_menu_base_process_event(menu, &ev);
          ev.event_data.keyboard.key_code = UI_KEY_SPACE;
          ui_menu_base_process_event(menu, &ev);

          ui_menu_base_open_at(menu, director, 0, 0);
          ev.type = UI_EVENT_MOUSE_DOWN;
          ev.event_data.mouse.button = 2;
          ui_menu_base_intercept_context_menu(menu, director, &ev);

          ui_menu_base_open_at(menu, director, 0, 0);

          ev.type = UI_EVENT_KEY_DOWN;
          ev.event_data.keyboard.key_code = UI_KEY_RIGHT;
          ui_menu_base_process_event(menu, &ev);
          ev.event_data.keyboard.key_code = UI_KEY_ENTER;
          ui_menu_base_process_event(menu, &ev);

          {
            ui_error_t rc_cleanup = ui_menu_base_destroy(menu);
            assert(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_menu_base_destroy(sub);
            assert(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
            assert(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_dom_node_destroy(root);
            assert(rc_cleanup == UI_ERROR_NONE);
          }
        }
      }
    }
  }
}

int main(void) {
  printf("Running ui_menu_base tests...\n");

  test_menu_missing_coverage();
  test_menu_creation_and_open();
  test_menu_cascading();
  test_menu_keyboard_nav();
  test_menu_missing_branches();

  if (g_test_failures > 0) {
    printf("FAILED: %d tests failed.\n", g_test_failures);
    return 1;
  }
  printf("SUCCESS: All tests passed.\n");
  return 0;
}
