/**
 * @file cupertino_live_activity.c
 * @brief Cupertino Live Activity & StandBy Lock Screen Cards implementation.
 */

/* clang-format off */
#include "cupertino/cupertino_live_activity.h"
#include "cupertino/cupertino_tokens.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock flag to force ui_card_base_create failure. */
int g_cupertino_live_activity_mock_card_create_fail = 0;
/** @brief Mock flag to force ui_card_base_set_title failure. */
int g_cupertino_live_activity_mock_card_set_title_fail = 0;
/** @brief Mock flag to force ui_card_base_set_subtitle failure. */
int g_cupertino_live_activity_mock_card_set_subtitle_fail = 0;
/** @brief Mock flag to force ui_card_base_destroy failure. */
int g_cupertino_live_activity_mock_card_destroy_fail = 0;
/** @brief Mock flag to force geometry application failure. */
int g_cupertino_live_activity_mock_apply_geometry_fail = 0;
/** @brief Mock flag to force palette update failure. */
int g_cupertino_live_activity_mock_update_palette_fail = 0;
/** @brief Last created ui_card_base pointer tracked for test assertions. */
struct ui_card_base *g_cupertino_live_activity_last_created_card = NULL;

/**
 * @brief Mock wrapper for ui_card_base_create.
 * @param out_card Output card base pointer.
 * @return UI_ERROR_NONE or mocked error.
 */
static ui_error_t mock_card_base_create(struct ui_card_base **out_card) {
  ui_error_t rc;
  if (g_cupertino_live_activity_mock_card_create_fail) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  rc = ui_card_base_create(out_card);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  g_cupertino_live_activity_last_created_card = *out_card;
  return UI_ERROR_NONE;
}
#undef ui_card_base_create
/** @cond */
#define ui_card_base_create mock_card_base_create
/** @endcond */
/**
 * @brief Mock wrapper for ui_card_base_set_title.
 * @param card Card base pointer.
 * @param title Title string.
 * @return UI_ERROR_NONE or mocked error.
 */
static ui_error_t mock_card_base_set_title(struct ui_card_base *card,
                                           const char *title) {
  if (g_cupertino_live_activity_mock_card_set_title_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_card_base_set_title(card, title);
}
#undef ui_card_base_set_title
/** @cond */
#define ui_card_base_set_title mock_card_base_set_title
/** @endcond */
/**
 * @brief Mock wrapper for ui_card_base_set_subtitle.
 * @param card Card base pointer.
 * @param subtitle Subtitle string.
 * @return UI_ERROR_NONE or mocked error.
 */
static ui_error_t mock_card_base_set_subtitle(struct ui_card_base *card,
                                              const char *subtitle) {
  if (g_cupertino_live_activity_mock_card_set_subtitle_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_card_base_set_subtitle(card, subtitle);
}
#undef ui_card_base_set_subtitle
/** @cond */
#define ui_card_base_set_subtitle mock_card_base_set_subtitle
/** @endcond */
/**
 * @brief Mock wrapper for ui_card_base_destroy.
 * @param card Card base pointer.
 * @return UI_ERROR_NONE or mocked error.
 */
static ui_error_t mock_card_base_destroy(struct ui_card_base *card) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  g_cupertino_live_activity_last_created_card = NULL;
  if (g_cupertino_live_activity_mock_card_destroy_fail) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_card_base_destroy)(card));
}
#undef ui_card_base_destroy
/** @cond */
#define ui_card_base_destroy mock_card_base_destroy
/** @endcond */
#endif

/** @brief CUPERTINO_CARD_COMPACT_WIDTH macro definition. */
#define CUPERTINO_CARD_COMPACT_WIDTH 360.0f
/** @brief CUPERTINO_CARD_COMPACT_HEIGHT macro definition. */
#define CUPERTINO_CARD_COMPACT_HEIGHT 88.0f
/** @brief CUPERTINO_CARD_MINIMAL_WIDTH macro definition. */
#define CUPERTINO_CARD_MINIMAL_WIDTH 88.0f
/** @brief CUPERTINO_CARD_MINIMAL_HEIGHT macro definition. */
#define CUPERTINO_CARD_MINIMAL_HEIGHT 88.0f
/** @brief CUPERTINO_CARD_EXPANDED_WIDTH macro definition. */
#define CUPERTINO_CARD_EXPANDED_WIDTH 360.0f
/** @brief CUPERTINO_CARD_EXPANDED_HEIGHT macro definition. */
#define CUPERTINO_CARD_EXPANDED_HEIGHT 160.0f

/**
 * @brief cupertino_live_activity_update_palette function.
 * @param activity Parameter `activity`.
 * @return Result of `cupertino_live_activity_update_palette` (`ui_error_t`).
 */
