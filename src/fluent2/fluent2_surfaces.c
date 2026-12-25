/**
 * @file fluent2_surfaces.c
 * @brief Microsoft Fluent 2 surfaces, dialogs, flyouts, InfoBars, navigation,
 * and tabular DataGrid implementations over Headless CDK primitives.
 */

/* clang-format off */
#include "fluent2/fluent2_surfaces.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection flag for ui_progress_base_is_indeterminate. */
int g_fluent2_mock_progress_indet_fail = 0;

/**
 * @brief Mock wrapper for ui_progress_base_is_indeterminate.
 * @param p Progress base pointer.
 * @param out_ind Output indeterminate flag.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t
mock_fluent2_progress_is_indet(const struct ui_progress_base *p, int *out_ind) {
  if (g_fluent2_mock_progress_indet_fail) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_progress_base_is_indeterminate)(p, out_ind);
}
#undef ui_progress_base_is_indeterminate
/** @cond */
#define ui_progress_base_is_indeterminate mock_fluent2_progress_is_indet
/** @endcond */
#endif

/** @brief Fluent 2 surface card wrapper struct. */
struct fluent2_card {
  struct ui_card_base *base;               /**< Headless card primitive */
  enum fluent2_card_appearance appearance; /**< Surface appearance token */
};

/** @brief Fluent 2 modal dialog wrapper struct. */
struct fluent2_dialog {
  struct ui_dialog_base *base; /**< Headless dialog primitive */
};

/** @brief Fluent 2 contextual flyout wrapper struct. */
struct fluent2_flyout {
  struct ui_popover_base *base; /**< Headless popover primitive */
};

/** @brief Fluent 2 severity InfoBar wrapper struct. */
struct fluent2_info_bar {
  struct ui_banner_base *base;    /**< Headless banner primitive */
  enum fluent2_severity severity; /**< Severity token */
};

/** @brief Fluent 2 status/count badge wrapper struct. */
struct fluent2_badge {
  struct ui_badge_base *base;     /**< Headless badge primitive */
  enum fluent2_severity severity; /**< Severity token */
};

/** @brief Fluent 2 ProgressRing wrapper struct. */
struct fluent2_progress_ring {
  struct ui_progress_base *base; /**< Headless progress primitive */
};

/** @brief Fluent 2 TabList wrapper struct. */
struct fluent2_tab_list {
  struct ui_tabs_base *base; /**< Headless tabs primitive */
};

/** @brief Fluent 2 NavigationView wrapper struct. */
struct fluent2_nav_view {
  struct ui_sidenav_base *base; /**< Headless sidenav primitive */
};

/** @brief Fluent 2 DataGrid wrapper struct. */
struct fluent2_datagrid {
  struct ui_datagrid_base *base; /**< Headless datagrid primitive */
};

/** @brief Fluent 2 DatePicker wrapper struct. */
struct fluent2_datepicker {
  struct ui_input_base *input;       /**< Owned date text input */
  struct ui_popover_base *popover;   /**< Owned flyout popover */
  struct ui_calendar_base *calendar; /**< Owned month calendar */
  struct ui_datepicker_base *base;   /**< Owned datepicker coordinator */
};

