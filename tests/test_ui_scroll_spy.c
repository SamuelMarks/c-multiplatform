/* clang-format off */
#include "../include/ui_scroll_spy.h"
#include "../include/ui_error.h"
#include "../include/ui_dom_node.h"
#include "../include/ui_signal.h"
#include "../include/ui_effect.h"
#include "../include/ui_intersection_observer.h"
#include <assert.h>
#include <stdio.h>
/* clang-format on */

extern int g_scroll_spy_mock_fail;

extern int g_malloc_fail_countdown;
extern ui_error_t
test_ui_scroll_spy_call_on_intersection(struct ui_scroll_spy *spy,
                                        struct ui_intersection_observer *obs);

struct ui_scroll_spy_internal {
  void *obs;
};

static ui_error_t failing_effect_fn(void *user_data) {
  ui_signal_t *sig = (ui_signal_t *)user_data;
  union ui_signal_payload val;
  {
    ui_error_t rc_sig = ui_signal_get(sig, &val);
    if (rc_sig != UI_ERROR_NONE) {
      return rc_sig;
    }
  }

  printf("failing_effect_fn called with val %d\n", val.int_val);
  if (val.int_val != -1) {
    return UI_ERROR_UNKNOWN;
  }
  return UI_ERROR_NONE;
}

