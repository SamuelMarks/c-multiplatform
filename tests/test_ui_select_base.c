/**
 * @file test_ui_select_base.c
 * @brief Core lifecycle, option management, and keyboard navigation tests for
 * ui_select_base.
 */

/* clang-format off */
#include "ui_select_base.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

static int g_open_change_count = 0;
static int g_last_open_state = 0;

static ui_error_t on_select_change(struct ui_select_base *select, int index,
                                   void *user_data) {
  if (select || index || user_data) {
  }
  return UI_ERROR_NONE;
}

static ui_error_t on_select_open_change(struct ui_select_base *select,
                                        int is_open, void *user_data) {
  if (select) {
  }
  if (user_data) {
  }
  g_open_change_count++;
  g_last_open_state = is_open;
  return UI_ERROR_NONE;
}

static int run_normal_tests(void) {
  struct ui_select_base *select = NULL;
  ui_error_t err;
  struct ui_event ev;

  printf("Testing invalid arguments...\n");
  if (ui_select_base_create(NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  ui_select_base_destroy(NULL);
  if (ui_select_base_set_disabled(NULL, 1) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_set_item_count(NULL, 1) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_set_open(NULL, 1) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  {
    int is_open = 0;
    if (ui_select_base_is_open(NULL, &is_open) != UI_ERROR_INVALID_ARGUMENT) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }
  if (ui_select_base_set_highlighted_index(NULL, 1) !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  {
    int index = 0;
    if (ui_select_base_get_highlighted_index(NULL, &index) !=
        UI_ERROR_INVALID_ARGUMENT) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }
  if (ui_select_base_set_selected_index(NULL, 1) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  {
    int index = 0;
    if (ui_select_base_get_selected_index(NULL, &index) !=
        UI_ERROR_INVALID_ARGUMENT) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }
  if (ui_select_base_set_on_change(NULL, on_select_change, NULL) !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_set_on_open_change(NULL, on_select_open_change, NULL) !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  memset(&ev, 0, sizeof(ev));
  if (ui_select_base_process_event(NULL, &ev, 0) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  {
    struct ui_component *tmp_comp;
    if (ui_select_base_get_component(NULL, &tmp_comp) == UI_ERROR_NONE) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  err = ui_select_base_create(&select);
  if (err != UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  if (ui_select_base_add_option(NULL, "a", "1") != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_add_option(select, NULL, "1") !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_add_option(select, "Label", "val") != UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  ui_select_base_set_item_count(select, 0);

  if (ui_select_base_process_event(select, NULL, 0) !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  {
    struct ui_component *tmp_comp;
    if (ui_select_base_get_component(select, &tmp_comp) != UI_ERROR_NONE ||
        tmp_comp == NULL) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  g_open_change_count = 0;
  g_last_open_state = 0;

  err = ui_select_base_set_on_open_change(select, on_select_open_change, NULL);
  if (err != UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (is_open != 0) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_open(select, 1);
  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (is_open != 1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  if (g_open_change_count != 1 || g_last_open_state != 1) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  ui_select_base_set_disabled(select, 1);
  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (is_open != 0) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_open(select, 1);
  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (is_open != 0) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_disabled(select, 0);

  /* Keyboard navigation */
  ui_select_base_set_on_change(select, on_select_change, NULL);

  ui_select_base_set_highlighted_index(select, 5);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != -1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }
  ui_select_base_set_selected_index(select, 5);
  {
    int index = 0;
    ui_select_base_get_selected_index(select, &index);
    if (index != -1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_item_count(select, -1);
  ui_select_base_set_item_count(select, 3);

  ui_select_base_set_highlighted_index(select, 2);
  ui_select_base_set_selected_index(select, 2);
  ui_select_base_set_item_count(select, 2);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }
  {
    int index = 0;
    ui_select_base_get_selected_index(select, &index);
    if (index != 1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_item_count(select, 3);

  ev.type = UI_EVENT_KEY_DOWN;
  ev.event_data.keyboard.key_code = UI_KEY_SPACE;
  ui_select_base_process_event(select, &ev, 0.0);

  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (!is_open) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_ESCAPE;
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (is_open) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (!is_open) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_highlighted_index(select, 0);
  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_select_base_process_event(select, &ev, 0.0);

  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_highlighted_index(select, 2);
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 2) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_UP;
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_highlighted_index(select, 0);
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 0) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_END;
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 2) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_HOME;
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int index = 0;
    ui_select_base_get_highlighted_index(select, &index);
    if (index != 0) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ui_select_base_set_highlighted_index(select, 1);

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  ui_select_base_process_event(select, &ev, 0.0);

  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (is_open) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  {
    int index = 0;
    ui_select_base_get_selected_index(select, &index);
    if (index != 1) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_select_base_process_event(select, &ev, 0.0);
  {
    int is_open = 0;
    ui_select_base_is_open(select, &is_open);
    if (!is_open) {
      printf("Failed at line %d\n", __LINE__);
      return 1;
    }
  }

  ev.event_data.keyboard.key_code = 'a';
  ui_select_base_process_event(select, &ev, 0.0);

  ui_select_base_set_disabled(select, 1);
  ui_select_base_process_event(select, &ev, 0.0);

  {
    ui_error_t rc_cleanup = ui_select_base_destroy(select);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

static int test_select_empty_keyboard(void) {
  struct ui_select_base *select = NULL;
  struct ui_event ev;
  ui_error_t rc;

#define CHECK_RC(r)                                                            \
  do {                                                                         \
    if ((r) != UI_ERROR_NONE) {                                                \
      printf("test_select_empty_keyboard failed at %d\n", __LINE__);           \
      return 1;                                                                \
    }                                                                          \
  } while (0)

  rc = ui_select_base_create(&select);
  CHECK_RC(rc);

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;

  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ui_select_base_set_open(select, 0);
  ev.event_data.keyboard.key_code = UI_KEY_SPACE;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ui_select_base_set_open(select, 1);
  ui_select_base_set_highlighted_index(select, -1);
  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ui_select_base_set_open(select, 1);
  ev.event_data.keyboard.key_code = UI_KEY_SPACE;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ui_select_base_set_open(select, 1);

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ev.event_data.keyboard.key_code = UI_KEY_UP;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ev.event_data.keyboard.key_code = UI_KEY_HOME;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ev.event_data.keyboard.key_code = UI_KEY_END;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ev.event_data.keyboard.key_code = UI_KEY_LEFT;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  ev.type = UI_EVENT_KEY_UP;
  rc = ui_select_base_process_event(select, &ev, 0.0);
  CHECK_RC(rc);

  if (ui_select_base_get_component(select, NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  if (ui_select_base_add_option(select, "No Value", NULL) != UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  ui_select_base_set_on_change(select, NULL, NULL);
  {
    ui_error_t rc2 = ui_select_base_set_selected_index(select, 0);
    printf("set_selected_index returned %d\n", rc2);
    ui_select_base_set_highlighted_index(select, 0);
    ui_select_base_set_selected_index(select, 10);
    ui_select_base_set_highlighted_index(select, 10);
  }

  {
    ui_error_t rc_cleanup = ui_select_base_destroy(select);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

int main(void) {
  int failed = 0;
  if (test_select_empty_keyboard()) {
    printf("test_select_empty_keyboard failed\n");
    failed |= 1;
  }
  if (run_normal_tests()) {
    printf("run_normal_tests failed\n");
    failed |= 1;
  }

  if (failed) {
    printf("Tests failed at line %d\n", __LINE__);
    return 1;
  }
  printf("All ui_select_base tests passed.\n");
  return 0;
}
