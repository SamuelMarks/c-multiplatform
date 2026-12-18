/**
 * @file test_ui_drag_drop_targets.c
 * @brief Unit tests for ui_drag_drop target hit-testing, bounding boxes, and
 * edge branches.
 */

/* clang-format off */
#include <assert.h>
#include "ui_drag_drop.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

static void test_missing_coverage(void) {
  struct ui_event ev = {0};
  struct ui_drag_item d_item = {0};
  struct ui_drag_list d_list_v = {0};
  struct ui_drag_item dummy_item = {0};
  struct ui_drag_list d_list_v_empty = {0};
  struct ui_drag_list d_list_invalid = {0};
  struct ui_drag_drop_context *d_ctx;
  struct ui_drag_drop_context *d_ctx_empty;
  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&d_ctx_empty);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  assert(ui_drag_drop_destroy(d_ctx_empty) == UI_ERROR_NONE);

  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&d_ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_v_empty.list_id = 2;
  d_list_v_empty.x = 200;
  d_list_v_empty.y = 200;
  d_list_v_empty.width = 100;
  d_list_v_empty.height = 100;
  d_list_v_empty.orientation = UI_DRAG_LIST_ORIENTATION_VERTICAL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_v_empty);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_invalid.item_count = 1;
  d_list_invalid.items = NULL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  d_list_invalid.item_count = 0;
  d_list_invalid.items = &dummy_item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  d_list_invalid.item_count = 1;
  d_list_invalid.items = &dummy_item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_v.list_id = 1;
  d_list_v.x = 0;
  d_list_v.y = 0;
  d_list_v.width = 100;
  d_list_v.height = 100;
  d_list_v.orientation = UI_DRAG_LIST_ORIENTATION_VERTICAL;
  d_item.item_id = 100;
  d_item.x = 0;
  d_item.y = 0;
  d_item.width = 10;
  d_item.height = 10;
  d_list_v.items = &d_item;
  d_list_v.item_count = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_v);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.x = 250;
  ev.event_data.mouse.y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* PENDING */
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 5;
  ev.event_data.mouse.y = 5;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  /* AGAIN -> early return */
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 5;
  ev.event_data.mouse.y = 5;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Start drag */
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 50;
  ev.event_data.mouse.y = 50;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Move to nowhere (x=900) to hit update_placeholder return */
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 900;
  ev.event_data.mouse.y = 900;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Missing item -> early return at bottom */
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 250;
  ev.event_data.mouse.y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 900;
  ev.event_data.mouse.y = 900;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = (enum ui_event_type)999;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  ev.event_data.touch.points[0].x = 250;
  ev.event_data.touch.points[0].y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.type = UI_EVENT_TOUCH_MOVE;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.type = UI_EVENT_TOUCH_END;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.type = UI_EVENT_TOUCH_CANCEL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_TOUCH_END;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 2;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  assert(ui_drag_drop_destroy(d_ctx) == UI_ERROR_NONE);
}

static void test_dragged_item_idle(void) {
  struct ui_drag_list d_list_h_empty = {0};
  struct ui_drag_item dummy_item = {0};
  struct ui_drag_list d_list_v_empty = {0};
  struct ui_drag_list d_list_invalid = {0};
  int i, s, x, y;
  struct ui_drag_drop_context *d_ctx;
  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&d_ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_drag_drop_get_dragged_item(d_ctx, &i, &s, &x, &y);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  d_list_v_empty.list_id = 2;
  d_list_v_empty.x = 200;
  d_list_v_empty.y = 200;
  d_list_v_empty.width = 100;
  d_list_v_empty.height = 100;
  d_list_v_empty.orientation = UI_DRAG_LIST_ORIENTATION_VERTICAL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_v_empty);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_invalid.item_count = 1;
  d_list_invalid.items = NULL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  d_list_invalid.item_count = 0;
  d_list_invalid.items = &dummy_item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  d_list_invalid.item_count = 1;
  d_list_invalid.items = &dummy_item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_h_empty.list_id = 3;
  d_list_h_empty.x = 400;
  d_list_h_empty.y = 400;
  d_list_h_empty.width = 100;
  d_list_h_empty.height = 100;
  d_list_h_empty.orientation = UI_DRAG_LIST_ORIENTATION_HORIZONTAL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_h_empty);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  assert(ui_drag_drop_destroy(d_ctx) == UI_ERROR_NONE);
}

