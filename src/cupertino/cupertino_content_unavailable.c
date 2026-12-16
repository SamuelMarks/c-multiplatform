/**
 * @file cupertino_content_unavailable.c
 * @brief Cupertino Content Unavailable View (UIContentUnavailableView)
 * implementation.
 */

/* clang-format off */
#include "cupertino/cupertino_content_unavailable.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock flag to force empty state base create failure. */
int g_content_unavailable_mock_create_fail = 0;
/** @brief Mock flag to force empty state base set_title failure. */
int g_content_unavailable_mock_set_title_fail = 0;
/** @brief Mock flag to force empty state base set_description failure. */
int g_content_unavailable_mock_set_desc_fail = 0;
/** @brief Mock flag to force empty state base destroy failure. */
int g_content_unavailable_mock_destroy_fail = 0;

/**
 * @brief Mock wrapper for ui_empty_state_base_create.
 * @param out_state Output empty state base pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_empty_state_base_create(struct ui_empty_state_base **out_state) {
  if (g_content_unavailable_mock_create_fail) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  return (ui_empty_state_base_create)(out_state);
}
#undef ui_empty_state_base_create
/** @cond */
#define ui_empty_state_base_create mock_empty_state_base_create
/** @endcond */
/**
 * @brief Mock wrapper for ui_empty_state_base_set_title.
 * @param state Empty state base pointer.
 * @param text Title text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_empty_state_base_set_title(struct ui_empty_state_base *state,
                                const char *text) {
  if (g_content_unavailable_mock_set_title_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_empty_state_base_set_title)(state, text);
}
#undef ui_empty_state_base_set_title
/** @cond */
#define ui_empty_state_base_set_title mock_empty_state_base_set_title
/** @endcond */
/**
 * @brief Mock wrapper for ui_empty_state_base_set_description.
 * @param state Empty state base pointer.
 * @param text Description text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_empty_state_base_set_description(struct ui_empty_state_base *state,
                                      const char *text) {
  if (g_content_unavailable_mock_set_desc_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_empty_state_base_set_description)(state, text);
}
#undef ui_empty_state_base_set_description
/** @cond */
#define ui_empty_state_base_set_description                                    \
  mock_empty_state_base_set_description
/** @endcond */
/**
 * @brief Mock wrapper for ui_empty_state_base_destroy.
 * @param state Empty state base pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_empty_state_base_destroy(struct ui_empty_state_base *state) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_content_unavailable_mock_destroy_fail) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc,
                                   (ui_empty_state_base_destroy)(state));
}
#undef ui_empty_state_base_destroy
/** @cond */
#define ui_empty_state_base_destroy mock_empty_state_base_destroy
/** @endcond */
#endif

/** @brief cupertino_content_unavailable_create function. */
ui_error_t cupertino_content_unavailable_create(
    struct ui_engine *engine,
    const struct cupertino_content_unavailable_descriptor *desc,
    struct cupertino_content_unavailable_view **out_view) {
  struct cupertino_content_unavailable_view *view;
  ui_error_t rc;

  if (!engine || !desc || !out_view) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if ((int)desc->style < 0 || (int)desc->style > 1) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  view = (struct cupertino_content_unavailable_view *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct cupertino_content_unavailable_view));
  if (!view) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(view, 0, sizeof(*view));
  view->style = desc->style;
  view->width = CUPERTINO_CONTENT_UNAVAILABLE_DEFAULT_WIDTH;
  view->height = CUPERTINO_CONTENT_UNAVAILABLE_DEFAULT_HEIGHT;

  if (desc->symbol_name) {
#if defined(_MSC_VER)
    strncpy_s(view->symbol_name, sizeof(view->symbol_name), desc->symbol_name,
              _TRUNCATE);
#else
    strncpy(view->symbol_name, desc->symbol_name,
            sizeof(view->symbol_name) - 1);
    view->symbol_name[sizeof(view->symbol_name) - 1] = '\0';
#endif
  } else {
    if (desc->style == CUPERTINO_CONTENT_UNAVAILABLE_SEARCH) {
#if defined(_MSC_VER)
      strcpy_s(view->symbol_name, sizeof(view->symbol_name), "magnifyingglass");
#else
      strcpy(view->symbol_name, "magnifyingglass");
#endif
    } else {
#if defined(_MSC_VER)
      strcpy_s(view->symbol_name, sizeof(view->symbol_name), "tray");
#else
      strcpy(view->symbol_name, "tray");
#endif
    }
  }

  if (desc->search_query) {
#if defined(_MSC_VER)
    strncpy_s(view->search_query, sizeof(view->search_query),
              desc->search_query, _TRUNCATE);
#else
    strncpy(view->search_query, desc->search_query,
            sizeof(view->search_query) - 1);
    view->search_query[sizeof(view->search_query) - 1] = '\0';
#endif
  }

  if (desc->title) {
#if defined(_MSC_VER)
    strncpy_s(view->title, sizeof(view->title), desc->title, _TRUNCATE);
#else
    strncpy(view->title, desc->title, sizeof(view->title) - 1);
    view->title[sizeof(view->title) - 1] = '\0';
#endif
  } else if (desc->style == CUPERTINO_CONTENT_UNAVAILABLE_SEARCH) {
#if defined(_MSC_VER)
    sprintf_s(view->title, sizeof(view->title), "No Results for '%s'",
              view->search_query);
#else
    sprintf(view->title, "No Results for '%s'", view->search_query);
#endif
  } else {
#if defined(_MSC_VER)
    strcpy_s(view->title, sizeof(view->title), "No Content");
#else
    strcpy(view->title, "No Content");
#endif
  }

  if (desc->description_text) {
#if defined(_MSC_VER)
    strncpy_s(view->description_text, sizeof(view->description_text),
              desc->description_text, _TRUNCATE);
#else
    strncpy(view->description_text, desc->description_text,
            sizeof(view->description_text) - 1);
    view->description_text[sizeof(view->description_text) - 1] = '\0';
#endif
  } else {
#if defined(_MSC_VER)
    strcpy_s(view->description_text, sizeof(view->description_text),
             "Check again later.");
#else
    strcpy(view->description_text, "Check again later.");
#endif
  }

  if (desc->action_title) {
#if defined(_MSC_VER)
    strncpy_s(view->action_title, sizeof(view->action_title),
              desc->action_title, _TRUNCATE);
#else
    strncpy(view->action_title, desc->action_title,
            sizeof(view->action_title) - 1);
    view->action_title[sizeof(view->action_title) - 1] = '\0';
#endif
  }

  rc = ui_empty_state_base_create(&view->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_empty_state_base_set_title(view->base, view->title);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_empty_state_base_set_description(view->base, view->description_text);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_view = view;
  view = NULL;

cleanup:
  if (view) {
    if (view->base) {
      rc = ui_error_coalesce_destroy(rc,
                                     ui_empty_state_base_destroy(view->base));
    }
    C_MULTIPLATFORM_FREE(view);
  }
  return rc;
}