ui_error_t fluent2_card_create(struct ui_engine *engine,
                               enum fluent2_card_appearance appearance,
                               struct fluent2_card **out_card) {
  struct fluent2_card *card;
  ui_error_t rc;

  if (!engine || !out_card ||
      (unsigned int)appearance >= (unsigned int)FLUENT2_CARD_APPEARANCE_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  card = (struct fluent2_card *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_card));
  if (!card) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  card->base = NULL;
  card->appearance = appearance;

  rc = ui_card_base_create(&card->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(card);
    return rc;
  }

  *out_card = card;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_card_destroy(struct fluent2_card *card) {
  struct ui_card_base *base;
  if (!card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = card->base;
  C_MULTIPLATFORM_FREE(card);
  return ui_card_base_destroy(base);
}

ui_error_t fluent2_card_set_header_text(struct fluent2_card *card,
                                        const char *title,
                                        const char *subtitle) {
  ui_error_t rc;
  if (!card || !title || !subtitle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_card_base_set_title(card->base, title);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_card_base_set_subtitle(card->base, subtitle);
}

ui_error_t
fluent2_card_get_appearance(const struct fluent2_card *card,
                            enum fluent2_card_appearance *out_appearance) {
  if (!card || !out_appearance) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_appearance = card->appearance;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_dialog_create(struct ui_engine *engine,
                                 struct fluent2_dialog **out_dialog) {
  struct fluent2_dialog *dlg;
  ui_error_t rc;

  if (!engine || !out_dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  dlg = (struct fluent2_dialog *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_dialog));
  if (!dlg) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  dlg->base = NULL;

  rc = ui_dialog_base_create(&dlg->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(dlg);
    return rc;
  }

  *out_dialog = dlg;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_dialog_destroy(struct fluent2_dialog *dialog) {
  struct ui_dialog_base *base;
  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = dialog->base;
  C_MULTIPLATFORM_FREE(dialog);
  return ui_dialog_base_destroy(base);
}

ui_error_t fluent2_dialog_get_base(struct fluent2_dialog *dialog,
                                   struct ui_dialog_base **out_base) {
  if (!dialog || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = dialog->base;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_flyout_create(struct ui_engine *engine,
                                 struct fluent2_flyout **out_flyout) {
  struct fluent2_flyout *fl;
  ui_error_t rc;

  if (!engine || !out_flyout) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  fl = (struct fluent2_flyout *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_flyout));
  if (!fl) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  fl->base = NULL;

  rc = ui_popover_base_create(&fl->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(fl);
    return rc;
  }

  *out_flyout = fl;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_flyout_destroy(struct fluent2_flyout *flyout) {
  struct ui_popover_base *base;
  if (!flyout) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = flyout->base;
  C_MULTIPLATFORM_FREE(flyout);
  return ui_popover_base_destroy(base);
}

ui_error_t fluent2_flyout_get_base(struct fluent2_flyout *flyout,
                                   struct ui_popover_base **out_base) {
  if (!flyout || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = flyout->base;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_info_bar_create(struct ui_engine *engine,
                                   enum fluent2_severity severity,
                                   const char *message,
                                   struct fluent2_info_bar **out_bar) {
  struct fluent2_info_bar *bar;
  ui_error_t rc;

  if (!engine || !message || !out_bar ||
      (unsigned int)severity >= (unsigned int)FLUENT2_SEVERITY_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  bar = (struct fluent2_info_bar *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_info_bar));
  if (!bar) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  bar->base = NULL;
  bar->severity = severity;

  rc = ui_banner_base_create(&bar->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_banner_base_set_text(bar->base, message);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_bar = bar;
  return UI_ERROR_NONE;

cleanup:
  if (bar->base) {
    rc = ui_error_coalesce_destroy(rc, ui_banner_base_destroy(bar->base));
  }
  C_MULTIPLATFORM_FREE(bar);
  return rc;
}

ui_error_t fluent2_info_bar_destroy(struct fluent2_info_bar *bar) {
  struct ui_banner_base *base;
  if (!bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = bar->base;
  C_MULTIPLATFORM_FREE(bar);
  return ui_banner_base_destroy(base);
}

ui_error_t fluent2_info_bar_get_severity(const struct fluent2_info_bar *bar,
                                         enum fluent2_severity *out_severity) {
  if (!bar || !out_severity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_severity = bar->severity;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_badge_create(struct ui_engine *engine,
                                enum fluent2_severity severity,
                                struct fluent2_badge **out_badge) {
  struct fluent2_badge *bg;
  ui_error_t rc;

  if (!engine || !out_badge ||
      (unsigned int)severity >= (unsigned int)FLUENT2_SEVERITY_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  bg = (struct fluent2_badge *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_badge));
  if (!bg) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  bg->base = NULL;
  bg->severity = severity;

  rc = ui_badge_base_create(&bg->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(bg);
    return rc;
  }

  *out_badge = bg;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_badge_destroy(struct fluent2_badge *badge) {
  struct ui_badge_base *base;
  if (!badge) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = badge->base;
  C_MULTIPLATFORM_FREE(badge);
  return ui_badge_base_destroy(base);
}

ui_error_t fluent2_badge_set_count(struct fluent2_badge *badge, int count,
                                   int max_count) {
  if (!badge || max_count <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_badge_base_set_value(badge->base, count, max_count);
}

ui_error_t
fluent2_progress_ring_create(struct ui_engine *engine,
                             struct fluent2_progress_ring **out_ring) {
  struct fluent2_progress_ring *ring;
  ui_error_t rc;

  if (!engine || !out_ring) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ring = (struct fluent2_progress_ring *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_progress_ring));
  if (!ring) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  ring->base = NULL;

  rc = ui_progress_base_create(&ring->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(ring);
    return rc;
  }

  *out_ring = ring;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_progress_ring_destroy(struct fluent2_progress_ring *ring) {
  struct ui_progress_base *base;
  if (!ring) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = ring->base;
  C_MULTIPLATFORM_FREE(ring);
  return ui_progress_base_destroy(base);
}

ui_error_t fluent2_progress_ring_set_state(struct fluent2_progress_ring *ring,
                                           int is_indeterminate,
                                           float percent) {
  if (!ring) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (is_indeterminate) {
    return ui_progress_base_set_indeterminate(ring->base);
  }
  return ui_progress_base_set_determinate(ring->base, percent, 0.0f, 100.0f);
}

ui_error_t
fluent2_progress_ring_get_state(const struct fluent2_progress_ring *ring,
                                int *out_indeterminate, float *out_normalized) {
  ui_error_t rc;
  if (!ring || !out_indeterminate || !out_normalized) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_progress_base_is_indeterminate(ring->base, out_indeterminate);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_progress_base_get_normalized_percentage(ring->base, out_normalized);
}

ui_error_t fluent2_tab_list_create(struct ui_engine *engine,
                                   struct fluent2_tab_list **out_tabs) {
  struct fluent2_tab_list *tabs;
  ui_error_t rc;

  if (!engine || !out_tabs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tabs = (struct fluent2_tab_list *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_tab_list));
  if (!tabs) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  tabs->base = NULL;

  rc = ui_tabs_base_create(&tabs->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(tabs);
    return rc;
  }

  *out_tabs = tabs;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_tab_list_destroy(struct fluent2_tab_list *tabs) {
  struct ui_tabs_base *base;
  if (!tabs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = tabs->base;
  C_MULTIPLATFORM_FREE(tabs);
  return ui_tabs_base_destroy(base);
}

ui_error_t fluent2_tab_list_get_base(struct fluent2_tab_list *tabs,
                                     struct ui_tabs_base **out_base) {
  if (!tabs || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = tabs->base;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_nav_view_create(struct ui_engine *engine,
                                   struct fluent2_nav_view **out_nav) {
  struct fluent2_nav_view *nav;
  ui_error_t rc;

  if (!engine || !out_nav) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  nav = (struct fluent2_nav_view *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_nav_view));
  if (!nav) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  nav->base = NULL;

  rc = ui_sidenav_base_create(&nav->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(nav);
    return rc;
  }

  *out_nav = nav;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_nav_view_destroy(struct fluent2_nav_view *nav) {
  struct ui_sidenav_base *base;
  if (!nav) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = nav->base;
  C_MULTIPLATFORM_FREE(nav);
  return ui_sidenav_base_destroy(base);
}

ui_error_t fluent2_nav_view_get_base(struct fluent2_nav_view *nav,
                                     struct ui_sidenav_base **out_base) {
  if (!nav || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = nav->base;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_datagrid_create(struct ui_engine *engine,
                                   struct fluent2_datagrid **out_grid) {
  struct fluent2_datagrid *grid;
  ui_error_t rc;

  if (!engine || !out_grid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  grid = (struct fluent2_datagrid *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_datagrid));
  if (!grid) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  grid->base = NULL;

  rc = ui_datagrid_base_create(&grid->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(grid);
    return rc;
  }

  *out_grid = grid;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_datagrid_destroy(struct fluent2_datagrid *grid) {
  struct ui_datagrid_base *base;
  if (!grid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = grid->base;
  C_MULTIPLATFORM_FREE(grid);
  return ui_datagrid_base_destroy(base);
}

ui_error_t fluent2_datagrid_get_base(struct fluent2_datagrid *grid,
                                     struct ui_datagrid_base **out_base) {
  if (!grid || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = grid->base;
  return UI_ERROR_NONE;
}

ui_error_t
fluent2_datepicker_create(struct ui_engine *engine,
                          struct fluent2_datepicker **out_picker,
                          struct ui_control_value_accessor *out_cva) {
  struct fluent2_datepicker *dp;
  ui_error_t rc;

  if (!engine || !out_picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  dp = (struct fluent2_datepicker *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_datepicker));
  if (!dp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(dp, 0, sizeof(struct fluent2_datepicker));

  rc = ui_input_base_create(&dp->input);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_popover_base_create(&dp->popover);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_calendar_base_create(&dp->calendar, NULL);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_datepicker_base_create(&dp->base, dp->input, dp->popover,
                                 dp->calendar, out_cva);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_picker = dp;
  return UI_ERROR_NONE;

cleanup:
  if (dp->calendar) {
    rc = ui_error_coalesce_destroy(rc, ui_calendar_base_destroy(dp->calendar));
  }
  if (dp->popover) {
    rc = ui_error_coalesce_destroy(rc, ui_popover_base_destroy(dp->popover));
  }
  if (dp->input) {
    rc = ui_error_coalesce_destroy(rc, ui_input_base_destroy(dp->input));
  }
  C_MULTIPLATFORM_FREE(dp);
  return rc;
}

ui_error_t fluent2_datepicker_destroy(struct fluent2_datepicker *picker) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!picker) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_error_coalesce_destroy(rc, ui_datepicker_base_destroy(picker->base));
  rc =
      ui_error_coalesce_destroy(rc, ui_calendar_base_destroy(picker->calendar));
  rc = ui_error_coalesce_destroy(rc, ui_popover_base_destroy(picker->popover));
  rc = ui_error_coalesce_destroy(rc, ui_input_base_destroy(picker->input));
  C_MULTIPLATFORM_FREE(picker);
  return rc;
}

ui_error_t
fluent2_datepicker_get_calendar(struct fluent2_datepicker *picker,
                                struct ui_calendar_base **out_calendar) {
  if (!picker || !out_calendar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_calendar = picker->calendar;
  return UI_ERROR_NONE;
}
