/**
 * @file md2_top_app_bar.c
 * @brief Implementation of Material Design 2 Top App Bar component.
 */

/* clang-format off */
#include "material2/md2_top_app_bar.h"
#include "ui_internal_mem.h"
#include "ui_component.h"
#include "ui_arena.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md2_top_app_bar_mock_destroy_fail;
#endif

/** @brief md2_top_app_bar structure. */
struct md2_top_app_bar {
  struct ui_component *component;       /**< component field. */
  struct ui_top_app_bar_base *base;     /**< base field. */
  struct ui_arena *arena;               /**< arena field. */
  enum md2_top_app_bar_variant variant; /**< variant field. */
  char *title;                          /**< title field. */
};

/** @brief md2_top_app_bar_create function. */
ui_error_t md2_top_app_bar_create(struct ui_engine *engine,
                                  enum md2_top_app_bar_variant variant,
                                  const char *title,
                                  struct md2_top_app_bar **out_bar) {
  struct md2_top_app_bar *bar = NULL;
  struct ui_top_app_bar_config config;
  ui_error_t rc = UI_ERROR_NONE;
  size_t len = 0;

  if (!engine || !out_bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  bar = (struct md2_top_app_bar *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md2_top_app_bar));
  if (!bar) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(bar, 0, sizeof(*bar));

  bar->variant = variant;

  rc = ui_component_create(&bar->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_arena_create(4096, &bar->arena);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  config.initial_state = UI_TOP_APP_BAR_STATE_EXPANDED;
  config.scroll_threshold = 50.0f;
  if (variant == MD2_TOP_APP_BAR_PROMINENT) {
    config.expanded_height = 128.0f;
    config.collapsed_height = 56.0f;
  } else {
    config.expanded_height = 56.0f;
    config.collapsed_height = 56.0f;
  }

  rc = ui_top_app_bar_base_create(bar->arena, &config, &bar->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (title) {
    len = strlen(title);
    bar->title = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
    if (!bar->title) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
    if (UI_STRCPY(bar->title, len + 1, title) != 0) {
      rc = UI_ERROR_UNKNOWN;
      goto cleanup;
    }
  }

  *out_bar = bar;
  bar = NULL;

cleanup:
  if (bar) {
    md2_top_app_bar_destroy(bar);
  }
  return rc;
}

/** @brief md2_top_app_bar_destroy function. */
ui_error_t md2_top_app_bar_destroy(struct md2_top_app_bar *bar) {
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t temp_rc = UI_ERROR_NONE;

  if (!bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (bar->title) {
    C_MULTIPLATFORM_FREE(bar->title);
  }

  if (bar->base) {
    temp_rc = ui_top_app_bar_base_destroy(bar->base);
#ifdef UI_TEST_MOCK_ALLOC
    if (g_md2_top_app_bar_mock_destroy_fail) {
      temp_rc = UI_ERROR_UNKNOWN;
    }
#endif
    rc = ui_error_coalesce_destroy(rc, temp_rc);
  }

  if (bar->arena) {
    temp_rc = ui_arena_destroy(bar->arena);
#ifdef UI_TEST_MOCK_ALLOC
    if (g_md2_top_app_bar_mock_destroy_fail) {
      temp_rc = UI_ERROR_UNKNOWN;
    }
#endif
    rc = ui_error_coalesce_destroy(rc, temp_rc);
  }

  if (bar->component) {
    temp_rc = ui_component_destroy(bar->component);
#ifdef UI_TEST_MOCK_ALLOC
    if (g_md2_top_app_bar_mock_destroy_fail) {
      temp_rc = UI_ERROR_UNKNOWN;
    }
#endif
    rc = ui_error_coalesce_destroy(rc, temp_rc);
  }

  C_MULTIPLATFORM_FREE(bar);
  return rc;
}

/** @brief md2_top_app_bar_set_title function. */
ui_error_t md2_top_app_bar_set_title(struct md2_top_app_bar *bar,
                                     const char *title) {
  char *new_title = NULL;
  size_t len = 0;

  if (!bar || !title) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  len = strlen(title);
  new_title = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
  if (!new_title) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  if (UI_STRCPY(new_title, len + 1, title) != 0) {
    C_MULTIPLATFORM_FREE(new_title);
    return UI_ERROR_UNKNOWN;
  }

  if (bar->title) {
    C_MULTIPLATFORM_FREE(bar->title);
  }
  bar->title = new_title;

  return UI_ERROR_NONE;
}

/** @brief md2_top_app_bar_get_base function. */
ui_error_t md2_top_app_bar_get_base(struct md2_top_app_bar *bar,
                                    struct ui_top_app_bar_base **out_base) {
  if (!bar || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = bar->base;
  return UI_ERROR_NONE;
}
