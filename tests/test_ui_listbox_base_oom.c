/**
 * @file test_ui_listbox_base_oom.c
 * @brief OOM exhaustion and mock fault-injection tests for ui_listbox_base.
 */

/* clang-format off */
#include "ui_test_greatest_oom.h"
#include "../src/ui_internal_mem.h"
#include "ui_listbox_base.h"
#include "ui_selection_model.h"
#include "ui_control_value_accessor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

static int run_oom_tests(void) {
  struct ui_listbox_base *listbox = NULL;
  ui_error_t rc;
  int i;
  printf("Testing OOM handling...\n");
  for (i = 0; i < 20; i++) {
    g_malloc_fail_countdown = i;
    rc = ui_listbox_base_create(&listbox, NULL);
    printf("i=%d rc=%d\n", i, rc);
    if (rc == UI_ERROR_NONE) {
      {
        ui_error_t rc_cleanup = ui_listbox_base_destroy(listbox);
        assert(rc_cleanup == UI_ERROR_NONE);
      }
      break;
    }
  }

  g_malloc_fail_countdown = -1;
  return 0;
}

#ifdef UI_TEST_MOCK_ALLOC
static const char *items[] = {"Apple", "Banana",     "Cherry",
                              "Date",  "Elderberry", "Ch"};

static const char *get_item_text(struct ui_listbox_base *listbox, int index,
                                 void *user_data) {
  if (listbox) {
  }
  if (user_data) {
  }
  if (index == 3)
    return NULL;
  if (index >= 0 && index < 6)
    return items[index];
  return NULL;
}

static const char *get_item_text_with_space(struct ui_listbox_base *listbox,
                                            int index, void *user_data) {
  if (listbox) {
  }
  if (user_data) {
  }
  if (index == 0)
    return "A B";
  return "Other";
}

static ui_error_t dummy_on_change(union ui_signal_payload value,
                                  void *user_data) {
  if (value.ptr_val || user_data) {
  }
  return UI_ERROR_NONE;
}

extern int g_listbox_mock_sel_destroy_fail;
extern int g_listbox_mock_comp_destroy_fail;
extern int g_listbox_mock_sel_select_fail;
extern int g_listbox_mock_sel_toggle_fail;
extern int g_listbox_mock_sel_clear_fail;
extern int g_listbox_mock_sel_get_selected_fail;
extern int g_listbox_mock_sel_count_fail;
extern int g_listbox_mock_sel_set_on_change_fail;
extern int g_listbox_mock_set_attr_fail;
extern int g_listbox_mock_get_attr_fail;
extern int g_listbox_mock_set_style_fail;

