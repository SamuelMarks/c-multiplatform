/* clang-format off */
#include "../include/ui_auth.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
/* clang-format on */

extern int g_auth_mock_fail;

extern int g_malloc_fail_countdown;

/* Mock free from standard library for test purposes since mock allocator isn't
 * exposed directly via a shared header in tests in the same way */
extern void C_MULTIPLATFORM_FREE(void *ptr);

static int g_auth_success = 0;

static ui_error_t on_auth_resolved(void *result_ptr, void *user_data,
                                   void **out_result) {
  enum ui_auth_result *res = (enum ui_auth_result *)result_ptr;
  if (out_result) {
  }
  if (user_data) {
  }
  if (res && *res == UI_AUTH_RESULT_SUCCESS) {
    g_auth_success = 1;
  }
  if (res) {
    C_MULTIPLATFORM_FREE(
        res); /* Free the dynamically allocated result from the mock */
  }
  return UI_ERROR_NONE;
}

static ui_error_t on_auth_resolved_fail(void *result_ptr, void *user_data,
                                        void **out_result) {
  enum ui_auth_result *res = (enum ui_auth_result *)result_ptr;
  if (out_result) {
  }
  if (user_data) {
  }
  if (res) {
    C_MULTIPLATFORM_FREE(res);
  }
  return UI_ERROR_UNKNOWN;
}

static ui_error_t on_auth_rejected(ui_error_t err, void *user_data,
                                   void **out_result) {
  if (out_result) {
  }
  if (user_data) {
  }
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "Auth promise rejected: %d\n", (int)err);
  }
  return UI_ERROR_NONE;
}

int main(void) {
  struct ui_promise *promise = NULL;
  struct ui_auth_request_config config = {0};
  ui_error_t rc;
  int is_supported = 0;
  int i;

  /* Invalid arguments */
  assert(ui_auth_is_supported(NULL) == UI_ERROR_INVALID_ARGUMENT);
  assert(ui_auth_request_async(NULL, promise) == UI_ERROR_INVALID_ARGUMENT);

  rc = ui_auth_is_supported(&is_supported);
  if (rc != UI_ERROR_NONE || !is_supported) {
    fprintf(stderr, "ui_auth_is_supported failed\n");
    return 1;
  }

  rc = ui_promise_create(&promise);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "ui_promise_create failed\n");
    return 1;
  }

  assert(ui_auth_request_async(&config, NULL) == UI_ERROR_INVALID_ARGUMENT);

  config.reason = "Test Authentication";
  config.cancel_title = "Cancel";
  config.allow_device_credential = 1;

  /* OOM loops */
  for (i = 0; i < 2; i++) {
    struct ui_promise *p = NULL;
    {
      ui_error_t rc_cleanup = ui_promise_create(&p);
      if (rc_cleanup != UI_ERROR_NONE) {
        return 1;
      }
    }
    g_malloc_fail_countdown = i;
    rc = ui_auth_request_async(&config, p);
    if (rc == UI_ERROR_NONE) {
      /* If the second allocation fails, it rejects the promise and still
       * returns NONE */
    }
    g_malloc_fail_countdown = -1;
    {
      ui_error_t rc_cleanup = ui_promise_destroy(p);
      if (rc_cleanup != UI_ERROR_NONE) {
        return 1;
      }
    }
  }

  rc = ui_promise_then(promise, on_auth_resolved, on_auth_rejected, NULL, NULL);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "ui_promise_then failed\n");
    return 1;
  }

  rc = ui_auth_request_async(&config, promise);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "ui_auth_request_async failed\n");
    return 1;
  }

  if (!g_auth_success) {
    fprintf(stderr, "Auth did not succeed\n");
    return 1;
  }

  {
    ui_error_t rc_cleanup = ui_promise_destroy(promise);
    if (rc_cleanup != UI_ERROR_NONE) {
      return 1;
    }
  }

#ifdef UI_TEST_MOCK_ALLOC
  {

    rc = ui_promise_create(&promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }
    g_auth_mock_fail = 1;
    rc = ui_auth_request_async(&config, promise);
    if (rc != UI_ERROR_UNKNOWN) {
      return 1;
    }
    g_auth_mock_fail = 0;
    rc = ui_promise_destroy(promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }

    rc = ui_promise_create(&promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }
    g_malloc_fail_countdown = 1;
    g_auth_mock_fail = 2;
    rc = ui_auth_request_async(&config, promise);
    if (rc != UI_ERROR_UNKNOWN) {
      return 1;
    }
    g_malloc_fail_countdown = -1;
    g_auth_mock_fail = 0;
    rc = ui_promise_destroy(promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }

    /* Fail ui_promise_get_state in unsettled_auth_result_destroy */
    rc = ui_promise_create(&promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }
    g_auth_mock_fail = 3;
    rc = ui_auth_request_async(&config, promise);
    if (rc != UI_ERROR_UNKNOWN) {
      return 1;
    }
    g_auth_mock_fail = 0;
    rc = ui_promise_destroy(promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }

    /* Fulfilled promise whose on_resolve returns error */
    rc = ui_promise_create(&promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }
    rc = ui_promise_then(promise, on_auth_resolved_fail, NULL, NULL, NULL);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }
    rc = ui_auth_request_async(&config, promise);
    if (rc != UI_ERROR_UNKNOWN) {
      return 1;
    }
    rc = ui_promise_destroy(promise);
    if (rc != UI_ERROR_NONE) {
      return 1;
    }
  }
#endif

  printf("test_ui_auth passed\n");
  return 0;
}
