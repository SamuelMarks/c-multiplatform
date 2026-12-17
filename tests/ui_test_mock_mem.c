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

void *ui_mock_malloc(size_t size) {
  g_malloc_called++;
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
  if (g_malloc_fail_countdown == 0) {
    return NULL;
  }
  if (g_malloc_fail_countdown > 0) {
    g_malloc_fail_countdown--;
  }
  return realloc(ptr, size);
}

void ui_mock_free(void *ptr) { free(ptr); }

char *ui_mock_strdup(const char *src) {
  size_t len;
  char *copy;
  if (!src)
    return NULL;
  len = strlen(src);
  copy = (char *)ui_mock_malloc(len + 1);
  if (copy) {
#if defined(_MSC_VER)
    strcpy_s(copy, len + 1, src);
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
