/**
 * @file ui_test_mock_mem.c
 * @brief Mock memory allocator, fault-injection flags, and greatest.h OOM hook
 * storage.
 */

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "ui_test_mock_mem.h"
/* clang-format on */

int g_malloc_fail_countdown = -1;
int g_malloc_called = 0;
int g_ui_timer_clock_gettime_fail = 0;
int g_ui_clipboard_force_fallback = 0;
int g_mock_io_fail = 0;
int g_mock_thread_fail = 0;
int g_mock_append_child_fail_countdown = -1;
int g_mock_reactive_graph_fail = 0;

/** @brief Optional external malloc bridge callback (NULL uses CRT malloc). */
static ui_mock_alloc_hook_fn g_alloc_hook = NULL;
/** @brief Optional external realloc bridge callback (NULL uses CRT realloc). */
static ui_mock_realloc_hook_fn g_realloc_hook = NULL;
/** @brief Optional external free bridge callback (NULL uses CRT free). */
static ui_mock_free_hook_fn g_free_hook = NULL;

ui_error_t ui_mock_set_alloc_hooks(ui_mock_alloc_hook_fn alloc_fn,
                                   ui_mock_realloc_hook_fn realloc_fn,
                                   ui_mock_free_hook_fn free_fn) {
  if (alloc_fn == NULL || realloc_fn == NULL || free_fn == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  g_alloc_hook = alloc_fn;
  g_realloc_hook = realloc_fn;
  g_free_hook = free_fn;
  return UI_ERROR_NONE;
}

ui_error_t ui_mock_clear_alloc_hooks(void) {
  g_alloc_hook = NULL;
  g_realloc_hook = NULL;
  g_free_hook = NULL;
  return UI_ERROR_NONE;
}

void *ui_mock_malloc(size_t size) {
  g_malloc_called++;
  if (g_alloc_hook != NULL) {
    return g_alloc_hook(size);
  }
  if (g_malloc_fail_countdown == 0) {
    return NULL;
  }
  if (g_malloc_fail_countdown > 0) {
    g_malloc_fail_countdown--;
  }
  return malloc(size);
}

void *ui_mock_realloc(void *ptr, size_t size) {
  g_malloc_called++;
  if (g_realloc_hook != NULL) {
    return g_realloc_hook(ptr, size);
  }
  if (g_malloc_fail_countdown == 0) {
    return NULL;
  }
  if (g_malloc_fail_countdown > 0) {
    g_malloc_fail_countdown--;
  }
  return realloc(ptr, size);
}

void ui_mock_free(void *ptr) {
  if (g_free_hook != NULL) {
    g_free_hook(ptr);
    return;
  }
  free(ptr);
}

char *ui_mock_strdup(const char *src) {
  size_t len = 0U;
  char *copy = NULL;
  if (!src) {
    return NULL;
  }
  len = strlen(src);
  copy = (char *)ui_mock_malloc(len + 1U);
  if (copy) {
#if defined(_MSC_VER)
    strcpy_s(copy, len + 1U, src);
#else
    strcpy(copy, src);
#endif
  }
  return copy;
}

int g_mock_gles2_create_fail = 0;
int g_mock_gles2_destroy_fail = 0;
int g_mock_gles2_flush_fail = 0;
int g_native_init_fail = 0;
int g_gles_init_fail = 0;
int g_mock_append_child_fail = 0;
int g_mock_strcpy_fail = 0;
int g_mock_lock_contention = 0;
int g_mock_cg_fail = 0;
int g_md2_theme_mock_color_init_fail = 0;

ui_error_t ui_mock_strcpy_check(void) {
  static int calls = 0;
  if (g_mock_strcpy_fail == 0) {
    calls = 0;
    return UI_ERROR_NONE;
  }
  if (g_mock_strcpy_fail == 1) {
    calls = 0;
    g_mock_strcpy_fail = 0;
    return UI_ERROR_OUT_OF_MEMORY;
  }
  if (g_mock_strcpy_fail == 2) {
    if (++calls == 2) {
      calls = 0;
      g_mock_strcpy_fail = 0;
      return UI_ERROR_OUT_OF_MEMORY;
    }
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}