static int test_scroll_spy_lifecycle(void) {
  struct ui_scroll_spy *spy = NULL;
  ui_error_t rc;

  /* Test NULL out_spy */
  rc = ui_scroll_spy_create(NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  /* Test OOM */
  g_malloc_fail_countdown = 0;
  rc = ui_scroll_spy_create(&spy);
  if (rc != UI_ERROR_OUT_OF_MEMORY)
    return 1;
  g_malloc_fail_countdown = -1;

  rc = ui_scroll_spy_create(&spy);
  if (rc != UI_ERROR_NONE || spy == NULL)
    return 1;

  /* Destroy with NULL */
  rc = ui_scroll_spy_destroy(NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT) {
    {
      ui_error_t rc_cleanup = ui_scroll_spy_destroy(spy);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    return 1;
  }

  rc = ui_scroll_spy_destroy(spy);
  if (rc != UI_ERROR_NONE)
    return 1;
  return 0;
}

static int test_scroll_spy_targets(void) {
  struct ui_scroll_spy *spy = NULL;
  struct ui_dom_node *target1 = (struct ui_dom_node *)0x10;
  struct ui_dom_node *target2 = (struct ui_dom_node *)0x20;
  struct ui_dom_node *target3 = (struct ui_dom_node *)0x30;
  ui_error_t rc;
  int i;

  rc = ui_scroll_spy_create(&spy);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Test evaluate before observer is set */
  rc = ui_scroll_spy_evaluate(spy);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Test set_root with NULL spy */
  rc = ui_scroll_spy_set_root(NULL, NULL, 0);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  rc = ui_scroll_spy_set_root(spy, NULL, -10);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Test add_target invalid args */
  rc = ui_scroll_spy_add_target(NULL, target1, 1);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  rc = ui_scroll_spy_add_target(spy, NULL, 1);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  rc = ui_scroll_spy_add_target(spy, target1, 1);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_scroll_spy_add_target(spy, target2, 2);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Test OOM in add_target */
  for (i = 0; i < 5; i++) {
    g_malloc_fail_countdown = i;
    {
      ui_error_t rc_oom = ui_scroll_spy_add_target(spy, target3, 3);
      if (rc_oom != UI_ERROR_NONE) {
        /* expected error under OOM */
      }
    }
  }
  g_malloc_fail_countdown = -1;

  rc = ui_scroll_spy_evaluate(spy);
  if (rc != UI_ERROR_NONE) {
    printf("Failed at A, rc=%d\n", rc);
    return 1;
  }

  /* Call set_root again to test existing observer destruction */
  rc = ui_scroll_spy_set_root(spy, NULL, -20);
  if (rc != UI_ERROR_NONE) {
    printf("Failed at B, rc=%d\n", rc);
    return 1;
  }

  /* Fill up targets */
  for (i = 2; i < 64; i++) {
    rc = ui_scroll_spy_add_target(spy,
                                  (struct ui_dom_node *)(size_t)(0x100 + i), i);
    if (rc != UI_ERROR_NONE) {
      if (rc == UI_ERROR_OUT_OF_BOUNDS) {
        break; /* Expected when full */
      }
      printf("Failed at C, i=%d, rc=%d\n", i, rc);
      return 1;
    }
  }
  /* Next one should fail out of bounds */
  rc = ui_scroll_spy_add_target(spy, (struct ui_dom_node *)0x999, 64);
  if (rc != UI_ERROR_OUT_OF_BOUNDS)
    return 1;

  /* Test OOM in set_root */
  for (i = 0; i < 5; i++) {
    g_malloc_fail_countdown = i;
    {
      ui_error_t rc_oom = ui_scroll_spy_set_root(spy, NULL, -10);
      if (rc_oom != UI_ERROR_NONE) {
        /* expected error under OOM */
      }
    }
  }
  g_malloc_fail_countdown = -1;

  /* Force spy->observer = NULL by failing set_root explicitly */
  g_malloc_fail_countdown = 0;
  {
    ui_error_t rc_cleanup = ui_scroll_spy_set_root(spy, NULL, 0);
    assert(rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
  }
  g_malloc_fail_countdown = -1;

  printf("OBS SERVER: %p\n", ((struct ui_scroll_spy_internal *)spy)->obs);

  /* Now add and remove with observer == NULL to hit missing branches */
  {
    ui_error_t rc_cleanup = ui_scroll_spy_add_target(spy, target3, 3);
    assert(rc_cleanup == UI_ERROR_OUT_OF_BOUNDS);
  }
  {
    ui_error_t rc_cleanup = ui_scroll_spy_remove_target(spy, target3);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Restore observer so rest of test doesn't crash if it needs it */
  {
    ui_error_t rc_cleanup = ui_scroll_spy_set_root(spy, NULL, 0);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Test remove_target */
  rc = ui_scroll_spy_remove_target(NULL, target1);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  rc = ui_scroll_spy_remove_target(spy, NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  rc = ui_scroll_spy_remove_target(spy, target1);
  if (rc != UI_ERROR_NONE)
    return 1;
  /* Remove again, should fail */
  rc = ui_scroll_spy_remove_target(spy, target1);
  if (rc != UI_ERROR_NOT_FOUND)
    return 1;

  {
    ui_error_t rc_cleanup = ui_scroll_spy_destroy(spy);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

static int test_scroll_spy_signal(void) {
  struct ui_scroll_spy *spy = NULL;
  ui_signal_t *sig = NULL;
  ui_effect_t *eff = NULL;
  union ui_signal_payload init_val;
  struct ui_dom_node *target1 = (struct ui_dom_node *)0x10;
  ui_error_t rc;

  rc = ui_scroll_spy_create(&spy);
  if (rc != UI_ERROR_NONE)
    return 1;

  init_val.int_val = -1;
  rc = ui_signal_create(NULL, init_val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_scroll_spy_bind_active_section(NULL, sig);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  rc = ui_scroll_spy_bind_active_section(spy, NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  rc = ui_scroll_spy_bind_active_section(spy, sig);
  if (rc != UI_ERROR_NONE)
    return 1;

  rc = ui_effect_create(NULL, failing_effect_fn, sig, NULL, &eff);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Add root, target, and evaluate to trigger on_intersection and hit
   * ui_signal_set */
  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  if (rc != UI_ERROR_NONE)
    return 1;

  /* Evaluate with no targets to hit best_id == -1 branch while signal is bound
   */
  rc = ui_scroll_spy_evaluate(spy);
  if (rc != UI_ERROR_NONE) {
    printf("Expected NONE from empty scroll evaluate, got %d\n", rc);
    return 1;
  }

  /* Force observer to evaluate a target not in spy->targets */
  {
    struct ui_dom_node *ghost = (struct ui_dom_node *)0x111;
    struct ui_scroll_spy_internal {
      void *observer;
      void *active_signal;
    };
    struct ui_scroll_spy_internal *internal =
        (struct ui_scroll_spy_internal *)spy;

    void *saved_obs = internal->observer;
    internal->observer = NULL;
    {
      ui_error_t rc_cleanup = ui_scroll_spy_add_target(spy, ghost, 4);
      assert(rc_cleanup == UI_ERROR_NONE);
    }

    /* This removes ghost from spy->targets but NOT from the observer...
     * actually if we added it when observer was NULL, it was NEVER added to the
     * observer! */
    {
      ui_error_t rc_cleanup = ui_scroll_spy_remove_target(spy, ghost);
      assert(rc_cleanup == UI_ERROR_NONE);
    }

    /* Wait! If we want it in the observer but not in targets, we must add it
     * when observer is NOT NULL, then remove it when observer IS NULL! */
    internal->observer = saved_obs;
    {
      ui_error_t rc_cleanup = ui_scroll_spy_add_target(spy, ghost, 4);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    internal->observer = NULL;
    {
      ui_error_t rc_cleanup = ui_scroll_spy_remove_target(spy, ghost);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    internal->observer = saved_obs;
    /* Observer still tracks ghost, but spy doesn't know about it. Evaluates it
     * -> hits loop finish AND best_id == -1 with active_signal */
    {
      ui_error_t rc_cleanup = ui_scroll_spy_evaluate(spy);
      assert(rc_cleanup == UI_ERROR_NONE);
    }

    /* Clean up observer so it doesn't crash */
    {
      ui_error_t rc_cleanup = ui_intersection_observer_unobserve(
          (struct ui_intersection_observer *)internal->observer, ghost);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  rc = ui_scroll_spy_add_target(spy, target1, 1);
  if (rc != UI_ERROR_NONE)
    return 1;
  rc = ui_scroll_spy_evaluate(spy);
  if (rc != UI_ERROR_NONE) {
    printf("Expected NONE from scroll evaluate, got %d\n", rc);
    return 1;
  }

  /* test evaluate invalid args */
  rc = ui_scroll_spy_evaluate(NULL);
  if (rc != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  {
    ui_error_t rc_cleanup = ui_effect_destroy(eff);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_signal_destroy(sig);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_scroll_spy_destroy(spy);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

#ifdef UI_TEST_MOCK_ALLOC
static int test_scroll_spy_mock_errors(void) {
  struct ui_scroll_spy *spy = NULL;
  struct ui_dom_node *target1 = (struct ui_dom_node *)0x10;
  struct ui_signal *sig = NULL;
  union ui_signal_payload init_val;
  ui_error_t rc;

  rc = ui_scroll_spy_create(&spy);
  assert(rc == UI_ERROR_NONE);

  init_val.int_val = -1;
  rc = ui_signal_create(NULL, init_val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig);
  assert(rc == UI_ERROR_NONE);

  rc = ui_scroll_spy_bind_active_section(spy, sig);
  assert(rc == UI_ERROR_NONE);

  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  assert(rc == UI_ERROR_NONE);

  rc = ui_scroll_spy_add_target(spy, target1, 1);
  assert(rc == UI_ERROR_NONE);

  /* Test 1: mock signal set fail in on_intersection */
  g_scroll_spy_mock_fail = 1;
  rc = ui_scroll_spy_evaluate(spy);
  assert(rc == UI_ERROR_NONE);
  g_scroll_spy_mock_fail = 0;

  /* Test 2: mock observer destroy fail in set_root */
  g_scroll_spy_mock_fail = 2;
  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  assert(rc == UI_ERROR_UNKNOWN);
  g_scroll_spy_mock_fail = 0;

  /* Test 3: mock subscribe fail in set_root */
  g_scroll_spy_mock_fail = 3;
  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  assert(rc == UI_ERROR_UNKNOWN);
  g_scroll_spy_mock_fail = 0;

  /* Re-initialize set_root cleanly so spy->observer is valid */
  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  assert(rc == UI_ERROR_NONE);

  /* Test 4: mock observe fail in set_root (with existing target) */
  g_scroll_spy_mock_fail = 4;
  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  assert(rc == UI_ERROR_UNKNOWN);
  g_scroll_spy_mock_fail = 0;

  /* Re-initialize set_root cleanly */
  rc = ui_scroll_spy_set_root(spy, NULL, 0);
  assert(rc == UI_ERROR_NONE);

  /* Test 4b: mock observe fail in add_target */
  g_scroll_spy_mock_fail = 4;
  rc = ui_scroll_spy_add_target(spy, (struct ui_dom_node *)0x20, 2);
  assert(rc == UI_ERROR_UNKNOWN);
  g_scroll_spy_mock_fail = 0;

  /* Test 5: mock unobserve fail in remove_target */
  g_scroll_spy_mock_fail = 5;
  rc = ui_scroll_spy_remove_target(spy, target1);
  assert(rc == UI_ERROR_UNKNOWN);
  g_scroll_spy_mock_fail = 0;

  /* Test 6: on_intersection with NULL observer */
  {
    struct ui_scroll_spy_internal {
      void *observer;
    };
    struct ui_scroll_spy_internal *internal =
        (struct ui_scroll_spy_internal *)spy;
    rc = test_ui_scroll_spy_call_on_intersection(spy, NULL);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);

    /* Test 7: on_intersection with non-intersecting entry while signal bound
     */
    rc = test_ui_scroll_spy_call_on_intersection(
        spy, (struct ui_intersection_observer *)internal->observer);
    assert(rc == UI_ERROR_NONE);
  }

  rc = ui_signal_destroy(sig);
  assert(rc == UI_ERROR_NONE);

  rc = ui_scroll_spy_destroy(spy);
  assert(rc == UI_ERROR_NONE);

  return 0;
}
#endif

int main(void) {
  int failed = 0;
  int f2;
  int f3;
  printf("Running ui_scroll_spy tests...\n");

  failed |= test_scroll_spy_lifecycle();
  if (failed)
    printf("test_scroll_spy_lifecycle failed\n");
  f2 = test_scroll_spy_targets();
  if (f2)
    printf("test_scroll_spy_targets failed\n");
  failed |= f2;
  f3 = test_scroll_spy_signal();
  if (f3)
    printf("test_scroll_spy_signal failed\n");
  failed |= f3;
#ifdef UI_TEST_MOCK_ALLOC
  failed |= test_scroll_spy_mock_errors();
#endif

  if (failed) {
    printf("Tests failed.\n");
    return 1;
  }

  printf("All tests passed.\n");
  return 0;
}
