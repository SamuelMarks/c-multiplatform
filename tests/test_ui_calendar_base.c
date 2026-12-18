/**
 * @file test_ui_calendar_base.c
 * @brief Core unit tests for ui_calendar_base math, selection, and
 * ui_datepicker_base lifecycle.
 */

/* clang-format off */
#include "../include/ui_calendar_base.h"
#include "../include/ui_datepicker_base.h"
#include "../include/ui_input_base.h"
#include "../include/ui_popover_base.h"
#include "../include/ui_error.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

static int test_calendar_math(void) {
  {
    int is_leap = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_is_leap_year(2000, &is_leap);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (is_leap != 1) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int is_leap = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_is_leap_year(1900, &is_leap);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (is_leap != 0) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int is_leap = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_is_leap_year(2004, &is_leap);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (is_leap != 1) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int is_leap = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_is_leap_year(2001, &is_leap);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (is_leap != 0) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int days = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_days_in_month(2024, 2, &days);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (days != 29) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int days = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_days_in_month(2023, 2, &days);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (days != 28) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int days = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_days_in_month(2024, 4, &days);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (days != 30) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int days = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_days_in_month(2024, 1, &days);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (days != 31) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  {
    int days = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_days_in_month(2024, 13, &days);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    if (days != 0) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }

  /* Jan 1, 2024 was a Monday (1) */
  {
    enum ui_day_of_week tmp_dow;
    if (ui_calendar_get_day_of_week(2024, 1, 1, &tmp_dow) != UI_ERROR_NONE ||
        tmp_dow != UI_MONDAY) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }

  /* Dec 31, 2023 was a Sunday (0) */
  {
    enum ui_day_of_week tmp_dow;
    if (ui_calendar_get_day_of_week(2023, 12, 31, &tmp_dow) != UI_ERROR_NONE ||
        tmp_dow != UI_SUNDAY) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }

  /* Feb 29, 2024 was a Thursday (4) */
  {
    enum ui_day_of_week tmp_dow;
    if (ui_calendar_get_day_of_week(2024, 2, 29, &tmp_dow) != UI_ERROR_NONE ||
        tmp_dow != UI_THURSDAY) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }

  /* Error paths for math */
  if (ui_calendar_is_leap_year(2024, NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (ui_calendar_days_in_month(2024, 1, NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (ui_calendar_get_day_of_week(2024, 1, 1, NULL) !=
      UI_ERROR_INVALID_ARGUMENT) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  /* Invalid dates in day of week */
  {
    enum ui_day_of_week dow;
    if (ui_calendar_get_day_of_week(2024, 13, 1, &dow) !=
        UI_ERROR_OUT_OF_BOUNDS) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
    if (ui_calendar_get_day_of_week(2024, 1, 32, &dow) !=
        UI_ERROR_OUT_OF_BOUNDS) {
      printf("Failed at %d\n", __LINE__);
      return 1;
    }
  }
  return 0;
}

static int test_calendar_base(void) {
  struct ui_calendar_base *cal = NULL;
  struct ui_date min_date = {2024, 1, 15};
  struct ui_date max_date = {2024, 1, 25};
  struct ui_date target = {2024, 1, 20};
  struct ui_date invalid_target = {2024, 1, 10};
  struct ui_date invalid_day = {2024, 2, 30};
  struct ui_date invalid_day_zero = {2024, 2, 0};
  struct ui_date out;
  struct ui_date grid[42];
  int count;

  if (ui_calendar_base_create(&cal, NULL) != UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_set_min_date(cal, &min_date);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_set_max_date(cal, &max_date);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  if (ui_calendar_base_select_date(cal, &target) != UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (ui_calendar_base_get_selected_date(cal, &out) != UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (out.year != 2024 || out.month != 1 || out.day != 20) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  if (ui_calendar_base_select_date(cal, &invalid_target) !=
      UI_ERROR_OUT_OF_BOUNDS) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (ui_calendar_base_select_date(cal, &invalid_day) !=
      UI_ERROR_OUT_OF_BOUNDS) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (ui_calendar_base_select_date(cal, &invalid_day_zero) !=
      UI_ERROR_OUT_OF_BOUNDS) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_clear_selection(cal);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  if (ui_calendar_base_get_selected_date(cal, &out) != UI_ERROR_NOT_FOUND) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  /* Test grid generation for Feb 2024 */
  {
    ui_error_t rc_cleanup = ui_calendar_base_set_view_month(cal, 2024, 2);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_set_start_of_week(cal, UI_SUNDAY);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  if (ui_calendar_base_get_month_grid(cal, grid, &count) != UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (count != 42) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  if (grid[0].month != 1 || grid[0].day != 28) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (grid[4].month != 2 || grid[4].day != 1) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (grid[33].month != 3 || grid[33].day != 1) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  {
    ui_error_t rc_cleanup = ui_calendar_base_destroy(cal);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  return 0;
}

static int test_datepicker_base(void) {
  struct ui_datepicker_base *dp = NULL;
  struct ui_input_base *input = NULL;
  struct ui_popover_base *popover = NULL;
  struct ui_calendar_base *cal = NULL;
  struct ui_date parsed;
  char text[32];
  {
    ui_error_t rc_cleanup = ui_input_base_create(&input);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_popover_base_create(&popover);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_create(&cal, NULL);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  if (ui_datepicker_base_create(&dp, input, popover, cal, NULL) !=
      UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  if (ui_datepicker_parse_date("2024-02-29", &parsed) != UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (parsed.year != 2024 || parsed.month != 2 || parsed.day != 29) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  if (ui_datepicker_parse_date("2023-02-29", &parsed) == UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  parsed.year = 2024;
  parsed.month = 12;
  parsed.day = 5;
  if (ui_datepicker_format_date(&parsed, text, sizeof(text)) != UI_ERROR_NONE) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }
  if (strcmp(text, "2024-12-05") != 0) {
    printf("Failed at %d\n", __LINE__);
    return 1;
  }

  {
    ui_error_t rc_cleanup = ui_datepicker_base_destroy(dp);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_destroy(cal);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_popover_base_destroy(popover);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_input_base_destroy(input);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  return 0;
}

static struct ui_datepicker_base *g_mock_dp_for_reentrancy = NULL;
static struct ui_control_value_accessor g_mock_cva_for_reentrancy;

static ui_error_t mock_dp_cva_change(union ui_signal_payload val, void *data) {
  int *c = (int *)data;
  union ui_signal_payload u_val = val;
  val = u_val;
  if (c)
    (*c)++;

  if (g_mock_dp_for_reentrancy) {
    union ui_signal_payload dummy;
    ui_error_t rc;
    dummy.int_val = 0;
    rc = g_mock_cva_for_reentrancy.write_value(g_mock_dp_for_reentrancy, dummy);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = g_mock_cva_for_reentrancy.register_on_change(g_mock_dp_for_reentrancy,
                                                      NULL, NULL);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = g_mock_cva_for_reentrancy.register_on_touched(g_mock_dp_for_reentrancy,
                                                       NULL, NULL);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = g_mock_cva_for_reentrancy.set_disabled_state(g_mock_dp_for_reentrancy,
                                                      1);
    if (rc != UI_ERROR_NONE)
      return rc;
  }
  return UI_ERROR_NONE;
}

static ui_error_t mock_dp_cva_touched(void *data) {
  int *c = (int *)data;
  if (c)
    (*c)++;
  return UI_ERROR_NONE;
}

static int test_datepicker_coverage(void) {
  struct ui_datepicker_base *dp = NULL;
  struct ui_input_base *input = NULL;
  struct ui_popover_base *popover = NULL;
  struct ui_calendar_base *cal = NULL;
  struct ui_control_value_accessor cva;
  struct ui_date dt = {2024, 5, 10};
  char text[32];
  int changes = 0, touches = 0;
  union ui_signal_payload val;

  {
    ui_error_t rc_cleanup = ui_input_base_create(&input);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_popover_base_create(&popover);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_create(&cal, NULL);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* null checks */
  if (ui_datepicker_base_create(NULL, input, popover, cal, &cva) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_base_create(&dp, NULL, popover, cal, &cva) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_base_create(&dp, input, NULL, cal, &cva) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_base_create(&dp, input, popover, NULL, &cva) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;

  /* OOM */
  g_malloc_fail_countdown = 0;
  if (ui_datepicker_base_create(&dp, input, popover, cal, &cva) !=
      UI_ERROR_OUT_OF_MEMORY)
    return 1;
  g_malloc_fail_countdown = -1;

  {
    ui_error_t rc_cleanup = ui_datepicker_base_destroy(NULL);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  if (ui_datepicker_parse_date(NULL, &dt) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_parse_date("2024-05-10", NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_parse_date("not-a-date", &dt) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_parse_date("2024-13-10", &dt) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_parse_date("2024-05-32", &dt) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  if (ui_datepicker_format_date(NULL, text, sizeof(text)) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_format_date(&dt, NULL, sizeof(text)) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (ui_datepicker_format_date(&dt, text, 10) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  if (ui_datepicker_base_sync(NULL) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  if (ui_datepicker_base_create(&dp, input, popover, cal, &cva) !=
      UI_ERROR_NONE)
    return 1;

  /* Trigger change BEFORE CVA is registered to hit return UI_ERROR_NONE path */
  {
    struct ui_date picked = {2024, 1, 1};
    {
      ui_error_t rc_cleanup = ui_calendar_base_select_date(cal, &picked);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  val.int_val = 0;
  if (cva.write_value(NULL, val) != UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (cva.register_on_change(NULL, mock_dp_cva_change, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (cva.register_on_touched(NULL, mock_dp_cva_touched, NULL) !=
      UI_ERROR_INVALID_ARGUMENT)
    return 1;
  if (cva.set_disabled_state(NULL, 1) != UI_ERROR_INVALID_ARGUMENT)
    return 1;

  assert(cva.register_on_change(dp, mock_dp_cva_change, &changes) ==
         UI_ERROR_NONE);
  assert(cva.register_on_touched(dp, mock_dp_cva_touched, &touches) ==
         UI_ERROR_NONE);
  assert(cva.set_disabled_state(dp, 1) == UI_ERROR_NONE);

  g_mock_dp_for_reentrancy = dp;
  g_mock_cva_for_reentrancy = cva;

  val.int_val = (2024 << 9) | (5 << 5) | 10;
  assert(cva.write_value(dp, val) == UI_ERROR_NONE);
  val.int_val = 0;
  assert(cva.write_value(dp, val) == UI_ERROR_NONE);

  {
    struct ui_date picked = {2024, 5, 20};
    {
      ui_error_t rc_cleanup = ui_calendar_base_select_date(cal, &picked);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  g_mock_dp_for_reentrancy = NULL;

  {
    ui_error_t rc_cleanup = ui_input_base_set_text(input, "2024-06-15");
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_input_base_set_text(input, "invalid");
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_input_base_set_text(input, "2024-07-20");
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_datepicker_base_sync(dp);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  /* Error paths for set_text allocations inside on_calendar_select / cva_write
   */
  {
    struct ui_date picked = {2024, 5, 21};
    g_malloc_fail_countdown = 0;
    {
      ui_error_t rc_cleanup = ui_calendar_base_select_date(cal, &picked);
      assert(rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
    }
    g_malloc_fail_countdown = -1;
  }
  {
    val.int_val = (2024 << 9) | (5 << 5) | 10;
    g_malloc_fail_countdown = 0;
    assert(cva.write_value(dp, val) == UI_ERROR_OUT_OF_MEMORY);
    g_malloc_fail_countdown = -1;
  }
  {
    val.int_val = 0;
    g_malloc_fail_countdown = 0;
    assert(cva.write_value(dp, val) == UI_ERROR_OUT_OF_MEMORY);
    g_malloc_fail_countdown = -1;
  }
  /* Error path for select_date due to out of bounds */
  {
    struct ui_date max_dt = {2024, 8, 1};
    {
      ui_error_t rc_cleanup = ui_calendar_base_set_max_date(cal, &max_dt);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_input_base_set_text(input, "2024-09-01");
      assert(rc_cleanup == UI_ERROR_OUT_OF_BOUNDS);
    }
    {
      ui_error_t rc_cleanup = ui_datepicker_base_sync(dp);
      assert(rc_cleanup == UI_ERROR_OUT_OF_BOUNDS);
    }

    val.int_val = (2024 << 9) | (9 << 5) | 1;
    assert(cva.write_value(dp, val) == UI_ERROR_OUT_OF_BOUNDS);
  }

  {
    ui_error_t rc_cleanup = ui_datepicker_base_destroy(dp);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_calendar_base_destroy(cal);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_popover_base_destroy(popover);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_input_base_destroy(input);
    assert(rc_cleanup == UI_ERROR_NONE);
  }

  return 0;
}

int main(void) {
  int failed = 0;

  printf("Running ui_calendar_base & ui_datepicker_base tests...\n");

  failed |= test_calendar_math();
  failed |= test_calendar_base();
  failed |= test_datepicker_base();
  failed |= test_datepicker_coverage();

  if (failed) {
    printf("Tests failed at %d\n", __LINE__);
    return 1;
  }

  printf("All tests passed.\n");
  return 0;
}
