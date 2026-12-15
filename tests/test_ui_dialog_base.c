/* clang-format off */
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include "../include/ui_dialog_base.h"
#include "../include/ui_error.h"
#include "../src/ui_internal_mem.h"
#include "../include/ui_component.h"
#include "../include/ui_overlay_director.h"
#include "../include/ui_focus_manager.h"
#include "../include/ui_event.h"
#include "../include/ui_signal.h"
#include "../include/ui_computed.h"
/* clang-format on */

extern int g_malloc_fail_countdown;
#ifdef UI_TEST_MOCK_ALLOC
extern int g_backdrop_mock_fail;
extern int g_dialog_mock_fail;
#endif

static ui_error_t mock_on_close(struct ui_dialog_base *dialog,
                                void *user_data) {
  int *called = (int *)user_data;
  if (dialog) {
  }
  *called = 1;
  return UI_ERROR_NONE;
}

static ui_error_t mock_on_close_err(struct ui_dialog_base *dialog,
                                    void *user_data) {
  if (dialog || user_data) {
  }
  return UI_ERROR_UNSUPPORTED;
}

static int test_create_destroy(void) {
  ui_error_t rc;
  struct ui_dialog_base *dialog = NULL;

  rc = ui_dialog_base_create(&dialog);
  if (rc != UI_ERROR_NONE || !dialog)
    return 1;

  {
    ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  return 0;
}

static int test_errors(void) {
  int i;
  struct ui_dialog_base *dialog = NULL;
  struct ui_component *comp = (struct ui_component *)1;
  struct ui_overlay_director *director = (struct ui_overlay_director *)2;
  struct ui_focus_manager *focus_manager = (struct ui_focus_manager *)3;
  struct ui_event event = {0};
  int is_open;
  struct ui_signal *signal = (struct ui_signal *)4;
  struct ui_computed *computed;

  if (ui_dialog_base_create(NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  {
    ui_error_t rc_cleanup = ui_dialog_base_destroy(NULL);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  if (ui_dialog_base_set_content(NULL, comp) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_set_overlay_director(NULL, director) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_set_focus_manager(NULL, focus_manager) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_set_open(NULL, 1) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_is_open(NULL, &is_open) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_is_open((struct ui_dialog_base *)1, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_set_on_close(NULL, mock_on_close, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_process_event(NULL, &event, 0) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_process_event((struct ui_dialog_base *)1, NULL, 0) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_get_component(NULL, &comp) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_get_component((struct ui_dialog_base *)1, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_bind_open(NULL, signal) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_get_animating_signal(NULL, &computed) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_dialog_base_get_animating_signal((struct ui_dialog_base *)1, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;

  for (i = 0; i < 200; i++) {
    dialog = NULL;
    g_malloc_fail_countdown = i;
    if (ui_dialog_base_create(&dialog) == UI_ERROR_NONE) {
      g_malloc_fail_countdown = -1;
      {
        ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
        if (rc_cleanup != UI_ERROR_NONE) {
          assert(rc_cleanup == UI_ERROR_NONE);
        }
      }
      break;
    }
  }
  g_malloc_fail_countdown = -1;

#ifdef UI_TEST_MOCK_ALLOC
  dialog = NULL;
  g_dialog_mock_fail = 1;
  assert(ui_dialog_base_create(&dialog) == UI_ERROR_UNKNOWN);
  assert(dialog == NULL);
  g_dialog_mock_fail = 0;
#endif

  return 0;
}

static int test_getters_and_setters(void) {
  ui_error_t rc;
  int called = 0;
  int i;
  struct ui_dialog_base *dialog = NULL;
  struct ui_component *comp = NULL;
  struct ui_component *content = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_focus_manager *focus_manager = NULL;
  struct ui_dom_node *root_node = NULL;
  struct ui_signal *signal = (struct ui_signal *)4;
  struct ui_computed *computed = NULL;
  int is_open = -1;
  struct ui_event event = {0};

  ui_dialog_base_create(&dialog);
  ui_component_create(&content);
  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  ui_overlay_director_create(root_node, &director);
  ui_focus_manager_create(&focus_manager);

  rc = ui_dialog_base_get_component(dialog, &comp);
  if (rc != UI_ERROR_NONE || comp == NULL)
    return 1;

  rc = ui_dialog_base_set_content(dialog, content);
  if (rc != UI_ERROR_NONE)
    return 1;
  rc = ui_dialog_base_set_content(dialog, NULL);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_dialog_base_set_overlay_director(dialog, director);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_dialog_base_set_focus_manager(dialog, focus_manager);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_dialog_base_bind_open(dialog, signal);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_dialog_base_get_animating_signal(dialog, &computed);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_dialog_base_is_open(dialog, &is_open);
  if (rc != UI_ERROR_NONE || is_open != 0)
    return 1;

  /* Trigger early return by calling process_event while closed */
  rc = ui_dialog_base_process_event(dialog, &event, 0);
  if (rc != UI_ERROR_NONE)
    return 1;

  ui_dialog_base_set_open(dialog, 1);

  rc = ui_dialog_base_is_open(dialog, &is_open);
  if (rc != UI_ERROR_NONE || is_open != 1)
    return 1;

  /* Calling set_open with same value */
  rc = ui_dialog_base_set_open(dialog, 1);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Calling process_event when open */

  rc = ui_dialog_base_set_on_close(dialog, mock_on_close, &called);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Mock should dismiss by sending an event outside bounds */
  event.type = UI_EVENT_MOUSE_DOWN;
  event.event_data.mouse.x = 100;
  event.event_data.mouse.y = 100;
  event.event_data.mouse.button = 0; /* Left */
  rc = ui_dialog_base_process_event(dialog, &event, 0);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Now send pointer up to complete the click */
  event.type = UI_EVENT_MOUSE_UP;
  rc = ui_dialog_base_process_event(dialog, &event, 0);
  if (rc != UI_ERROR_NONE)
    return 1;
  if (!called)
    return 1; /* Was dismissed */

  /* Mock should not dismiss by clicking inside bounds - but wait! The dialog
     passes 0,0,0,0 as bounds. So all clicks are outside. To make it NOT
     dismiss, send an event that is NOT a click, like mouse move. */
  called = 0;
  event.type = UI_EVENT_MOUSE_MOVE;
  rc = ui_dialog_base_process_event(dialog, &event, 0);
  if (rc != UI_ERROR_NONE)
    return 1;
  if (called)
    return 1;

  /* Remove on_close callback and trigger dismiss to test default close */
  ui_dialog_base_set_on_close(dialog, NULL, NULL);
  event.type = UI_EVENT_MOUSE_DOWN;
  rc = ui_dialog_base_process_event(dialog, &event, 0);
  event.type = UI_EVENT_MOUSE_UP;
  rc = ui_dialog_base_process_event(dialog, &event, 0);
  if (rc != UI_ERROR_NONE)
    return 1;
  rc = ui_dialog_base_is_open(dialog, &is_open);
  if (rc != UI_ERROR_NONE || is_open != 0)
    return 1;

  /* Test on_close returning error and positive timestamp */
  rc = ui_dialog_base_set_open(dialog, 1);
  if (rc != UI_ERROR_NONE)
    return 1;
  rc = ui_dialog_base_set_on_close(dialog, mock_on_close_err, NULL);
  if (rc != UI_ERROR_NONE)
    return 1;
  event.type = UI_EVENT_MOUSE_DOWN;
  rc = ui_dialog_base_process_event(dialog, &event, 10.0);
  if (rc != UI_ERROR_NONE)
    return 1;
  event.type = UI_EVENT_MOUSE_UP;
  rc = ui_dialog_base_process_event(dialog, &event, 10.0);
  if (rc != UI_ERROR_UNSUPPORTED)
    return 1;
  ui_dialog_base_set_on_close(dialog, NULL, NULL);
  ui_dialog_base_set_open(dialog, 0);

  /* Mock OOM for overlay mount */
  g_malloc_fail_countdown = 0;
  rc = ui_dialog_base_set_open(dialog, 1);
  g_malloc_fail_countdown = -1;
  if (rc != UI_ERROR_OUT_OF_MEMORY)
    return 1;

  /* Mock OOM for push trap */
  /* overlay mount takes about 4 allocs typically, let's just use a loop to hit
   * the trap error */
  for (i = 1; i <= 20; i++) {
    g_malloc_fail_countdown = i;
    rc = ui_dialog_base_set_open(dialog, 1);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ui_dialog_base_set_open(dialog, 0);
      break;
    } else if (rc == UI_ERROR_OUT_OF_MEMORY) {
      /* Reset state since it failed */
      ui_dialog_base_set_open(dialog, 0);
    }
  }

  /* Open again successfully */
  ui_dialog_base_set_open(dialog, 1);

  /* Leave it open to test destroy while open */
  {
    ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_component_destroy(content);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(root_node);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_focus_manager_destroy(focus_manager);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  return 0;
}

static int test_open_without_director_and_focus(void) {
  int j;
  struct ui_dialog_base *dialog = NULL;
  struct ui_focus_manager *focus_manager = NULL;
  struct ui_overlay_director *director = NULL;
  ui_dialog_base_create(&dialog);

  /* Missing director and focus_manager should just set is_open flag */
  ui_dialog_base_set_open(dialog, 1);
  ui_dialog_base_set_open(dialog, 0);

  /* Set only director */
  ui_overlay_director_create(NULL, &director);
  ui_dialog_base_set_overlay_director(dialog, director);
  g_malloc_fail_countdown = 0;
  ui_dialog_base_set_open(dialog, 1);
  g_malloc_fail_countdown = -1;
  ui_dialog_base_set_open(dialog, 1);
  ui_dialog_base_set_open(dialog, 0);
  ui_dialog_base_set_open(dialog, 1);
  {
    ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);

    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  /* Set only focus */
  ui_dialog_base_create(&dialog);
  ui_focus_manager_create(&focus_manager);
  ui_dialog_base_set_focus_manager(dialog, focus_manager);
  for (j = 1; j <= 20; j++) {
    g_malloc_fail_countdown = j;
    if (ui_dialog_base_set_open(dialog, 1) == UI_ERROR_NONE) {
      g_malloc_fail_countdown = -1;
      ui_dialog_base_set_open(dialog, 0);
      break;
    }
    g_malloc_fail_countdown = -1;
    ui_dialog_base_set_open(dialog, 0); /* reset state */
  }
  ui_dialog_base_set_open(dialog, 1);
  ui_dialog_base_set_open(dialog, 0);
  ui_dialog_base_set_open(dialog, 1);
  {
    ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_focus_manager_destroy(focus_manager);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  ui_dialog_base_create(&dialog);
  ui_overlay_director_create(NULL, &director);
  ui_dialog_base_set_overlay_director(dialog, director);
  {
    ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
    if (rc_cleanup != UI_ERROR_NONE) {
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
    assert(rc_cleanup == UI_ERROR_INVALID_ARGUMENT);
  }

  return 0;
}

static int test_oom_open(void) {
  ui_error_t rc;
  int i;
  struct ui_dialog_base *dialog = NULL;
  struct ui_overlay_director *director = NULL;
  struct ui_focus_manager *focus_manager = NULL;
  struct ui_dom_node *root_node = NULL;

  for (i = 0; i < 20; i++) {
    ui_dialog_base_create(&dialog);
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
    ui_overlay_director_create(root_node, &director);
    ui_focus_manager_create(&focus_manager);

    ui_dialog_base_set_overlay_director(dialog, director);
    ui_dialog_base_set_focus_manager(dialog, focus_manager);

    g_malloc_fail_countdown = i;
    rc = ui_dialog_base_set_open(dialog, 1);
    g_malloc_fail_countdown = -1;
    if (rc != UI_ERROR_NONE && rc != UI_ERROR_OUT_OF_MEMORY) {
      return 1;
    }

    {
      ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
      if (rc_cleanup != UI_ERROR_NONE) {
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
    {
      ui_error_t rc_cleanup = ui_focus_manager_destroy(focus_manager);
      if (rc_cleanup != UI_ERROR_NONE) {
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
    {
      ui_error_t rc_cleanup = ui_overlay_director_destroy(director);
      if (rc_cleanup != UI_ERROR_NONE) {
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(root_node);
      if (rc_cleanup != UI_ERROR_NONE) {
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }

  for (i = 0; i < 5; i++) {
    ui_dialog_base_create(&dialog);
    ui_focus_manager_create(&focus_manager);
    ui_dialog_base_set_focus_manager(dialog, focus_manager);
    g_malloc_fail_countdown = i;
    rc = ui_dialog_base_set_open(dialog, 1);
    g_malloc_fail_countdown = -1;
    {
      ui_error_t rc_cleanup = ui_dialog_base_destroy(dialog);
      if (rc_cleanup != UI_ERROR_NONE) {
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
    {
      ui_error_t rc_cleanup = ui_focus_manager_destroy(focus_manager);
      if (rc_cleanup != UI_ERROR_NONE) {
        assert(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }

  /* Cover pop_trap failures in set_open(0) and destroy(), plus backdrop err */
  {
    struct ui_event ev = {0};
    assert(ui_dialog_base_create(&dialog) == UI_ERROR_NONE);
    assert(ui_focus_manager_create(&focus_manager) == UI_ERROR_NONE);
    assert(ui_dialog_base_set_open(dialog, 1) == UI_ERROR_NONE);
#ifdef UI_TEST_MOCK_ALLOC
    ev.type = UI_EVENT_MOUSE_DOWN;
    ev.event_data.mouse.button = 0;
    ev.event_data.mouse.x = 50;
    ev.event_data.mouse.y = 50;
    g_backdrop_mock_fail = 1;
    assert(ui_dialog_base_process_event(dialog, &ev, 0.0) == UI_ERROR_UNKNOWN);
    g_backdrop_mock_fail = 0;
#else
    if (ev.type) {
    }
#endif
    /* Attach empty focus_manager AFTER opening so pop_trap fails */
    assert(ui_dialog_base_set_focus_manager(dialog, focus_manager) ==
           UI_ERROR_NONE);
    assert(ui_dialog_base_set_open(dialog, 0) == UI_ERROR_INVALID_ARGUMENT);
    assert(ui_dialog_base_destroy(dialog) == UI_ERROR_INVALID_ARGUMENT);
    assert(ui_focus_manager_destroy(focus_manager) == UI_ERROR_NONE);
  }
#ifdef UI_TEST_MOCK_ALLOC
  /* Cover dialog_overlay_free failure in set_open(0) and borrowed content
   * destruction before replacement */
  {
    struct ui_component *borrowed1 = NULL;
    struct ui_component *borrowed2 = NULL;
    assert(ui_dialog_base_create(&dialog) == UI_ERROR_NONE);
    assert(ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node) ==
           UI_ERROR_NONE);
    assert(ui_overlay_director_create(root_node, &director) == UI_ERROR_NONE);
    assert(ui_dialog_base_set_overlay_director(dialog, director) ==
           UI_ERROR_NONE);
    assert(ui_component_create(&borrowed1) == UI_ERROR_NONE);
    assert(ui_component_create(&borrowed2) == UI_ERROR_NONE);
    assert(ui_dialog_base_set_content(dialog, borrowed1) == UI_ERROR_NONE);
    /* Destroy borrowed1 BEFORE replacing content to ensure no UAF */
    assert(ui_component_destroy(borrowed1) == UI_ERROR_NONE);
    assert(ui_dialog_base_set_content(dialog, borrowed2) == UI_ERROR_NONE);
    assert(ui_component_destroy(borrowed2) == UI_ERROR_NONE);

    assert(ui_dialog_base_set_open(dialog, 1) == UI_ERROR_NONE);
    g_dialog_mock_fail = 2;
    assert(ui_dialog_base_set_open(dialog, 0) == UI_ERROR_UNKNOWN);
    g_dialog_mock_fail = 0;

    assert(ui_dialog_base_destroy(dialog) == UI_ERROR_NONE);
    assert(ui_overlay_director_destroy(director) == UI_ERROR_NONE);
    assert(ui_dom_node_destroy(root_node) == UI_ERROR_NONE);
  }
#endif
  return 0;
}
int main(void) {
  int failed = 0;
  failed |= test_create_destroy();
  failed |= test_errors();
  failed |= test_getters_and_setters();
  failed |= test_open_without_director_and_focus();
  failed |= test_oom_open();

  if (failed) {
    printf("Tests failed\n");
    return 1;
  }
  printf("All tests passed\n");
  return 0;
}
