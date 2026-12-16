/* clang-format off */
#include "ui_chat_bubble_base.h"
#include "ui_arena.h"
#include "ui_error.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
/* clang-format on */

extern int g_chat_bubble_mock_fail;
#ifdef UI_TEST_MOCK_ALLOC
extern ui_error_t
ui_chat_bubble_base_mock_config(struct ui_chat_bubble_base *bubble,
                                int tail_placement);
#endif

#define FAIL()                                                                 \
  do {                                                                         \
    printf("Failed at line %d\n", __LINE__);                                   \
    return 1;                                                                  \
  } while (0)

extern int g_malloc_fail_countdown;

static void test_chat_bubble_mock_alloc_missing(void) {
  int i;
  for (i = 0; i < 10; i++) {
    struct ui_arena *arena;
    if (ui_arena_create(1024 * 16, &arena) == UI_ERROR_NONE) {
      struct ui_chat_bubble_base *bubble = NULL;
      struct ui_chat_bubble_config cfg = {0};
      g_malloc_fail_countdown = i;
      if (ui_chat_bubble_base_create(arena, &cfg, &bubble) == UI_ERROR_NONE) {
        {
          ui_error_t rc_cleanup = ui_chat_bubble_base_destroy(bubble);
          assert(rc_cleanup == UI_ERROR_NONE);
        }
      }
      {
        ui_error_t rc_cleanup = ui_arena_destroy(arena);
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }
  g_malloc_fail_countdown = -1;
}

static void test_chat_bubble_missing_branches(void) {
  /* Test 87: destroy without signal */
  {
    struct ui_arena *arena;
    {
      ui_error_t rc_cleanup = ui_arena_create(1024 * 16, &arena);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    {
      struct ui_chat_bubble_base *bubble = NULL;
      struct ui_chat_bubble_config cfg = {0};

      {
        ui_error_t rc_cleanup =
            ui_chat_bubble_base_create(arena, &cfg, &bubble);
        assert(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_chat_bubble_base_destroy(bubble);
        assert(rc_cleanup == UI_ERROR_NONE);
        rc_cleanup = ui_chat_bubble_base_destroy(bubble);
        assert(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_arena_destroy(arena);
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }
}

#ifdef UI_TEST_MOCK_ALLOC
static void test_chat_bubble_destroy_mock_fail(void) {
  struct ui_arena *arena_mock;
  struct ui_chat_bubble_base *bubble_mock;
  struct ui_chat_bubble_config cfg;
  ui_error_t rc;

  bubble_mock = NULL;
  memset(&cfg, 0, sizeof(cfg));

  rc = ui_arena_create(1024 * 16, &arena_mock);
  assert(rc == UI_ERROR_NONE);
  rc = ui_chat_bubble_base_create(arena_mock, &cfg, &bubble_mock);
  assert(rc == UI_ERROR_NONE);

  g_chat_bubble_mock_fail = 1;
  rc = ui_chat_bubble_base_destroy(bubble_mock);
  assert(rc == UI_ERROR_UNKNOWN);
  g_chat_bubble_mock_fail = 0;

  rc = ui_arena_destroy(arena_mock);
  assert(rc == UI_ERROR_NONE);
}
#endif

int main(void) {
  struct ui_arena *arena = NULL;
  struct ui_chat_bubble_base *bubble = NULL;
  struct ui_chat_bubble_base *dummy_bubble = NULL;
  struct ui_chat_bubble_config config;
  ui_error_t err;
  ui_signal_t *signal = NULL;
  struct ui_dom_rect raw_bounds;
  struct ui_dom_rect text_bounds;

  test_chat_bubble_missing_branches();
  test_chat_bubble_mock_alloc_missing();
#ifdef UI_TEST_MOCK_ALLOC
  test_chat_bubble_destroy_mock_fail();
#endif

  if (ui_arena_create(1024 * 16, &arena) != UI_ERROR_NONE) {
    FAIL();
  }

  config.tail_placement = UI_CHAT_BUBBLE_TAIL_BOTTOM_RIGHT;
  config.group_position = UI_CHAT_BUBBLE_GROUP_SINGLE;

  err = ui_chat_bubble_base_create(arena, &config, &bubble);
  if (err != UI_ERROR_NONE || bubble == NULL) {
    FAIL();
  }

  err = ui_chat_bubble_base_get_config_signal(bubble, &signal);
  if (err != UI_ERROR_NONE || signal == NULL) {
    FAIL();
  }

  /* Test 1: Calculate text bounds with a Right Tail */
  raw_bounds.x = 0;
  raw_bounds.y = 0;
  raw_bounds.width = 200;
  raw_bounds.height = 100;

  /* Expect:
     x = 0 + padding(12) = 12
     y = 0 + padding(12) = 12
     width = 200 - padding*2(24) - right_tail(10) = 166
     height = 100 - padding*2(24) = 76
  */
  err = ui_chat_bubble_base_calculate_text_bounds(bubble, &raw_bounds,
                                                  &text_bounds);
  if (err != UI_ERROR_NONE)
    FAIL();
  if (fabs(text_bounds.x - 12.0) > 0.01 ||
      fabs(text_bounds.width - 166.0) > 0.01)
    FAIL();

  /* Test 2: Calculate text bounds with a Left Tail */
  config.tail_placement = UI_CHAT_BUBBLE_TAIL_BOTTOM_LEFT;
  err = ui_chat_bubble_base_set_config(bubble, &config);
  if (err != UI_ERROR_NONE)
    FAIL();

  /* Expect:
     x = 0 + padding(12) + left_tail(10) = 22
     width = 200 - padding*2(24) - left_tail(10) = 166
  */
  err = ui_chat_bubble_base_calculate_text_bounds(bubble, &raw_bounds,
                                                  &text_bounds);
  if (err != UI_ERROR_NONE)
    FAIL();
  if (fabs(text_bounds.x - 22.0) > 0.01 ||
      fabs(text_bounds.width - 166.0) > 0.01)
    FAIL();

  /* Test 3: Calculate text bounds with No Tail */
  config.tail_placement = UI_CHAT_BUBBLE_TAIL_TOP_LEFT;
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_set_config(bubble, &config);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_calculate_text_bounds(
        bubble, &raw_bounds, &text_bounds);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  config.tail_placement = UI_CHAT_BUBBLE_TAIL_TOP_RIGHT;
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_set_config(bubble, &config);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_calculate_text_bounds(
        bubble, &raw_bounds, &text_bounds);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Set an invalid value using internal mock pattern to trigger default */
  {
#ifdef UI_TEST_MOCK_ALLOC
    if (ui_chat_bubble_base_mock_config(NULL, 100) != UI_ERROR_INVALID_ARGUMENT)
      FAIL();
    if (ui_chat_bubble_base_mock_config(bubble, 100) != UI_ERROR_NONE)
      FAIL();
    {
      ui_error_t rc_cleanup = ui_chat_bubble_base_calculate_text_bounds(
          bubble, &raw_bounds, &text_bounds);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (ui_chat_bubble_base_mock_config(
            bubble, UI_CHAT_BUBBLE_TAIL_TOP_RIGHT) != UI_ERROR_NONE)
      FAIL();
#endif
  }
  /* Test bounds checks for tail_placement and group_position */
  config.tail_placement = (enum ui_chat_bubble_tail_placement) - 1;
  if (ui_chat_bubble_base_set_config(bubble, &config) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  if (ui_chat_bubble_base_create(arena, &config, &dummy_bubble) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();

  config.tail_placement = (enum ui_chat_bubble_tail_placement)100;
  if (ui_chat_bubble_base_set_config(bubble, &config) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();

  config.tail_placement = UI_CHAT_BUBBLE_TAIL_NONE;
  config.group_position = (enum ui_chat_bubble_group_position) - 1;
  if (ui_chat_bubble_base_set_config(bubble, &config) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();

  config.group_position = (enum ui_chat_bubble_group_position)100;
  if (ui_chat_bubble_base_set_config(bubble, &config) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();

  config.group_position = UI_CHAT_BUBBLE_GROUP_SINGLE;
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_calculate_text_bounds(
        bubble, &raw_bounds, &text_bounds);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  config.tail_placement = UI_CHAT_BUBBLE_TAIL_NONE;
  err = ui_chat_bubble_base_set_config(bubble, &config);
  if (err != UI_ERROR_NONE)
    FAIL();

  /* Expect:
     x = 0 + padding(12) = 12
     width = 200 - padding*2(24) = 176
  */
  err = ui_chat_bubble_base_calculate_text_bounds(bubble, &raw_bounds,
                                                  &text_bounds);
  if (err != UI_ERROR_NONE)
    FAIL();
  if (fabs(text_bounds.x - 12.0) > 0.01 ||
      fabs(text_bounds.width - 176.0) > 0.01)
    FAIL();

  /* Test negative bounds clamping */
  raw_bounds.width = 1.0;
  raw_bounds.height = 1.0;
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_calculate_text_bounds(
        bubble, &raw_bounds, &text_bounds);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Test Invalid Arguments */
  if (ui_chat_bubble_base_create(NULL, &config, &bubble) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  if (ui_chat_bubble_base_create(arena, NULL, &bubble) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  if (ui_chat_bubble_base_create(arena, &config, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_destroy(NULL);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  if (ui_chat_bubble_base_set_config(NULL, &config) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  if (ui_chat_bubble_base_set_config(bubble, NULL) != UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  if (ui_chat_bubble_base_create(arena, NULL, &bubble) !=
      UI_ERROR_INVALID_ARGUMENT)
    FAIL();
  {
    ui_error_t rc_cleanup =
        ui_chat_bubble_base_get_config_signal(NULL, &signal);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_get_config_signal(bubble, NULL);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  {
    ui_error_t rc_cleanup = ui_chat_bubble_base_calculate_text_bounds(
        NULL, &raw_bounds, &text_bounds);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  {
    ui_error_t rc_cleanup =
        ui_chat_bubble_base_calculate_text_bounds(bubble, NULL, &text_bounds);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }
  {
    ui_error_t rc_cleanup =
        ui_chat_bubble_base_calculate_text_bounds(bubble, &raw_bounds, NULL);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  err = ui_chat_bubble_base_destroy(bubble);
  if (err != UI_ERROR_NONE) {
    FAIL();
  }

  /* Test Arena Allocation Failures */
#ifdef UI_TEST_MOCK_ALLOC
  {
    int i;
    for (i = 0; i < 20; i++) {
      struct ui_chat_bubble_base *temp_bubble = NULL;
      g_malloc_fail_countdown = i;
      err = ui_chat_bubble_base_create(arena, &config, &temp_bubble);
      if (err == UI_ERROR_NONE) {
        {
          ui_error_t rc_cleanup = ui_chat_bubble_base_destroy(temp_bubble);
          assert(rc_cleanup == UI_ERROR_NONE);
        }
        break; /* Passed enough */
      }
    }
    g_malloc_fail_countdown = -1;
  }
#endif

  {
    ui_error_t rc_cleanup = ui_arena_destroy(arena);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}