static void test_drag_drop_coverage(void) {
  struct ui_event m_ev = {0};
  struct ui_drag_item d_item = {0};
  struct ui_drag_list d_list_v = {0};
  struct ui_drag_list d_list_h_empty = {0};
  struct ui_drag_item dummy_item = {0};
  struct ui_drag_list d_list_v_empty = {0};
  struct ui_drag_list d_list_invalid = {0};
  struct ui_drag_drop_context *d_ctx;
  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&d_ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_v_empty.list_id = 2;
  d_list_v_empty.x = 200;
  d_list_v_empty.y = 200;
  d_list_v_empty.width = 100;
  d_list_v_empty.height = 100;
  d_list_v_empty.orientation = UI_DRAG_LIST_ORIENTATION_VERTICAL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_v_empty);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_invalid.item_count = 1;
  d_list_invalid.items = NULL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  d_list_invalid.item_count = 0;
  d_list_invalid.items = &dummy_item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  d_list_invalid.item_count = 1;
  d_list_invalid.items = &dummy_item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_invalid);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_h_empty.list_id = 3;
  d_list_h_empty.x = 400;
  d_list_h_empty.y = 400;
  d_list_h_empty.width = 100;
  d_list_h_empty.height = 100;
  d_list_h_empty.orientation = UI_DRAG_LIST_ORIENTATION_HORIZONTAL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_h_empty);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  d_list_v.list_id = 1;
  d_list_v.x = 0;
  d_list_v.y = 0;
  d_list_v.width = 100;
  d_list_v.height = 100;
  d_list_v.orientation = UI_DRAG_LIST_ORIENTATION_VERTICAL;
  d_item.item_id = 100;
  d_item.x = 0;
  d_item.y = 0;
  d_item.width = 10;
  d_item.height = 10;
  d_list_v.items = &d_item;
  d_list_v.item_count = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(d_ctx, &d_list_v);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  m_ev.type = UI_EVENT_MOUSE_DOWN;
  m_ev.event_data.mouse.x = 5;
  m_ev.event_data.mouse.y = 5;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &m_ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  m_ev.type = UI_EVENT_MOUSE_MOVE;
  m_ev.event_data.mouse.x = 250;
  m_ev.event_data.mouse.y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &m_ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  m_ev.event_data.mouse.x = 450;
  m_ev.event_data.mouse.y = 450;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &m_ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  m_ev.type = UI_EVENT_MOUSE_UP;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &m_ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Mouse down without move */
  m_ev.type = UI_EVENT_MOUSE_DOWN;
  m_ev.event_data.mouse.x = 5;
  m_ev.event_data.mouse.y = 5;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(d_ctx, &m_ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  assert(ui_drag_drop_destroy(d_ctx) == UI_ERROR_NONE);
}

static void test_extra_branches(void) {
  struct ui_drag_drop_context *ctx = NULL;
  struct ui_drag_list list;
  struct ui_drag_item item;
  struct ui_event ev;
  int drop_item_id, drop_from_list, drop_to_list, drop_to_index;
  int dropped = 0;

  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&list, 0, sizeof(list));
  list.item_count = 1;
  item.item_id = 99;
  list.items = &item;
  g_malloc_fail_countdown = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  g_malloc_fail_countdown = -1;

  memset(&list, 0, sizeof(list));
  list.x = 0;
  list.y = 0;
  list.width = 200;
  list.height = 200;
  list.item_count = 1;
  item.item_id = 1;
  item.x = 10;
  item.y = 10;
  item.width = 100;
  item.height = 100;
  list.items = &item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 20;
  ev.event_data.mouse.y = 200;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 200;
  ev.event_data.mouse.y = 20;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 200;
  ev.event_data.mouse.y = 200;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.button = 1;
  ev.event_data.mouse.x = 20;
  ev.event_data.mouse.y = 20;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.x = 30;
  ev.event_data.mouse.y = 30;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_get_drop_event(
        ctx, &dropped, &drop_item_id, &drop_from_list, &drop_to_list,
        &drop_to_index);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_drop_event(
        NULL, &dropped, &drop_item_id, &drop_from_list, &drop_to_list,
        &drop_to_index);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_destroy(ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
}

static void test_bounds_exhaustive(void) {
  struct ui_drag_drop_context *ctx = NULL;
  struct ui_drag_list list;
  struct ui_drag_item item;
  struct ui_event ev;

  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&list, 0, sizeof(list));
  list.x = 100;
  list.y = 100;
  list.width = 100;
  list.height = 100;
  list.item_count = 1;
  item.item_id = 1;
  item.x = 110;
  item.y = 110;
  item.width = 50;
  item.height = 50;
  list.items = &item;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  list.items = NULL;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;

  ev.event_data.mouse.x = 105;
  ev.event_data.mouse.y = 120;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 165;
  ev.event_data.mouse.y = 120;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 120;
  ev.event_data.mouse.y = 105;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 120;
  ev.event_data.mouse.y = 165;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 120;
  ev.event_data.mouse.y = 120;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.x = 120;
  ev.event_data.mouse.y = 120;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 500;
  ev.event_data.mouse.y = 500;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = -1000;
  ev.event_data.mouse.y = 150;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 1000;
  ev.event_data.mouse.y = 150;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 150;
  ev.event_data.mouse.y = -1000;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.event_data.mouse.x = 150;
  ev.event_data.mouse.y = 1000;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_TOUCH_CANCEL;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 120;
  ev.event_data.mouse.y = 120;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 120;
  ev.event_data.mouse.y = 120;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  ev.type = UI_EVENT_TOUCH_MOVE;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  ev.event_data.touch.points[0].x = 150;
  ev.event_data.touch.points[0].y = 150;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, NULL);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_destroy(ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
}

int main(void) {
  test_missing_coverage();
  test_extra_branches();
  test_bounds_exhaustive();
  test_drag_drop_coverage();
  test_dragged_item_idle();

  printf("test_ui_drag_drop_targets passed.\n");
  return 0;
}
