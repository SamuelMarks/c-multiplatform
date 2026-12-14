/* clang-format off */
#include "ui_section_index_base.h"
#include <assert.h>
#include <stddef.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

void test_ui_section_index_errs(void);

void test_ui_section_index_errs(void) {
  struct ui_section_index_base *index = NULL;
  const char *sections[] = {"A", "B", "C"};
  ui_error_t rc;

  rc = ui_section_index_base_create(&index);
  assert(rc == UI_ERROR_NONE);
  rc = ui_section_index_base_set_sections(index, sections, 3);
  assert(rc == UI_ERROR_NONE);
  rc = ui_section_index_base_set_active_section(index, 1);
  assert(rc == UI_ERROR_NONE);
  g_malloc_fail_countdown = 0;
  rc = ui_section_index_base_set_active_section(index, 2);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  g_malloc_fail_countdown = 0;
  rc = ui_section_index_base_set_active_section(index, 1);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;
  {
    ui_error_t rc_cleanup = ui_section_index_base_destroy(index);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
}