static int test_ui_listbox_base_mock_failures(void) {
  struct ui_listbox_base *listbox = NULL;
  struct ui_control_value_accessor cva;
  struct ui_selection_model *model = NULL;
  struct ui_event ev = {0};
  union ui_signal_payload val;
  ui_error_t rc;

  memset(&cva, 0, sizeof(cva));
  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;
  val.int_val = 1;

  g_listbox_mock_set_style_fail = 1;
  rc = ui_listbox_base_create(&listbox, &cva);
  g_listbox_mock_set_style_fail = 0;
  if (rc == UI_ERROR_NONE || listbox != NULL) {
    return __LINE__;
  }

  g_listbox_mock_sel_set_on_change_fail = 1;
  rc = ui_listbox_base_create(&listbox, &cva);
  g_listbox_mock_sel_set_on_change_fail = 0;
  if (rc == UI_ERROR_NONE || listbox != NULL) {
    return __LINE__;
  }

  g_listbox_mock_set_attr_fail = 1;
  rc = ui_listbox_base_create(&listbox, &cva);
  g_listbox_mock_set_attr_fail = 0;
  if (rc == UI_ERROR_NONE || listbox != NULL) {
    return __LINE__;
  }

  rc = ui_listbox_base_create(&listbox, &cva);
  if (rc != UI_ERROR_NONE || !listbox) {
    return __LINE__;
  }
  ui_listbox_base_set_item_text_provider(listbox, get_item_text, NULL);
  ui_listbox_base_set_item_count(listbox, 6);
  ui_listbox_base_get_selection_model(listbox, &model);

  g_listbox_mock_sel_destroy_fail = 1;
  rc = ui_listbox_base_destroy(listbox);
  g_listbox_mock_sel_destroy_fail = 0;
  if (rc == UI_ERROR_NONE) {
    return __LINE__;
  }

  rc = ui_listbox_base_create(&listbox, &cva);
  if (rc != UI_ERROR_NONE || !listbox) {
    return __LINE__;
  }
  g_listbox_mock_comp_destroy_fail = 1;
  rc = ui_listbox_base_destroy(listbox);
  g_listbox_mock_comp_destroy_fail = 0;
  if (rc == UI_ERROR_NONE) {
    return __LINE__;
  }

  rc = ui_listbox_base_create(&listbox, &cva);
  if (rc != UI_ERROR_NONE || !listbox) {
    return __LINE__;
  }
  g_listbox_mock_sel_destroy_fail = 1;
  g_listbox_mock_comp_destroy_fail = 1;
  rc = ui_listbox_base_destroy(listbox);
  g_listbox_mock_sel_destroy_fail = 0;
  g_listbox_mock_comp_destroy_fail = 0;
  if (rc == UI_ERROR_NONE) {
    return __LINE__;
  }

  rc = ui_listbox_base_create(&listbox, &cva);
  if (rc != UI_ERROR_NONE || !listbox) {
    return __LINE__;
  }
  ui_listbox_base_set_item_text_provider(listbox, get_item_text, NULL);
  ui_listbox_base_set_item_count(listbox, 6);
  ui_listbox_base_get_selection_model(listbox, &model);
  cva.register_on_change(listbox, dummy_on_change, NULL);

  g_listbox_mock_set_attr_fail = 1;
  if (cva.set_disabled_state(listbox, 1) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_set_attr_fail = 0;

  g_listbox_mock_set_attr_fail = 2;
  if (cva.set_disabled_state(listbox, 1) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_set_attr_fail = 0;

  g_listbox_mock_set_attr_fail = 2;
  if (cva.set_disabled_state(listbox, 0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_set_attr_fail = 0;

  g_listbox_mock_get_attr_fail = 1;
  if (cva.write_value(listbox, val) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_get_attr_fail = 0;

  g_listbox_mock_sel_clear_fail = 1;
  if (cva.write_value(listbox, val) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_clear_fail = 0;

  g_listbox_mock_sel_select_fail = 1;
  if (cva.write_value(listbox, val) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  g_listbox_mock_set_attr_fail = 1;
  if (ui_listbox_base_set_multi_select(listbox, 1) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_set_attr_fail = 0;

  g_listbox_mock_sel_clear_fail = 1;
  if (ui_listbox_base_set_item_count(listbox, 0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_clear_fail = 0;
  ui_listbox_base_set_item_count(listbox, 6);

  g_listbox_mock_sel_count_fail = 1;
  if (ui_selection_model_select(model, (void *)(size_t)1) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_count_fail = 0;

  ui_listbox_base_set_multi_select(listbox, 0);
  g_listbox_mock_sel_get_selected_fail = 1;
  if (ui_selection_model_select(model, (void *)(size_t)2) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_get_selected_fail = 0;

  ui_listbox_base_set_multi_select(listbox, 1);
  g_listbox_mock_sel_get_selected_fail = 1;
  if (ui_selection_model_select(model, (void *)(size_t)3) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_get_selected_fail = 0;

  g_listbox_mock_get_attr_fail = 1;
  if (ui_selection_model_select(model, (void *)(size_t)4) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_get_attr_fail = 0;

  ui_listbox_base_set_multi_select(listbox, 0);
  ui_listbox_base_set_active_index(listbox, 1);

  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_DOWN;
  if (ui_listbox_base_process_event(listbox, &ev, 9000.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_UP;
  if (ui_listbox_base_process_event(listbox, &ev, 9050.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_HOME;
  if (ui_listbox_base_process_event(listbox, &ev, 9100.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_END;
  if (ui_listbox_base_process_event(listbox, &ev, 9150.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_ENTER;
  if (ui_listbox_base_process_event(listbox, &ev, 9200.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  ui_listbox_base_set_multi_select(listbox, 1);
  g_listbox_mock_sel_toggle_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_SPACE;
  if (ui_listbox_base_process_event(listbox, &ev, 9250.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_toggle_fail = 0;

  ui_listbox_base_set_multi_select(listbox, 0);
  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = 'B';
  if (ui_listbox_base_process_event(listbox, &ev, 11000.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  ui_listbox_base_set_multi_select(listbox, 0);
  ui_listbox_base_set_item_text_provider(listbox, get_item_text_with_space,
                                         NULL);
  ev.event_data.keyboard.key_code = 'A';
  ui_listbox_base_process_event(listbox, &ev, 15000.0);
  g_listbox_mock_sel_select_fail = 1;
  ev.event_data.keyboard.key_code = UI_KEY_SPACE;
  if (ui_listbox_base_process_event(listbox, &ev, 15050.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_sel_select_fail = 0;

  g_listbox_mock_get_attr_fail = 2;
  ev.event_data.keyboard.key_code = 'A';
  if (ui_listbox_base_process_event(listbox, &ev, 17000.0) == UI_ERROR_NONE) {
    return __LINE__;
  }
  g_listbox_mock_get_attr_fail = 0;

  ui_listbox_base_destroy(listbox);

  {
    struct ui_listbox_internal {
      struct ui_component *component;
      struct ui_selection_model *selection_model;
    } *internal;
    rc = ui_listbox_base_create(&listbox, NULL);
    if (rc != UI_ERROR_NONE || !listbox) {
      return __LINE__;
    }
    internal = (struct ui_listbox_internal *)listbox;
    ui_selection_model_destroy(internal->selection_model);
    internal->selection_model = NULL;
    ui_component_destroy(internal->component);
    internal->component = NULL;
    rc = ui_listbox_base_destroy(listbox);
    if (rc != UI_ERROR_NONE) {
      return __LINE__;
    }
  }

  return 0;
}
#endif

static greatest_err_t sweep_listbox_base_lifecycle(void *udata) {
  void *unused_udata = udata;
  struct ui_listbox_base *listbox = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t d_rc = UI_ERROR_NONE;

  udata = unused_udata;
  rc = ui_listbox_base_create(&listbox, NULL);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  d_rc = ui_listbox_base_destroy(listbox);
  return d_rc == UI_ERROR_NONE ? GREATEST_ERR_SUCCESS : GREATEST_ERR_FAILURE;
}

TEST test_listbox_oom_sweeps(void) {
  ASSERT_EQ(0, run_oom_tests());
#ifdef UI_TEST_MOCK_ALLOC
  UI_ASSERT_OOM_SWEEP(sweep_listbox_base_lifecycle, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_listbox_base_lifecycle, NULL, 0);
#endif
  PASS();
}

#ifdef UI_TEST_MOCK_ALLOC
TEST test_listbox_mock_failure_paths(void) {
  ASSERT_EQ(0, test_ui_listbox_base_mock_failures());
  PASS();
}
#endif

SUITE(ui_listbox_base_oom_suite) {
  RUN_TEST(test_listbox_oom_sweeps);
#ifdef UI_TEST_MOCK_ALLOC
  RUN_TEST(test_listbox_mock_failure_paths);
#endif
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_listbox_base_oom_suite);
  GREATEST_MAIN_END();
}
