/**
 * @file ui_datepicker_base.c
 * @brief ui_datepicker_base.c implementation.
 */
/* clang-format off */
#include "ui_datepicker_base.h"
#include "ui_datepicker_base_internal.h"
#include "ui_internal_mem.h"
#include "ui_input_base.h"
#include "ui_popover_base.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for datepicker tests. */
int g_datepicker_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_calendar_base_set_on_select.
 * @param cal Calendar instance.
 * @param cb Callback function.
 * @param ud User data.
 * @return UI_ERROR_NONE or simulated failure.
 */
static ui_error_t mock_dp_calendar_set_on_select(struct ui_calendar_base *cal,
                                                 ui_calendar_on_select_t cb,
                                                 void *ud) {
  if (g_datepicker_mock_fail == 1 ||
      (g_datepicker_mock_fail == 3 && cb == NULL)) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_calendar_base_set_on_select)(cal, cb, ud);
}
#undef ui_calendar_base_set_on_select
/** @cond */
#define ui_calendar_base_set_on_select mock_dp_calendar_set_on_select
/** @endcond */

/**
 * @brief Mock wrapper for ui_input_base_set_on_change.
 * @param inp Input instance.
 * @param cb Callback function.
 * @param ud User data.
 * @return UI_ERROR_NONE or simulated failure.
 */
static ui_error_t mock_dp_input_set_on_change(struct ui_input_base *inp,
                                              ui_input_on_change_t cb,
                                              void *ud) {
  if (g_datepicker_mock_fail == 2 || g_datepicker_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_input_base_set_on_change)(inp, cb, ud);
}
#undef ui_input_base_set_on_change
/** @cond */
#define ui_input_base_set_on_change mock_dp_input_set_on_change
/** @endcond */
#endif

/**
 * @brief Computes days in month (1..12) for a given year.
 * @param y Year value.
 * @param m Month value (1..12).
 * @return Number of days in the month.
 */
static int get_dp_days_in_month(int y, int m) {
  static const int k_days[12] = {31, 28, 31, 30, 31, 30,
                                 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 400 == 0) || (y % 4 == 0 && y % 100 != 0))) {
    return 29;
  }
  return k_days[m - 1];
}

/**
 * @brief Parses and validates an ISO YYYY-MM-DD date string.
 * @param text Non-NULL input text.
 * @param out_date Non-NULL output date structure.
 * @return 1 if valid date parsed, 0 otherwise.
 */
static int is_valid_date_str(const char *text, struct ui_date *out_date) {
  int y, m, d, days;
#if defined(_MSC_VER)
  if (sscanf_s(text, "%d-%d-%d", &y, &m, &d) != 3) {
    return 0;
  }
#else
  if (sscanf(text, "%d-%d-%d", &y, &m, &d) != 3) {
    return 0;
  }
#endif
  if (m < 1 || m > 12) {
    return 0;
  }
  days = get_dp_days_in_month(y, m);
  if (d < 1 || d > days) {
    return 0;
  }
  out_date->year = y;
  out_date->month = m;
  out_date->day = d;
  return 1;
}

/**
 * @brief Formats a date into a caller-validated buffer of size >= 11.
 * @param date Non-NULL date structure.
 * @param out_text Non-NULL destination buffer.
 * @param max_len Buffer capacity (>= 11).
 */
static void write_formatted_date(const struct ui_date *date, char *out_text,
                                 size_t max_len) {
#if defined(_MSC_VER)
  sprintf_s(out_text, max_len, "%04d-%02d-%02d", date->year, date->month,
            date->day);
#else
  sprintf(out_text + (max_len - max_len), "%04d-%02d-%02d", date->year,
          date->month, date->day);
#endif
}

/**
 * @brief Emits a CVA change notification if a listener is registered.
 * @param dp Datepicker instance.
 * @param date Selected date or NULL if cleared.
 * @return UI_ERROR_NONE on success, or callback error.
 */
static ui_error_t trigger_cva_change(struct ui_datepicker_base *dp,
                                     const struct ui_date *date);

/**
 * @brief ui_datepicker_on_calendar_select.
 * @param calendar Parameter calendar.
 * @param date Parameter date.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
ui_error_t ui_datepicker_on_calendar_select(struct ui_calendar_base *calendar,
                                            const struct ui_date *date,
                                            void *user_data) {
  struct ui_datepicker_base *datepicker =
      (struct ui_datepicker_base *)user_data;
  char text[32];
  ui_error_t rc;
  if (calendar) {
  }

  if (datepicker->is_syncing) {
    return UI_ERROR_NONE;
  }
  datepicker->is_syncing = 1;

  rc = ui_datepicker_format_date(date, text, sizeof(text));
  if (rc != UI_ERROR_NONE) {
    datepicker->is_syncing = 0;
    return rc;
  }

  rc = ui_input_base_set_text(datepicker->input, text);
  if (rc != UI_ERROR_NONE) {
    datepicker->is_syncing = 0;
    return rc;
  }

  /* Close popover after selection */
  rc = ui_popover_base_close(datepicker->popover);
  if (rc != UI_ERROR_NONE) {
    datepicker->is_syncing = 0;
    return rc;
  }

  rc = trigger_cva_change(datepicker, date);
  if (rc != UI_ERROR_NONE) {
    datepicker->is_syncing = 0;
    return rc;
  }
  datepicker->is_syncing = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_datepicker_on_input_change.
 * @param input Parameter input.
 * @param text Parameter text.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
