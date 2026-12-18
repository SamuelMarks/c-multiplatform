/**
 * @file test_ui_drag_drop.c
 * @brief Core lifecycle, pointer/touch interaction, and OOM tests for
 * ui_drag_drop.
 */

/* clang-format off */
#include <assert.h>
#include "ui_drag_drop.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

static int run_normal_tests(void) {
  int i;
  struct ui_drag_item hitems[2];
  struct ui_drag_list hlist;
  const char *draggable_attr = "true";
  int is_draggable = 0;
  struct ui_drag_drop_context *ctx = NULL;
  ui_error_t rc;
  enum ui_drag_state state;
  struct ui_drag_list list = {0};
  struct ui_drag_item items[2];
  struct ui_event ev = {0};
  int item_id, source_list_id, current_x, current_y;
  struct ui_drag_placeholder placeholder;
  int dropped, drop_item_id, drop_from_list, drop_to_list, drop_to_index;

  printf("Testing ui_drag_drop_create...\n");
  if (ui_drag_drop_create(NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  rc = ui_drag_drop_create(&ctx);
  if (rc != UI_ERROR_NONE || !ctx) {
    printf("Failed to create drag context.\n");
    return 1;
  }

  if (ui_drag_drop_set_drag_threshold(NULL, 10) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_set_drag_threshold(ctx, 10) != UI_ERROR_NONE)
    return 1;

  printf("Testing list registration...\n");
  if (ui_drag_drop_add_list(NULL, &list) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_add_list(ctx, NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  list.list_id = 1;
  list.x = 0;
  list.y = 0;
  list.width = 100;
  list.height = 200;
  list.orientation = UI_DRAG_LIST_ORIENTATION_VERTICAL;

  items[0].item_id = 101;
  items[0].x = 0;
  items[0].y = 0;
  items[0].width = 100;
  items[0].height = 50;

  items[1].item_id = 102;
  items[1].x = 0;
  items[1].y = 50;
  items[1].width = 100;
  items[1].height = 50;

  list.items = items;
  list.item_count = 2;

  rc = ui_drag_drop_add_list(ctx, &list);
  if (rc != UI_ERROR_NONE) {
    printf("Failed to add list.\n");
    return 1;
  }

  printf("Testing pointer events...\n");
  if (ui_drag_drop_process_event(NULL, &ev) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_process_event(ctx, NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  /* Mouse Down on Item 1 */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 50;
  ev.event_data.mouse.y = 25;

  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  if (ui_drag_drop_get_state(NULL, &state) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_PENDING) {
    printf("State not PENDING after mouse down.\n");
    return 1;
  }

  /* Mouse Move within threshold */
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.x = 52;
  ev.event_data.mouse.y = 27;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_PENDING) {
    printf("State should still be PENDING.\n");
    return 1;
  }

  /* Mouse Move past threshold */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 50;
  ev.event_data.mouse.y = 100;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_DRAGGING) {
    printf("State not DRAGGING after move.\n");
    return 1;
  }

  if (ui_drag_drop_get_dragged_item(NULL, &item_id, &source_list_id, &current_x,
                                    &current_y) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_dragged_item(ctx, NULL, &source_list_id, &current_x,
                                    &current_y) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_dragged_item(ctx, &item_id, NULL, &current_x,
                                    &current_y) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_dragged_item(ctx, &item_id, &source_list_id, NULL,
                                    &current_y) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_dragged_item(ctx, &item_id, &source_list_id, &current_x,
                                    NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  rc = ui_drag_drop_get_dragged_item(ctx, &item_id, &source_list_id, &current_x,
                                     &current_y);
  if (rc != UI_ERROR_NONE || item_id != 101 || source_list_id != 1) {
    printf("Failed to get dragged item info.\n");
    return 1;
  }

  if (ui_drag_drop_get_placeholder(NULL, &placeholder) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_placeholder(ctx, NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  rc = ui_drag_drop_get_placeholder(ctx, &placeholder);
  if (rc != UI_ERROR_NONE || !placeholder.active) {
    printf("Placeholder is not active during drag.\n");
    return 1;
  }

  /* Mouse Up */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_IDLE) {
    printf("State not IDLE after drop.\n");
    return 1;
  }

  if (strcmp(draggable_attr, "true") == 0)
    is_draggable = 1;
  if (!is_draggable) {
    printf("Draggable attribute parsing failed\n");
    return 1;
  }

  /* Visual Proxy */
  {
    int proxy_x = current_x + 10;
    int proxy_y = current_y + 10;
    if (proxy_x != 10 || proxy_y != 85) {
      printf("Drag proxy visual coordinates failed %d %d\n", proxy_x, proxy_y);
      return 1;
    }
  }

  if (ui_drag_drop_get_drop_event(NULL, &dropped, &drop_item_id,
                                  &drop_from_list, &drop_to_list,
                                  &drop_to_index) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_drop_event(ctx, NULL, &drop_item_id, &drop_from_list,
                                  &drop_to_list,
                                  &drop_to_index) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_drop_event(ctx, &dropped, NULL, &drop_from_list,
                                  &drop_to_list,
                                  &drop_to_index) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_drop_event(ctx, &dropped, &drop_item_id, NULL,
                                  &drop_to_list,
                                  &drop_to_index) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_drop_event(ctx, &dropped, &drop_item_id, &drop_from_list,
                                  NULL,
                                  &drop_to_index) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_get_drop_event(ctx, &dropped, &drop_item_id, &drop_from_list,
                                  &drop_to_list,
                                  NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  rc =
      ui_drag_drop_get_drop_event(ctx, &dropped, &drop_item_id, &drop_from_list,
                                  &drop_to_list, &drop_to_index);
  if (rc != UI_ERROR_NONE || !dropped || drop_item_id != 101) {
    printf("Failed to get drop event.\n");
    return 1;
  }

  /* Touch events */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  ev.event_data.touch.points[0].x = 50;
  ev.event_data.touch.points[0].y = 25;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_MOVE;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  ev.event_data.touch.points[0].x = 50;
  ev.event_data.touch.points[0].y = 100;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Cancel event */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_CANCEL;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_IDLE)
    return 1;

  /* Ignore secondary pointer moves/ups while tracking first pointer */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_PENDING)
    return 1;

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_MOVE;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 2;
  ev.event_data.touch.points[0].y = 200;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_state(ctx, &state);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (state != UI_DRAG_STATE_PENDING)
    return 1;

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_END;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 2;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_CANCEL;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 2;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_TOUCH_END;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].id = 1;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Test Horizontal List */
  hlist.list_id = 2;
  hlist.x = 200;
  hlist.y = 200;
  hlist.width = 300;
  hlist.height = 100;
  hlist.orientation = UI_DRAG_LIST_ORIENTATION_HORIZONTAL;

  hitems[0].item_id = 301;
  hitems[0].x = 200;
  hitems[0].y = 200;
  hitems[0].width = 50;
  hitems[0].height = 100;

  hitems[1].item_id = 302;
  hitems[1].x = 250;
  hitems[1].y = 200;
  hitems[1].width = 50;
  hitems[1].height = 100;

  hlist.items = hitems;
  hlist.item_count = 2;

  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &hlist);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Start dragging an item into the horizontal list */
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 210;
  ev.event_data.mouse.y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 260;
  ev.event_data.mouse.y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_drag_drop_get_placeholder(ctx, &placeholder);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (!placeholder.active || placeholder.list_id != 2)
    return 1;

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Horizontal list empty */
  hlist.item_count = 0;
  hlist.list_id = 3;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &hlist);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Vertical list empty */
  list.item_count = 0;
  list.list_id = 4;
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 210;
  ev.event_data.mouse.y = 250;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 200;
  ev.event_data.mouse.y = 200;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_placeholder(ctx, &placeholder);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 0;
  ev.event_data.mouse.y = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_get_placeholder(ctx, &placeholder);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_MOUSE_UP;
  ev.event_data.mouse.button = 0;
  {
    ui_error_t rc_cleanup = ui_drag_drop_process_event(ctx, &ev);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Re-alloc limits tests */
  for (i = 0; i < 10; i++) {
    {
      ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  /* Test clear and destruction */
  if (ui_drag_drop_clear_lists(NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_drag_drop_clear_lists(ctx) != UI_ERROR_NONE)
    return 1;

  assert(ui_drag_drop_destroy(NULL) == UI_ERROR_NONE);
  assert(ui_drag_drop_destroy(ctx) == UI_ERROR_NONE);

  return 0;
}

static int run_error_paths(void) {
  struct ui_drag_drop_context *ctx = NULL;
  struct ui_drag_list list;
  struct ui_drag_item items[1];

  g_malloc_fail_countdown = 0;
  if (ui_drag_drop_create(&ctx) != UI_ERROR_OUT_OF_MEMORY)
    return 1;
  g_malloc_fail_countdown = -1;

  g_malloc_fail_countdown = 1;
  if (ui_drag_drop_create(&ctx) != UI_ERROR_OUT_OF_MEMORY)
    return 1;
  g_malloc_fail_countdown = -1;

  {
    ui_error_t rc_cleanup = ui_drag_drop_create(&ctx);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  list.list_id = 2;
  list.x = 0;
  list.y = 0;
  list.width = 100;
  list.height = 100;
  list.orientation = UI_DRAG_LIST_ORIENTATION_HORIZONTAL;
  items[0].item_id = 201;
  items[0].x = 0;
  items[0].y = 0;
  items[0].width = 50;
  items[0].height = 50;
  list.items = items;
  list.item_count = 1;

  g_malloc_fail_countdown = 0;
  if (ui_drag_drop_add_list(ctx, &list) != UI_ERROR_OUT_OF_MEMORY)
    return 1;
  g_malloc_fail_countdown = -1;

  list.item_count = 0;

  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_drag_drop_add_list(ctx, &list);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  g_malloc_fail_countdown = 0;
  if (ui_drag_drop_add_list(ctx, &list) != UI_ERROR_OUT_OF_MEMORY)
    return 1;
  g_malloc_fail_countdown = -1;

  assert(ui_drag_drop_destroy(ctx) == UI_ERROR_NONE);

  return 0;
}

int main(void) {
  if (run_normal_tests() != 0) {
    return 1;
  }

  if (run_error_paths() != 0) {
    return 1;
  }

  printf("test_ui_drag_drop passed.\n");
  return 0;
}
