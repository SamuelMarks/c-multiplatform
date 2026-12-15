/**
 * @file test_ui_page_control_base.c
 * @brief Unit tests for ui_page_control_base.
 */
/* clang-format off */
#include "ui_page_control_base.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_page_control_mock_fail;
extern int g_malloc_fail_countdown;

/**
 * @brief Tests normal page control creation, page count/index updates, signal
 * binding, and destruction.
 */
static void test_page_control_base(void) {
  struct ui_page_control_base *control = NULL;
  ui_error_t err = UI_ERROR_NONE;
  const char *attr_val = NULL;
  struct ui_signal *signal = (struct ui_signal *)0x1234;

  err = ui_page_control_base_create(&control);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "ui_page_control_base_create failed\n");
    exit(1);
  }

  err = ui_page_control_base_set_number_of_pages(control, 5);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "ui_page_control_base_set_number_of_pages failed\n");
    exit(1);
  }

  err = ui_page_control_base_set_current_page(control, 2);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "ui_page_control_base_set_current_page failed\n");
    exit(1);
  }

  err = ui_dom_node_get_attribute(control->base.shadow_root, "data-total-pages",
                                  &attr_val);
  if (err != UI_ERROR_NONE || strcmp(attr_val, "5") != 0) {
    fprintf(stderr, "ui_page_control_base_set_number_of_pages did not set "
                    "attribute correctly\n");
    exit(1);
  }

  err = ui_dom_node_get_attribute(control->base.shadow_root,
                                  "data-current-page", &attr_val);
  if (err != UI_ERROR_NONE || strcmp(attr_val, "2") != 0) {
    fprintf(stderr, "ui_page_control_base_set_current_page did not set "
                    "attribute correctly\n");
    exit(1);
  }

  err = ui_page_control_base_bind_current_page(control, signal);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "ui_page_control_base_bind_current_page failed\n");
    exit(1);
  }
  if (control->current_page_signal != signal) {
    fprintf(stderr,
            "ui_page_control_base_bind_current_page did not set signal\n");
    exit(1);
  }

  /* Verify stylesheets/properties on base are also cleaned up by destroy */
  err = ui_component_set_property(&control->base, "--dot-size", "8px");
  if (err != UI_ERROR_NONE) {
    exit(1);
  }

  err = ui_page_control_base_destroy(control);
  if (err != UI_ERROR_NONE) {
    exit(1);
  }
}

/**
 * @brief Tests error paths and mock destructor failure handling.
 */
static void test_page_control_base_errors(void) {
  struct ui_page_control_base *control = NULL;
  ui_error_t err = UI_ERROR_NONE;

  if (ui_page_control_base_create(NULL) != UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }
  if (ui_page_control_base_set_number_of_pages(NULL, 1) !=
      UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }
  if (ui_page_control_base_set_current_page(NULL, 1) !=
      UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }
  if (ui_page_control_base_bind_current_page(NULL, NULL) !=
      UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }

  err = ui_page_control_base_create(&control);
  if (err != UI_ERROR_NONE) {
    exit(1);
  }

  if (ui_page_control_base_set_number_of_pages(control, -1) !=
      UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }
  if (ui_page_control_base_set_current_page(control, -1) !=
      UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }

  if (ui_page_control_base_destroy(NULL) != UI_ERROR_INVALID_ARGUMENT) {
    exit(1);
  }

  err = ui_page_control_base_destroy(control);
  if (err != UI_ERROR_NONE) {
    exit(1);
  }
  control = NULL;

#ifdef UI_TEST_MOCK_ALLOC
  {
    err = ui_page_control_base_create(&control);
    if (err != UI_ERROR_NONE) {
      exit(1);
    }
    g_page_control_mock_fail = 2;
    if (ui_page_control_base_destroy(control) != UI_ERROR_UNKNOWN) {
      exit(1);
    }
    g_page_control_mock_fail = 0;
    control = NULL;

    err = ui_page_control_base_create(&control);
    if (err != UI_ERROR_NONE) {
      exit(1);
    }
    g_page_control_mock_fail = 1;
    if (ui_page_control_base_destroy(control) != UI_ERROR_UNKNOWN) {
      exit(1);
    }
    g_page_control_mock_fail = 0;
    control = NULL;
  }
#endif

  /* Test destroy with NULL shadow_root */
  err = ui_page_control_base_create(&control);
  if (err != UI_ERROR_NONE) {
    exit(1);
  }
  if (control->base.shadow_root) {
    ui_error_t rc_sr = ui_dom_node_destroy(control->base.shadow_root);
    if (rc_sr != UI_ERROR_NONE) {
      exit(1);
    }
    control->base.shadow_root = NULL;
  }
  err = ui_page_control_base_destroy(control);
  if (err != UI_ERROR_NONE) {
    exit(1);
  }
}

/**
 * @brief Tests OOM countdowns across page control creation and mutation.
 */
static void test_page_control_base_oom(void) {
  struct ui_page_control_base *control = NULL;
  int countdown = 0;

  for (countdown = 0; countdown < 5; countdown++) {
    g_malloc_fail_countdown = countdown;
    if (ui_page_control_base_create(&control) == UI_ERROR_NONE) {
      ui_error_t rc_cleanup = UI_ERROR_NONE;
      g_malloc_fail_countdown = -1;
      rc_cleanup = ui_page_control_base_destroy(control);
      if (rc_cleanup != UI_ERROR_NONE) {
        exit(1);
      }
      control = NULL;
    }
  }
  g_malloc_fail_countdown = -1;

#ifdef UI_TEST_MOCK_ALLOC
  {
    g_page_control_mock_fail = 1;
    g_malloc_fail_countdown = 1;
    if (ui_page_control_base_create(&control) == UI_ERROR_NONE) {
      exit(1);
    }

    g_page_control_mock_fail = 2;
    g_malloc_fail_countdown = 3;
    if (ui_page_control_base_create(&control) == UI_ERROR_NONE) {
      exit(1);
    }

    g_page_control_mock_fail = 0;
    g_malloc_fail_countdown = -1;
  }
#endif

  if (ui_page_control_base_create(&control) == UI_ERROR_NONE) {
    for (countdown = 0; countdown < 10; countdown++) {
      ui_error_t rc_set = UI_ERROR_NONE;
      g_malloc_fail_countdown = countdown;
      rc_set = ui_page_control_base_set_number_of_pages(control, 10);
      if (rc_set != UI_ERROR_NONE && rc_set != UI_ERROR_OUT_OF_MEMORY) {
        exit(1);
      }
      g_malloc_fail_countdown = -1;
    }
    for (countdown = 0; countdown < 10; countdown++) {
      ui_error_t rc_set = UI_ERROR_NONE;
      g_malloc_fail_countdown = countdown;
      rc_set = ui_page_control_base_set_current_page(control, 5);
      if (rc_set != UI_ERROR_NONE && rc_set != UI_ERROR_OUT_OF_MEMORY) {
        exit(1);
      }
      g_malloc_fail_countdown = -1;
    }
    {
      ui_error_t rc_cleanup = ui_page_control_base_destroy(control);
      if (rc_cleanup != UI_ERROR_NONE) {
        exit(1);
      }
    }
  }
}

/**
 * @brief Entry point for ui_page_control_base unit tests.
 *
 * @return 0 on success.
 */
int main(void) {
  test_page_control_base();
  test_page_control_base_errors();
  test_page_control_base_oom();
  printf("test_ui_page_control_base passed\n");
  return 0;
}
