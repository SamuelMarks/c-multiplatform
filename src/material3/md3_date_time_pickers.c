/**
 * @file md3_date_time_pickers.c
 * @brief Implementation of Material 3 Date and Time Pickers.
 */

/* clang-format off */
#include "material3/md3_date_time_pickers.h"
#include "ui_internal_mem.h"
#include "ui_component.h"
#include "ui_input_base.h"
#include "ui_date_range_picker_base.h"
#include "ui_popover_base.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure injection selector for MD3 pickers tests. */
int g_md3_pickers_mock_fail = 0;

/** @brief Mock wrapper for ui_datepicker_base_destroy. */
static ui_error_t mock_datepicker_base_destroy(struct ui_datepicker_base *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_datepicker_base_destroy)(p));
}
#undef ui_datepicker_base_destroy
/** @cond */
#define ui_datepicker_base_destroy mock_datepicker_base_destroy
/** @endcond */
/** @brief Mock wrapper for ui_calendar_base_destroy. */
static ui_error_t mock_calendar_base_destroy(struct ui_calendar_base *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_calendar_base_destroy)(p));
}
#undef ui_calendar_base_destroy
/** @cond */
#define ui_calendar_base_destroy mock_calendar_base_destroy
/** @endcond */
/** @brief Mock wrapper for ui_popover_base_destroy. */
static ui_error_t mock_popover_base_destroy(struct ui_popover_base *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 3) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_popover_base_destroy)(p));
}
#undef ui_popover_base_destroy
/** @cond */
#define ui_popover_base_destroy mock_popover_base_destroy
/** @endcond */
/** @brief Mock wrapper for ui_input_base_destroy. */
static ui_error_t mock_input_base_destroy(struct ui_input_base *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 4) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_input_base_destroy)(p));
}
#undef ui_input_base_destroy
/** @cond */
#define ui_input_base_destroy mock_input_base_destroy
/** @endcond */
/** @brief Mock wrapper for ui_component_destroy. */
static ui_error_t mock_component_destroy(struct ui_component *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 5) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(p));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_component_destroy
/** @endcond */
/** @brief Mock wrapper for ui_date_range_picker_base_destroy. */
static ui_error_t
mock_date_range_picker_base_destroy(struct ui_date_range_picker_base *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 6) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc,
                                   (ui_date_range_picker_base_destroy)(p));
}
#undef ui_date_range_picker_base_destroy
/** @cond */
#define ui_date_range_picker_base_destroy mock_date_range_picker_base_destroy
/** @endcond */
/** @brief Mock wrapper for ui_timepicker_base_destroy. */
static ui_error_t mock_timepicker_base_destroy(struct ui_timepicker_base *p) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_pickers_mock_fail == 7) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_timepicker_base_destroy)(p));
}
#undef ui_timepicker_base_destroy
/** @cond */
#define ui_timepicker_base_destroy mock_timepicker_base_destroy
/** @endcond */
/** @brief Forward declaration of ui_date_range_picker_base_select_date. */
extern ui_error_t
ui_date_range_picker_base_select_date(struct ui_date_range_picker_base *,
                                      const struct ui_date *);
/** @brief Mock wrapper for ui_date_range_picker_base_select_date. */
static ui_error_t
mock_date_range_picker_base_select_date(struct ui_date_range_picker_base *p,
                                        const struct ui_date *d) {
  if (g_md3_pickers_mock_fail == 8)
    return UI_ERROR_UNKNOWN;
  return (ui_date_range_picker_base_select_date)(p, d);
}
#undef ui_date_range_picker_base_select_date
/** @cond */
#define ui_date_range_picker_base_select_date                                  \
  mock_date_range_picker_base_select_date
/** @endcond */
/** @brief Forward declaration of ui_date_range_picker_base_get_range. */
extern ui_error_t
ui_date_range_picker_base_get_range(const struct ui_date_range_picker_base *,
                                    struct ui_date_range *);
/** @brief Mock wrapper for ui_date_range_picker_base_get_range. */
static ui_error_t
mock_date_range_picker_base_get_range(const struct ui_date_range_picker_base *p,
                                      struct ui_date_range *r) {
  if (g_md3_pickers_mock_fail == 9)
    return UI_ERROR_UNKNOWN;
  return (ui_date_range_picker_base_get_range)(p, r);
}
#undef ui_date_range_picker_base_get_range
/** @cond */
#define ui_date_range_picker_base_get_range                                    \
  mock_date_range_picker_base_get_range