/** @brief cupertino_content_unavailable_destroy function. */
ui_error_t cupertino_content_unavailable_destroy(
    struct cupertino_content_unavailable_view *view) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!view) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (view->base) {
    rc = ui_error_coalesce_destroy(rc, ui_empty_state_base_destroy(view->base));
    view->base = NULL;
  }

  C_MULTIPLATFORM_FREE(view);
  return rc;
}

/** @brief cupertino_content_unavailable_set_title function. */
ui_error_t cupertino_content_unavailable_set_title(
    struct cupertino_content_unavailable_view *view, const char *title) {
  char tmp_title[128];
  ui_error_t rc;

  if (!view || !title) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(tmp_title, sizeof(tmp_title), title, _TRUNCATE);
#else
  strncpy(tmp_title, title, sizeof(tmp_title) - 1);
  tmp_title[sizeof(tmp_title) - 1] = '\0';
#endif

  if (view->base) {
    rc = ui_empty_state_base_set_title(view->base, tmp_title);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(view->title, tmp_title, sizeof(view->title));
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_get_title function. */
ui_error_t cupertino_content_unavailable_get_title(
    const struct cupertino_content_unavailable_view *view,
    const char **out_title) {
  if (!view || !out_title) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_title = view->title;
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_set_description function. */
ui_error_t cupertino_content_unavailable_set_description(
    struct cupertino_content_unavailable_view *view,
    const char *description_text) {
  char tmp_desc[256];
  ui_error_t rc;

  if (!view || !description_text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(tmp_desc, sizeof(tmp_desc), description_text, _TRUNCATE);
#else
  strncpy(tmp_desc, description_text, sizeof(tmp_desc) - 1);
  tmp_desc[sizeof(tmp_desc) - 1] = '\0';
#endif

  if (view->base) {
    rc = ui_empty_state_base_set_description(view->base, tmp_desc);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(view->description_text, tmp_desc, sizeof(view->description_text));
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_get_description function. */
ui_error_t cupertino_content_unavailable_get_description(
    const struct cupertino_content_unavailable_view *view,
    const char **out_description) {
  if (!view || !out_description) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_description = view->description_text;
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_set_search_query function. */
ui_error_t cupertino_content_unavailable_set_search_query(
    struct cupertino_content_unavailable_view *view, const char *search_query) {
  char tmp_query[64];
  char tmp_title[128];
  ui_error_t rc;

  if (!view) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (search_query) {
#if defined(_MSC_VER)
    strncpy_s(tmp_query, sizeof(tmp_query), search_query, _TRUNCATE);
#else
    strncpy(tmp_query, search_query, sizeof(tmp_query) - 1);
    tmp_query[sizeof(tmp_query) - 1] = '\0';
#endif
  } else {
    tmp_query[0] = '\0';
  }

  if (view->style == CUPERTINO_CONTENT_UNAVAILABLE_SEARCH) {
#if defined(_MSC_VER)
    sprintf_s(tmp_title, sizeof(tmp_title), "No Results for '%s'", tmp_query);
#else
    sprintf(tmp_title, "No Results for '%s'", tmp_query);
#endif
    if (view->base) {
      rc = ui_empty_state_base_set_title(view->base, tmp_title);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    memcpy(view->title, tmp_title, sizeof(view->title));
  }

  memcpy(view->search_query, tmp_query, sizeof(view->search_query));
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_trigger_action function. */
ui_error_t cupertino_content_unavailable_trigger_action(
    struct cupertino_content_unavailable_view *view) {
  if (!view) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  view->action_triggered_count++;
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_get_dimensions function. */
ui_error_t cupertino_content_unavailable_get_dimensions(
    const struct cupertino_content_unavailable_view *view, float *out_width,
    float *out_height) {
  if (!view || !out_width || !out_height) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_width = view->width;
  *out_height = view->height;
  return UI_ERROR_NONE;
}

/** @brief cupertino_content_unavailable_get_base function. */
ui_error_t cupertino_content_unavailable_get_base(
    struct cupertino_content_unavailable_view *view,
    struct ui_empty_state_base **out_base) {
  if (!view || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = view->base;
  return UI_ERROR_NONE;
}