static ui_error_t cupertino_live_activity_update_palette(
    struct cupertino_live_activity *activity) {
  if (!activity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#ifdef UI_TEST_MOCK_ALLOC
  if (g_cupertino_live_activity_mock_update_palette_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#endif

  if (activity->standby_mode_enabled && activity->ambient_lux < 1.0f) {
    activity->is_night_mode = 1;
    /* StandBy Deep-Red Night Mode */
    activity->background_color = UI_COLOR_ARGB(245, 15, 0, 0);
    activity->primary_text_color = UI_COLOR_ARGB(255, 255, 45, 35);
    activity->secondary_text_color = UI_COLOR_ARGB(200, 180, 20, 20);
    activity->accent_color = UI_COLOR_ARGB(255, 255, 59, 48);
  } else {
    activity->is_night_mode = 0;
    /* Standard iOS Lock Screen Translucent Dark Glass */
    activity->background_color = UI_COLOR_ARGB(220, 30, 30, 32);
    activity->primary_text_color = UI_COLOR_ARGB(255, 255, 255, 255);
    activity->secondary_text_color = UI_COLOR_ARGB(153, 235, 235, 245);
    activity->accent_color = UI_COLOR_ARGB(255, 10, 132, 255);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief cupertino_live_activity_apply_geometry function.
 * @param activity Parameter `activity`.
 * @return Result of `cupertino_live_activity_apply_geometry` (`ui_error_t`).
 */
static ui_error_t cupertino_live_activity_apply_geometry(
    struct cupertino_live_activity *activity) {
  if (!activity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#ifdef UI_TEST_MOCK_ALLOC
  if (g_cupertino_live_activity_mock_apply_geometry_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#endif

  switch (activity->layout) {
  case CUPERTINO_LIVE_ACTIVITY_LAYOUT_MINIMAL:
    activity->width = CUPERTINO_CARD_MINIMAL_WIDTH;
    activity->height = CUPERTINO_CARD_MINIMAL_HEIGHT;
    activity->corner_radius = 22.0f;
    break;
  case CUPERTINO_LIVE_ACTIVITY_LAYOUT_EXPANDED:
    activity->width = CUPERTINO_CARD_EXPANDED_WIDTH;
    activity->height = CUPERTINO_CARD_EXPANDED_HEIGHT;
    activity->corner_radius = 28.0f;
    break;
  case CUPERTINO_LIVE_ACTIVITY_LAYOUT_COMPACT:
  default:
    activity->width = CUPERTINO_CARD_COMPACT_WIDTH;
    activity->height = CUPERTINO_CARD_COMPACT_HEIGHT;
    activity->corner_radius = 24.0f;
    break;
  }

  return UI_ERROR_NONE;
}

/** @brief cupertino_live_activity_create function. */
ui_error_t cupertino_live_activity_create(
    struct ui_engine *engine,
    const struct cupertino_live_activity_descriptor *desc,
    struct cupertino_live_activity **out_activity) {
  struct cupertino_live_activity *activity = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !desc || !out_activity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  activity = (struct cupertino_live_activity *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct cupertino_live_activity));
  if (!activity) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(activity, 0, sizeof(*activity));
  activity->layout = desc->layout;
  activity->duration_seconds =
      (desc->duration_seconds > 0.0f) ? desc->duration_seconds : 60.0f;
  activity->elapsed_seconds =
      (desc->elapsed_seconds >= 0.0f) ? desc->elapsed_seconds : 0.0f;
  activity->is_timer_active =
      (activity->elapsed_seconds < activity->duration_seconds) ? 1 : 0;
  activity->standby_mode_enabled = desc->standby_mode_enabled;
  activity->ambient_lux =
      (desc->ambient_lux >= 0.0f) ? desc->ambient_lux : 100.0f;

  if (desc->title) {
#if defined(_MSC_VER)
    strncpy_s(activity->title, sizeof(activity->title), desc->title,
              sizeof(activity->title) - 1);
#else
    strncpy(activity->title, desc->title, sizeof(activity->title) - 1);
    activity->title[sizeof(activity->title) - 1] = '\0';
#endif
  }

  if (desc->subtitle) {
#if defined(_MSC_VER)
    strncpy_s(activity->subtitle, sizeof(activity->subtitle), desc->subtitle,
              sizeof(activity->subtitle) - 1);
#else
    strncpy(activity->subtitle, desc->subtitle, sizeof(activity->subtitle) - 1);
    activity->subtitle[sizeof(activity->subtitle) - 1] = '\0';
#endif
  }

  rc = ui_card_base_create(&activity->base_card);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_card_base_set_title(activity->base_card, activity->title);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_card_base_set_subtitle(activity->base_card, activity->subtitle);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = cupertino_live_activity_apply_geometry(activity);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = cupertino_live_activity_update_palette(activity);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_activity = activity;
  activity = NULL;

cleanup:
  if (activity) {
    rc = ui_error_coalesce_destroy(rc,
                                   cupertino_live_activity_destroy(activity));
  }
  return rc;
}

/** @brief cupertino_live_activity_destroy function. */
ui_error_t
cupertino_live_activity_destroy(struct cupertino_live_activity *activity) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!activity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (activity->base_card) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_card_base_destroy(activity->base_card));
    activity->base_card = NULL;
  }

  C_MULTIPLATFORM_FREE(activity);
  return rc;
}

/** @brief cupertino_live_activity_set_layout function. */
ui_error_t
cupertino_live_activity_set_layout(struct cupertino_live_activity *activity,
                                   enum cupertino_live_activity_layout layout) {
  enum cupertino_live_activity_layout prev_layout;
  ui_error_t rc;

  if (!activity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  prev_layout = activity->layout;
  activity->layout = layout;
  rc = cupertino_live_activity_apply_geometry(activity);
  if (rc != UI_ERROR_NONE) {
    activity->layout = prev_layout;
    return rc;
  }
  return UI_ERROR_NONE;
}

/** @brief cupertino_live_activity_tick_timer function. */
ui_error_t
cupertino_live_activity_tick_timer(struct cupertino_live_activity *activity,
                                   float delta_seconds, float *out_progress) {
  float p;

  if (!activity || delta_seconds < 0.0f || !out_progress) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (activity->is_timer_active) {
    activity->elapsed_seconds += delta_seconds;
    if (activity->elapsed_seconds >= activity->duration_seconds) {
      activity->elapsed_seconds = activity->duration_seconds;
      activity->is_timer_active = 0;
    }
  }

  p = 0.0f;
  if (activity->duration_seconds > 0.0f) {
    p = activity->elapsed_seconds / activity->duration_seconds;
    if (p > 1.0f) {
      p = 1.0f;
    }
  }

  *out_progress = p;
  return UI_ERROR_NONE;
}

/** @brief cupertino_live_activity_set_ambient_light function. */
ui_error_t cupertino_live_activity_set_ambient_light(
    struct cupertino_live_activity *activity, float ambient_lux,
    int *out_is_night_mode) {
  float prev_lux;
  ui_error_t rc;

  if (!activity || ambient_lux < 0.0f || !out_is_night_mode) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  prev_lux = activity->ambient_lux;
  activity->ambient_lux = ambient_lux;
  rc = cupertino_live_activity_update_palette(activity);
  if (rc != UI_ERROR_NONE) {
    activity->ambient_lux = prev_lux;
    return rc;
  }

  *out_is_night_mode = activity->is_night_mode;
  return UI_ERROR_NONE;
}

/** @brief cupertino_live_activity_set_standby_mode function. */
ui_error_t cupertino_live_activity_set_standby_mode(
    struct cupertino_live_activity *activity, int enabled) {
  int prev_enabled;
  ui_error_t rc;

  if (!activity) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  prev_enabled = activity->standby_mode_enabled;
  activity->standby_mode_enabled = enabled;
  rc = cupertino_live_activity_update_palette(activity);
  if (rc != UI_ERROR_NONE) {
    activity->standby_mode_enabled = prev_enabled;
    return rc;
  }
  return UI_ERROR_NONE;
}

/** @brief cupertino_live_activity_get_timer_string function. */
ui_error_t cupertino_live_activity_get_timer_string(
    const struct cupertino_live_activity *activity, char *buffer,
    size_t buffer_size) {
  unsigned int minutes;
  unsigned int seconds;
  unsigned int centiseconds;
  float rem;

  if (!activity || !buffer || buffer_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rem = activity->duration_seconds - activity->elapsed_seconds;
  if (rem < 0.0f) {
    rem = 0.0f;
  }

  minutes = (unsigned int)(rem / 60.0f);
  seconds = (unsigned int)(rem) % 60;
  centiseconds = (unsigned int)((rem - (float)((unsigned int)rem)) * 100.0f);

  {
    char tmp_buf[64];
#if defined(_MSC_VER)
    sprintf_s(tmp_buf, sizeof(tmp_buf), "%02u:%02u.%02u", minutes, seconds,
              centiseconds);
    strncpy_s(buffer, buffer_size, tmp_buf, _TRUNCATE);
#else
    sprintf(tmp_buf, "%02u:%02u.%02u", minutes, seconds, centiseconds);
    strncpy(buffer, tmp_buf, buffer_size - 1);
    buffer[buffer_size - 1] = '\0';
#endif
  }

  return UI_ERROR_NONE;
}

/** @brief cupertino_live_activity_get_card_base function. */
ui_error_t
cupertino_live_activity_get_card_base(struct cupertino_live_activity *activity,
                                      struct ui_card_base **out_card) {
  if (!activity || !out_card) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_card = activity->base_card;
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Test helper exposing cupertino_live_activity_update_palette.
 * @param activity Live activity instance.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t test_cupertino_live_activity_update_palette(
    struct cupertino_live_activity *activity);

/**
 * @brief Test helper exposing cupertino_live_activity_apply_geometry.
 * @param activity Live activity instance.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t test_cupertino_live_activity_apply_geometry(
    struct cupertino_live_activity *activity);

/**
 * @brief Test helper exposing cupertino_live_activity_update_palette.
 * @param activity Live activity instance.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t test_cupertino_live_activity_update_palette(
    struct cupertino_live_activity *activity) {
  return cupertino_live_activity_update_palette(activity);
}

/**
 * @brief Test helper exposing cupertino_live_activity_apply_geometry.
 * @param activity Live activity instance.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t test_cupertino_live_activity_apply_geometry(
    struct cupertino_live_activity *activity) {
  return cupertino_live_activity_apply_geometry(activity);
}
#endif