/** @endcond */
/** @brief Forward declaration of ui_date_range_picker_base_set_hover_date. */
extern ui_error_t
ui_date_range_picker_base_set_hover_date(struct ui_date_range_picker_base *,
                                         const struct ui_date *);
/** @brief Mock wrapper for ui_date_range_picker_base_set_hover_date. */
static ui_error_t
mock_date_range_picker_base_set_hover_date(struct ui_date_range_picker_base *p,
                                           const struct ui_date *d) {
  if (g_md3_pickers_mock_fail == 10)
    return UI_ERROR_UNKNOWN;
  return (ui_date_range_picker_base_set_hover_date)(p, d);
}
#undef ui_date_range_picker_base_set_hover_date
/** @cond */
#define ui_date_range_picker_base_set_hover_date                               \
  mock_date_range_picker_base_set_hover_date
/** @endcond */
/** @brief Forward declaration of ui_date_range_picker_base_clear. */
extern ui_error_t
ui_date_range_picker_base_clear(struct ui_date_range_picker_base *);
/** @brief Mock wrapper for ui_date_range_picker_base_clear. */
static ui_error_t
mock_date_range_picker_base_clear(struct ui_date_range_picker_base *p) {
  if (g_md3_pickers_mock_fail == 11)
    return UI_ERROR_UNKNOWN;
  return (ui_date_range_picker_base_clear)(p);
}
#undef ui_date_range_picker_base_clear
/** @cond */
#define ui_date_range_picker_base_clear mock_date_range_picker_base_clear
/** @endcond */

#endif

/** @brief md3_date_picker structure. */
struct md3_date_picker {
  struct ui_component *component;                /**< component field. */
  struct ui_datepicker_base *base;               /**< base field. */
  struct ui_input_base *input;                   /**< input field. */
  struct ui_popover_base *popover;               /**< popover field. */
  struct ui_calendar_base *calendar;             /**< calendar field. */
  struct ui_control_value_accessor cva;          /**< cva field. */
  struct ui_control_value_accessor calendar_cva; /**< calendar_cva field. */
};

/** @brief md3_date_range_picker structure. */
struct md3_date_range_picker {
  struct ui_component *component;         /**< component field. */
  struct ui_date_range_picker_base *base; /**< base field. */
  struct ui_control_value_accessor cva;   /**< cva field. */
  struct ui_date_range range;             /**< range field. */
  struct ui_date hover_date;              /**< hover_date field. */
  int is_dual_month;                      /**< is_dual_month field. */
};

/** @brief md3_time_picker structure. */
struct md3_time_picker {
  struct ui_component *component;       /**< component field. */
  struct ui_timepicker_base *base;      /**< base field. */
  enum md3_time_picker_mode mode;       /**< mode field. */
  enum ui_timepicker_format format;     /**< format field. */
  struct ui_control_value_accessor cva; /**< cva field. */
};

/* -------------------------------------------------------------------------
 * MD3 Date Picker
 * ------------------------------------------------------------------------- */

/** @brief md3_date_picker_create function. */
ui_error_t md3_date_picker_create(struct ui_engine *engine,
                                  struct md3_date_picker **out_picker) {
  struct md3_date_picker *picker = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  picker = (struct md3_date_picker *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_date_picker));
  if (!picker) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(picker, 0, sizeof(*picker));

  rc = ui_component_create(&picker->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* Mock dependencies for datepicker_base */
  rc = ui_input_base_create(&picker->input);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_popover_base_create(&picker->popover);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_calendar_base_create(&picker->calendar, &picker->calendar_cva);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_datepicker_base_create(&picker->base, picker->input, picker->popover,
                                 picker->calendar, &picker->cva);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_picker = picker;
  return UI_ERROR_NONE;

cleanup:
  rc = ui_error_coalesce_destroy(rc, md3_date_picker_destroy(picker));
  return rc;
}