ui_error_t ui_datepicker_on_input_change(struct ui_input_base *input,
                                         const char *text, void *user_data) {
  struct ui_datepicker_base *datepicker =
      (struct ui_datepicker_base *)user_data;
  struct ui_date parsed_date;
  ui_error_t rc;
  if (datepicker->is_syncing) {
    return UI_ERROR_NONE;
  }
  datepicker->is_syncing = 1;
  if (input) {
  }

  if (text && is_valid_date_str(text, &parsed_date)) {
    rc = ui_calendar_base_select_date(datepicker->calendar, &parsed_date);
    if (rc != UI_ERROR_NONE) {
      datepicker->is_syncing = 0;
      return rc;
    }
    rc = trigger_cva_change(datepicker, &parsed_date);
    if (rc != UI_ERROR_NONE) {
      datepicker->is_syncing = 0;
      return rc;
    }
    datepicker->is_syncing = 0;
    return UI_ERROR_NONE;
  }

  rc = ui_calendar_base_clear_selection(datepicker->calendar);
  if (rc != UI_ERROR_NONE) {
    datepicker->is_syncing = 0;
    return rc;
  }
  rc = trigger_cva_change(datepicker, NULL);
  if (rc != UI_ERROR_NONE) {
    datepicker->is_syncing = 0;
    return rc;
  }
  datepicker->is_syncing = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief trigger_cva_change.
 * @param dp Parameter dp.
 * @param date Parameter date.
 * @return Return value.
 */
static ui_error_t trigger_cva_change(struct ui_datepicker_base *dp,
                                     const struct ui_date *date) {
  union ui_signal_payload payload;
  /* Since memory ownership is complex for pointers across scopes,
     and ui_date can easily fit in an INT32 using bit-packing or
     we can just pass a pointer to a temporarily tracked/internal copy.
     For this application, we'll pack it into INT32 since Y/M/D is small.
     Year (12 bits), Month (4 bits), Day (5 bits) = 21 bits total. */
  if (dp->cva_on_change) {
    if (date) {
      payload.int_val = (date->year << 9) | (date->month << 5) | date->day;
    } else {
      payload.int_val = 0; /* 0 means no date selected */
    }
    return dp->cva_on_change(payload, dp->cva_on_change_user_data);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief datepicker_cva_write_value.
 * @param component Parameter component.
 * @param value Parameter value.
 * @return Return value.
 */
static ui_error_t datepicker_cva_write_value(void *component,
                                             union ui_signal_payload value) {
  struct ui_datepicker_base *dp = (struct ui_datepicker_base *)component;
  struct ui_date date;
  char text[32];
  ui_error_t rc;

  if (!dp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (dp->is_syncing) {
    return UI_ERROR_NONE;
  }
  dp->is_syncing = 1;

  if (value.int_val == 0) {
    rc = ui_input_base_set_text(dp->input, "");
    if (rc != UI_ERROR_NONE) {
      dp->is_syncing = 0;
      return rc;
    }
    rc = ui_calendar_base_clear_selection(dp->calendar);
    if (rc != UI_ERROR_NONE) {
      dp->is_syncing = 0;
      return rc;
    }
    dp->is_syncing = 0;
    return UI_ERROR_NONE;
  } else {
    date.year = (value.int_val >> 9) & 0xFFF;
    date.month = (value.int_val >> 5) & 0xF;
    date.day = value.int_val & 0x1F;

    write_formatted_date(&date, text, sizeof(text));

    rc = ui_input_base_set_text(dp->input, text);
    if (rc != UI_ERROR_NONE) {
      dp->is_syncing = 0;
      return rc;
    }
    rc = ui_calendar_base_select_date(dp->calendar, &date);
    if (rc != UI_ERROR_NONE) {
      dp->is_syncing = 0;
      return rc;
    }
    dp->is_syncing = 0;
    return UI_ERROR_NONE;
  }
}

/**
 * @brief datepicker_cva_register_on_change.
 * @param component Parameter component.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t datepicker_cva_register_on_change(
    void *component,
    ui_error_t (*callback)(union ui_signal_payload new_value, void *user_data),
    void *user_data) {
  struct ui_datepicker_base *dp = (struct ui_datepicker_base *)component;
  if (!dp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (dp->is_syncing) {
    return UI_ERROR_NONE;
  }
  dp->is_syncing = 1;
  dp->cva_on_change = callback;
  dp->cva_on_change_user_data = user_data;
  dp->is_syncing = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief datepicker_cva_register_on_touched.
 * @param component Parameter component.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t datepicker_cva_register_on_touched(
    void *component, ui_error_t (*callback)(void *user_data), void *user_data) {
  struct ui_datepicker_base *dp = (struct ui_datepicker_base *)component;
  if (!dp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (dp->is_syncing) {
    return UI_ERROR_NONE;
  }
  dp->is_syncing = 1;
  dp->cva_on_touched = callback;
  dp->cva_on_touched_user_data = user_data;
  dp->is_syncing = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief datepicker_cva_set_disabled_state.
 * @param component Parameter component.
 * @param is_disabled Parameter is_disabled.
 * @return Return value.
 */
static ui_error_t datepicker_cva_set_disabled_state(void *component,
                                                    int is_disabled) {
  struct ui_datepicker_base *dp = (struct ui_datepicker_base *)component;
  ui_error_t rc;

  if (!dp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (dp->is_syncing) {
    return UI_ERROR_NONE;
  }
  dp->is_syncing = 1;
  dp->is_disabled = is_disabled;

  rc = ui_input_base_set_disabled(dp->input, is_disabled);
  if (rc != UI_ERROR_NONE) {
    dp->is_syncing = 0;
    return rc;
  }
  dp->is_syncing = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Unhooks calendar selection callback during teardown.
 * @param cal Calendar instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
datepicker_unhook_calendar_destroy(struct ui_calendar_base *cal) {
  return ui_calendar_base_set_on_select(cal, NULL, NULL);
}

/**
 * @brief Unhooks input change callback during teardown.
 * @param inp Input instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t datepicker_unhook_input_destroy(struct ui_input_base *inp) {
  return ui_input_base_set_on_change(inp, NULL, NULL);
}

/**
 * @brief ui_datepicker_base_create.
 * @param out_datepicker Parameter out_datepicker.
 * @param input Parameter input.
 * @param popover Parameter popover.
 * @param calendar Parameter calendar.
 * @param out_cva Parameter out_cva.
 * @return Return value.
 */
ui_error_t ui_datepicker_base_create(
    struct ui_datepicker_base **out_datepicker, struct ui_input_base *input,
    struct ui_popover_base *popover, struct ui_calendar_base *calendar,
    struct ui_control_value_accessor *out_cva) {
  struct ui_datepicker_base *dp = NULL;
  int calendar_hooked = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_datepicker || !input || !popover || !calendar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dp = (struct ui_datepicker_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_datepicker_base));
  if (!dp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(dp, 0, sizeof(*dp));
  dp->input = input;
  dp->popover = popover;
  dp->calendar = calendar;

  rc = ui_calendar_base_set_on_select(calendar,
                                      ui_datepicker_on_calendar_select, dp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  calendar_hooked = 1;

  rc = ui_input_base_set_on_change(input, ui_datepicker_on_input_change, dp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (out_cva) {
    out_cva->write_value = datepicker_cva_write_value;
    out_cva->register_on_change = datepicker_cva_register_on_change;
    out_cva->register_on_touched = datepicker_cva_register_on_touched;
    out_cva->set_disabled_state = datepicker_cva_set_disabled_state;
  }

  *out_datepicker = dp;
  return UI_ERROR_NONE;

cleanup:
  if (calendar_hooked) {
    rc = ui_error_coalesce_destroy(
        rc, datepicker_unhook_calendar_destroy(calendar));
  }
  C_MULTIPLATFORM_FREE(dp);
  return rc;
}

/**
 * @brief ui_datepicker_base_destroy.
 * @param datepicker Parameter datepicker.
 * @return Return value.
 */
ui_error_t ui_datepicker_base_destroy(struct ui_datepicker_base *datepicker) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!datepicker) {
    return UI_ERROR_NONE;
  }

  /* Unhook to prevent dangling pointer if input/calendar outlives datepicker */
  if (datepicker->calendar) {
    rc = ui_error_coalesce_destroy(
        rc, datepicker_unhook_calendar_destroy(datepicker->calendar));
  }
  if (datepicker->input) {
    rc = ui_error_coalesce_destroy(
        rc, datepicker_unhook_input_destroy(datepicker->input));
  }
  C_MULTIPLATFORM_FREE(datepicker);
  return rc;
}

/**
 * @brief ui_datepicker_parse_date.
 * @param text Parameter text.
 * @param out_date Parameter out_date.
 * @return Return value.
 */
ui_error_t ui_datepicker_parse_date(const char *text,
                                    struct ui_date *out_date) {
  if (!text || !out_date) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!is_valid_date_str(text, out_date)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief ui_datepicker_format_date.
 * @param date Parameter date.
 * @param out_text Parameter out_text.
 * @param max_len Parameter max_len.
 * @return Return value.
 */
ui_error_t ui_datepicker_format_date(const struct ui_date *date, char *out_text,
                                     int max_len) {
  if (!date || !out_text || max_len < 11) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  write_formatted_date(date, out_text, (size_t)max_len);
  return UI_ERROR_NONE;
}

/**
 * @brief ui_datepicker_base_sync.
 * @param datepicker Parameter datepicker.
 * @return Return value.
 */
ui_error_t ui_datepicker_base_sync(struct ui_datepicker_base *datepicker) {
  const char *text = NULL;
  ui_error_t rc;

  if (!datepicker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_input_base_get_text(datepicker->input, &text);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_datepicker_on_input_change(datepicker->input, text, datepicker);
}
