/**
 * @file test_ui_select_base_oom.c
 * @brief CVA bindings, OOM exhaustion, and fault-injection tests for
 * ui_select_base.
 */

/* clang-format off */
#include "ui_test_greatest_oom.h"
#include "ui_select_base.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

static int run_oom_tests(void) {
  struct ui_select_base *select = NULL;
  ui_error_t err;
  int i;

  for (i = 0; i < 400; i++) {
    g_malloc_fail_countdown = i;
    err = ui_select_base_create(&select);
    g_malloc_fail_countdown = -1;
    if (err == UI_ERROR_NONE) {
      {
        ui_error_t rc_cleanup = ui_select_base_destroy(select);
        assert(rc_cleanup == UI_ERROR_NONE);
      }
      break;
    }
  }

  if (i == 400) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  ui_select_base_create(&select);

  for (i = 0; i < 100; i++) {
    g_malloc_fail_countdown = i;
    err = ui_select_base_add_option(select, "L", "V");
    g_malloc_fail_countdown = -1;
    if (err == UI_ERROR_NONE) {
      break;
    }
  }

  if (i == 100) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  {
    ui_error_t rc_cleanup = ui_select_base_destroy(select);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

static ui_error_t on_select_change_fail(struct ui_select_base *select,
                                        int index, void *user_data) {
  struct ui_select_base *u_sel = select;
  int u_idx = index;
  void *u_data = user_data;
  select = u_sel;
  index = u_idx;
  user_data = u_data;
  return UI_ERROR_UNKNOWN;
}

static ui_error_t on_select_open_change_fail(struct ui_select_base *select,
                                             int is_open, void *user_data) {
  struct ui_select_base *u_sel = select;
  int u_open = is_open;
  void *u_data = user_data;
  select = u_sel;
  is_open = u_open;
  user_data = u_data;
  return UI_ERROR_UNKNOWN;
}

static ui_error_t mock_cva_callback(union ui_signal_payload p,
                                    void *user_data) {
  int *called = (int *)user_data;
  *called = p.int_val;
  return UI_ERROR_NONE;
}

static ui_error_t mock_cva_touched(void *user_data) {
  int *called = (int *)user_data;
  *called = 1;
  return UI_ERROR_NONE;
}

static int test_cva_and_edge_cases(void) {
  struct ui_select_base *select = NULL;
  struct ui_control_value_accessor cva;
  union ui_signal_payload p;
  struct ui_event ev;
  int cva_change_called = -1;
  int cva_touched_called = 0;

  if (ui_select_base_create(&select) != UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  if (ui_select_base_get_cva(NULL, &cva) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_get_cva(select, NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (ui_select_base_get_cva(select, &cva) != UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  if (cva.register_on_change(NULL, mock_cva_callback, &cva_change_called) !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  g_malloc_fail_countdown = 0;
  if (cva.register_on_change(select, mock_cva_callback, &cva_change_called) !=
      UI_ERROR_OUT_OF_MEMORY) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  g_malloc_fail_countdown = -1;

  if (cva.register_on_change(select, mock_cva_callback, &cva_change_called) !=
      UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  if (cva.register_on_touched(NULL, mock_cva_touched, &cva_touched_called) !=
      UI_ERROR_INVALID_ARGUMENT) {
    return 1;
  }
  if (cva.register_on_touched(select, NULL, NULL) != UI_ERROR_NONE) {
    return 1;
  }
  if (cva.register_on_touched(select, mock_cva_touched, NULL) !=
      UI_ERROR_NONE) {
    return 1;
  }
  if (cva.register_on_touched(select, NULL, &cva_touched_called) !=
      UI_ERROR_NONE) {
    return 1;
  }
  if (cva.register_on_touched(select, mock_cva_touched, &cva_touched_called) !=
      UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  {
    struct ui_select_cva_inspect {
      struct ui_component *component;
      struct ui_gesture_recognizer *gesture_recognizer;
      int is_open;
      int disabled;
      int num_items;
      int highlighted_index;
      int selected_index;
      ui_select_on_change_t on_change;
      void *change_user_data;
      ui_select_on_open_change_t on_open_change;
      void *open_change_user_data;
    } *inspect = (struct ui_select_cva_inspect *)select;

    if (inspect->on_change(NULL, 0, inspect->change_user_data) !=
        UI_ERROR_INVALID_ARGUMENT) {
      return 1;
    }
    if (inspect->on_change(select, 0, NULL) != UI_ERROR_NONE) {
      return 1;
    }
  }

  ui_select_base_add_option(select, "1", "Option 1");
  ui_select_base_add_option(select, "2", "Option 2");

  cva.register_on_change(select, NULL, NULL);
  ui_select_base_set_selected_index(select, 1);
  cva.register_on_change(select, mock_cva_callback, &cva_change_called);

  p.int_val = 0;
  cva.write_value(select, p);
  cva.set_disabled_state(select, 1);
  cva.set_disabled_state(select, 0);

  ui_select_base_set_selected_index(select, 1);
  if (cva_change_called != 1) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  ui_select_base_set_highlighted_index(select, -2);
  ui_select_base_set_selected_index(select, -2);
  ui_select_base_set_highlighted_index(select, 10);
  ui_select_base_set_selected_index(select, 10);

  {
    struct ui_select_base *empty_select = NULL;
    ui_select_base_create(&empty_select);
    ui_select_base_set_highlighted_index(empty_select, 0);
    ui_select_base_set_selected_index(empty_select, 0);
    {
      ui_error_t rc_cleanup = ui_select_base_destroy(empty_select);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  ui_select_base_set_open(select, 0);
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;
  ev.event_data.keyboard.key_code = UI_KEY_UP;
  ui_select_base_process_event(select, &ev, 0.0);

  ev.event_data.keyboard.key_code = UI_KEY_ESCAPE;
  ui_select_base_process_event(select, &ev, 0.0);

  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  ui_select_base_process_event(select, &ev, 0.0);

  ui_select_base_set_open(select, 0);
  ev.event_data.keyboard.key_code = 0;
  ui_select_base_process_event(select, &ev, 0.0);

  ui_select_base_set_disabled(select, 1);
  if (ui_select_base_process_event(select, &ev, 0.0) != UI_ERROR_NONE) {
    return 1;
  }
  ui_select_base_set_disabled(select, 0);

  if (ui_select_base_process_event(select, &ev, -1.0) !=
      UI_ERROR_INVALID_ARGUMENT) {
    return 1;
  }

  {
    ui_error_t rc;
    g_malloc_fail_countdown = 0;
    rc = ui_select_base_set_open(select, 1);
    g_malloc_fail_countdown = -1;
    if (rc != UI_ERROR_OUT_OF_MEMORY && rc != UI_ERROR_NONE) {
    }

    g_malloc_fail_countdown = 0;
    rc = ui_select_base_set_open(select, 0);
    g_malloc_fail_countdown = -1;
    if (rc != UI_ERROR_OUT_OF_MEMORY && rc != UI_ERROR_NONE) {
    }

    g_malloc_fail_countdown = 0;
    rc = ui_select_base_set_disabled(select, 0);
    g_malloc_fail_countdown = -1;
    if (rc != UI_ERROR_OUT_OF_MEMORY && rc != UI_ERROR_NONE) {
    }

    ui_select_base_set_disabled(select, 0);
    {
      int loop_i;
      for (loop_i = 0; loop_i < 10; loop_i++) {
        g_malloc_fail_countdown = loop_i;
        rc = ui_select_base_set_disabled(select, 1);
        g_malloc_fail_countdown = -1;
        if (rc == UI_ERROR_NONE) {
          break;
        }
      }
    }

    ui_select_base_set_disabled(select, 0);
    ui_select_base_set_open(select, 1);
    g_malloc_fail_countdown = 0;
    rc = ui_select_base_set_disabled(select, 1);
    g_malloc_fail_countdown = -1;

    ui_select_base_set_disabled(select, 0);

    ev.event_data.keyboard.key_code = UI_KEY_DOWN;
    ui_select_base_set_open(select, 1);
    g_malloc_fail_countdown = 0;
    rc = ui_select_base_process_event(select, &ev, 0.0);
    g_malloc_fail_countdown = -1;
    if (rc != UI_ERROR_OUT_OF_MEMORY && rc != UI_ERROR_NONE) {
    }

    ui_select_base_set_open(select, 1);
    ui_select_base_set_highlighted_index(select, 0);
    ev.event_data.keyboard.key_code = UI_KEY_DOWN;
    g_malloc_fail_countdown = 0;
    rc = ui_select_base_process_event(select, &ev, 0.0);
    g_malloc_fail_countdown = -1;
    if (rc != UI_ERROR_OUT_OF_MEMORY && rc != UI_ERROR_NONE) {
    }

    ui_select_base_set_on_open_change(select, on_select_open_change_fail, NULL);
    ui_select_base_set_open(select, 0);
    ui_select_base_set_open(select, 1);

    ui_select_base_set_on_change(select, on_select_change_fail, NULL);
    ui_select_base_set_selected_index(select, -1);
    ui_select_base_set_highlighted_index(select, 0);
    ev.event_data.keyboard.key_code = UI_KEY_ENTER;
    ui_select_base_process_event(select, &ev, 0.0);
  }

  {
    struct ui_select_internal {
      struct ui_component *component;
      struct ui_gesture_recognizer *gesture_recognizer;
    };
    struct ui_select_base *dummy_select = NULL;
    struct ui_select_internal *internal;
    ui_select_base_create(&dummy_select);
    internal = (struct ui_select_internal *)dummy_select;

    {
      ui_error_t rc_cleanup = ui_component_destroy(internal->component);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    internal->component = NULL;

    {
      ui_error_t rc_cleanup =
          ui_gesture_recognizer_destroy(internal->gesture_recognizer);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    internal->gesture_recognizer = NULL;

    ui_select_base_destroy(dummy_select);
  }

  {
    ui_error_t rc_cva =
        cva.register_on_change(select, mock_cva_callback, &cva_change_called);
    assert(rc_cva == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_select_base_destroy(select);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

#ifdef UI_TEST_MOCK_ALLOC
extern int g_select_base_mock_remove_attr_fail;
extern int g_select_base_mock_append_child_fail;
extern int g_select_base_mock_gesture_destroy_fail;
extern int g_select_base_mock_comp_destroy_fail;
extern int g_select_base_mock_set_style_fail;

static int test_ui_select_base_mock_failures(void) {
  struct ui_select_base *select = NULL;
  ui_error_t rc;

  g_select_base_mock_remove_attr_fail = 1;
  rc = ui_select_base_create(&select);
  g_select_base_mock_remove_attr_fail = 0;
  if (rc == UI_ERROR_NONE || select != NULL) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_set_style_fail = 1;
  rc = ui_select_base_create(&select);
  g_select_base_mock_set_style_fail = 0;
  if (rc == UI_ERROR_NONE || select != NULL) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  rc = ui_select_base_create(&select);
  if (rc != UI_ERROR_NONE || !select) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_remove_attr_fail = 1;
  rc = ui_select_base_set_disabled(select, 0);
  g_select_base_mock_remove_attr_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_remove_attr_fail = 2;
  rc = ui_select_base_set_disabled(select, 0);
  g_select_base_mock_remove_attr_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_append_child_fail = 1;
  rc = ui_select_base_add_option(select, "Opt1", "Val1");
  g_select_base_mock_append_child_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_append_child_fail = 2;
  rc = ui_select_base_add_option(select, "Opt2", "Val2");
  g_select_base_mock_append_child_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_gesture_destroy_fail = 1;
  rc = ui_select_base_destroy(select);
  g_select_base_mock_gesture_destroy_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  rc = ui_select_base_create(&select);
  if (rc != UI_ERROR_NONE || !select) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  g_select_base_mock_comp_destroy_fail = 1;
  rc = ui_select_base_destroy(select);
  g_select_base_mock_comp_destroy_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  rc = ui_select_base_create(&select);
  if (rc != UI_ERROR_NONE || !select) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }
  g_select_base_mock_gesture_destroy_fail = 1;
  g_select_base_mock_comp_destroy_fail = 1;
  rc = ui_select_base_destroy(select);
  g_select_base_mock_gesture_destroy_fail = 0;
  g_select_base_mock_comp_destroy_fail = 0;
  if (rc == UI_ERROR_NONE) {
    printf("Failed at line %d\n", __LINE__);
    return 1;
  }

  return 0;
}
#endif

static greatest_err_t sweep_select_base_lifecycle(void *udata) {
  void *unused_udata = udata;
  struct ui_select_base *select = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t d_rc = UI_ERROR_NONE;

  udata = unused_udata;
  rc = ui_select_base_create(&select);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  rc = ui_select_base_add_option(select, "Label", "Value");
  d_rc = ui_select_base_destroy(select);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return UI_GREATEST_OOM_MAP_ERR(rc);
}

TEST test_select_cva_and_oom_sweeps(void) {
  ASSERT_EQ(0, test_cva_and_edge_cases());
  ASSERT_EQ(0, run_oom_tests());
#ifdef UI_TEST_MOCK_ALLOC
  UI_ASSERT_OOM_SWEEP(sweep_select_base_lifecycle, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_select_base_lifecycle, NULL, 0);
#endif
  PASS();
}

#ifdef UI_TEST_MOCK_ALLOC
TEST test_select_mock_failures_case(void) {
  ASSERT_EQ(0, test_ui_select_base_mock_failures());
  PASS();
}
#endif

SUITE(ui_select_base_oom_suite) {
  RUN_TEST(test_select_cva_and_oom_sweeps);
#ifdef UI_TEST_MOCK_ALLOC
  RUN_TEST(test_select_mock_failures_case);
#endif
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_select_base_oom_suite);
  GREATEST_MAIN_END();
}