/** @brief md3_date_picker_destroy function. */
ui_error_t md3_date_picker_destroy(struct md3_date_picker *picker) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (picker->base) {
    rc =
        ui_error_coalesce_destroy(rc, ui_datepicker_base_destroy(picker->base));
  }
  if (picker->calendar) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_calendar_base_destroy(picker->calendar));
  }
  if (picker->popover) {
    rc =
        ui_error_coalesce_destroy(rc, ui_popover_base_destroy(picker->popover));
  }
  if (picker->input) {
    rc = ui_error_coalesce_destroy(rc, ui_input_base_destroy(picker->input));
  }
  if (picker->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(picker->component));
  }

  C_MULTIPLATFORM_FREE(picker);
  return rc;
}

/* -------------------------------------------------------------------------
 * MD3 Date Range Picker
 * ------------------------------------------------------------------------- */

/** @brief md3_date_range_picker_create function. */
ui_error_t
md3_date_range_picker_create(struct ui_engine *engine,
                             struct md3_date_range_picker **out_picker) {
  struct md3_date_range_picker *picker = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  picker = (struct md3_date_range_picker *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_date_range_picker));
  if (!picker) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(picker, 0, sizeof(*picker));

  picker->is_dual_month = 1;
  rc = ui_component_create(&picker->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_date_range_picker_base_create(&picker->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_picker = picker;
  return UI_ERROR_NONE;

cleanup:
  rc = ui_error_coalesce_destroy(rc, md3_date_range_picker_destroy(picker));
  return rc;
}

/** @brief md3_date_range_picker_destroy function. */
ui_error_t md3_date_range_picker_destroy(struct md3_date_range_picker *picker) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (picker->base) {
    rc = ui_error_coalesce_destroy(
        rc, ui_date_range_picker_base_destroy(picker->base));
  }

  if (picker->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(picker->component));
  }

  C_MULTIPLATFORM_FREE(picker);
  return rc;
}

/* -------------------------------------------------------------------------
 * MD3 Time Picker
 * ------------------------------------------------------------------------- */

/** @brief md3_time_picker_create function. */
ui_error_t md3_time_picker_create(struct ui_engine *engine,
                                  enum md3_time_picker_mode mode,
                                  enum ui_timepicker_format format,
                                  struct md3_time_picker **out_picker) {
  struct md3_time_picker *picker = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  picker = (struct md3_time_picker *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_time_picker));
  if (!picker) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(picker, 0, sizeof(*picker));

  picker->mode = mode;
  picker->format = format;

  rc = ui_component_create(&picker->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_timepicker_base_create(&picker->base, &picker->cva);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_picker = picker;
  return UI_ERROR_NONE;

cleanup:
  rc = ui_error_coalesce_destroy(rc, md3_time_picker_destroy(picker));
  return rc;
}

/** @brief md3_time_picker_destroy function. */
ui_error_t md3_time_picker_destroy(struct md3_time_picker *picker) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (picker->base) {
    rc =
        ui_error_coalesce_destroy(rc, ui_timepicker_base_destroy(picker->base));
  }

  if (picker->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(picker->component));
  }

  C_MULTIPLATFORM_FREE(picker);
  return rc;
}

/** @brief md3_date_range_picker_select_date function. */
ui_error_t
md3_date_range_picker_select_date(struct md3_date_range_picker *picker,
                                  const struct ui_date *date) {
  ui_error_t rc;

  if (!picker || !date) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_date_range_picker_base_select_date(picker->base, date);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_date_range_picker_base_get_range(picker->base, &picker->range);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

/** @brief md3_date_range_picker_set_hover_date function. */
ui_error_t
md3_date_range_picker_set_hover_date(struct md3_date_range_picker *picker,
                                     const struct ui_date *date) {
  ui_error_t rc;

  if (!picker || !date) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_date_range_picker_base_set_hover_date(picker->base, date);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  picker->hover_date = *date;
  return UI_ERROR_NONE;
}

/** @brief md3_date_range_picker_get_range function. */
ui_error_t
md3_date_range_picker_get_range(const struct md3_date_range_picker *picker,
                                struct ui_date_range *out_range) {
  if (!picker || !out_range) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_range = picker->range;
  return UI_ERROR_NONE;
}

/** @brief md3_date_range_picker_clear function. */
ui_error_t md3_date_range_picker_clear(struct md3_date_range_picker *picker) {
  ui_error_t rc;

  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_date_range_picker_base_clear(picker->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  memset(&picker->range, 0, sizeof(picker->range));
  return UI_ERROR_NONE;
}
