/**
 * @file md3_fab.c
 * @brief Material 3 Floating Action Button (FAB) component implementation.
 */

/* clang-format off */
#include "material3/md3_fab.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for md3_fab tests. */
int g_md3_fab_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_fab_base_set_main_button.
 * @param fab FAB base instance.
 * @param button Main button base instance.
 * @return UI_ERROR_UNKNOWN on injected failure, or ui_fab_base_set_main_button
 * result.
 */
static ui_error_t
mock_md3_fab_base_set_main_button(struct ui_fab_base *fab,
                                  struct ui_button_base *button) {
  if (g_md3_fab_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_fab_base_set_main_button)(fab, button);
}
#undef ui_fab_base_set_main_button
/** @cond */
#define ui_fab_base_set_main_button mock_md3_fab_base_set_main_button
/** @endcond */

/**
 * @brief Mock wrapper for ui_button_base_set_on_click.
 * @param button Button base instance.
 * @param on_click Click callback.
 * @param user_data User data pointer.
 * @return UI_ERROR_UNKNOWN on injected failure, or ui_button_base_set_on_click
 * result.
 */
static ui_error_t
mock_md3_fab_button_set_on_click(struct ui_button_base *button,
                                 ui_button_on_click_t on_click,
                                 void *user_data) {
  if (g_md3_fab_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_button_base_set_on_click)(button, on_click, user_data);
}
#undef ui_button_base_set_on_click
/** @cond */
#define ui_button_base_set_on_click mock_md3_fab_button_set_on_click
/** @endcond */
#endif

/** @brief md3_fab_create function. */
ui_error_t md3_fab_create(struct ui_engine *engine, enum md3_fab_size size,
                          enum md3_fab_variant variant, const char *icon,
                          const char *label, struct md3_fab **out_fab) {
  struct md3_fab *fab = NULL;
  struct ui_button_base *main_btn = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_fab || (unsigned)size >= (unsigned)MD3_FAB_SIZE_COUNT ||
      (unsigned)variant >= (unsigned)MD3_FAB_VARIANT_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  fab = (struct md3_fab *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_fab));
  if (!fab) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(fab, 0, sizeof(struct md3_fab));
  fab->size = size;
  fab->variant = variant;
  fab->elevation = 3; /* Level 3 resting elevation default */

  rc = ui_fab_base_create(&fab->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_button_base_create(&main_btn);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (icon) {
#if defined(_MSC_VER)
    strncpy_s(fab->icon_name, sizeof(fab->icon_name), icon,
              sizeof(fab->icon_name) - 1);
#else
    strncpy(fab->icon_name, icon, sizeof(fab->icon_name) - 1);
    fab->icon_name[sizeof(fab->icon_name) - 1] = '\0';
#endif
  }

  if (label) {
#if defined(_MSC_VER)
    strncpy_s(fab->label, sizeof(fab->label), label, sizeof(fab->label) - 1);
#else
    strncpy(fab->label, label, sizeof(fab->label) - 1);
    fab->label[sizeof(fab->label) - 1] = '\0';
#endif
    rc = ui_button_base_set_text(main_btn, label);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  } else if (icon) {
    rc = ui_button_base_set_text(main_btn, icon);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  rc = ui_fab_base_set_main_button(fab->base, main_btn);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  main_btn = NULL;

  *out_fab = fab;
  fab = NULL;

cleanup:
  if (main_btn) {
    ui_button_base_destroy(main_btn);
  }
  if (fab) {
    md3_fab_destroy(fab);
  }
  return rc;
}

/** @brief md3_fab_destroy function. */
ui_error_t md3_fab_destroy(struct md3_fab *fab) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (fab->base) {
    rc = ui_error_coalesce_destroy(rc, ui_fab_base_destroy(fab->base));
  }
  C_MULTIPLATFORM_FREE(fab);
  return rc;
}

/** @brief md3_fab_set_elevation function. */
ui_error_t md3_fab_set_elevation(struct md3_fab *fab, unsigned int level) {
  if (!fab || level > 5) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  fab->elevation = level;
  return UI_ERROR_NONE;
}

/** @brief md3_fab_add_speed_dial_action function. */
ui_error_t md3_fab_add_speed_dial_action(struct md3_fab *fab, const char *icon,
                                         const char *label,
                                         ui_button_on_click_t on_click,
                                         void *user_data) {
  struct ui_button_base *action_btn = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_button_base_create(&action_btn);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (label) {
    rc = ui_button_base_set_text(action_btn, label);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  } else if (icon) {
    rc = ui_button_base_set_text(action_btn, icon);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  if (on_click) {
    rc = ui_button_base_set_on_click(action_btn, on_click, user_data);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  rc = ui_fab_base_add_action(fab->base, action_btn);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  action_btn = NULL;

cleanup:
  if (action_btn) {
    ui_button_base_destroy(action_btn);
  }
  return rc;
}

/** @brief md3_fab_toggle function. */
ui_error_t md3_fab_toggle(struct md3_fab *fab) {
  if (!fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_fab_base_toggle(fab->base);
}

/** @brief md3_fab_tick function. */
ui_error_t md3_fab_tick(struct md3_fab *fab, float dt_ms) {
  if (!fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_fab_base_tick(fab->base, dt_ms);
}

/** @brief md3_fab_get_speed_dial_state function. */
ui_error_t md3_fab_get_speed_dial_state(const struct md3_fab *fab,
                                        enum ui_fab_state *out_state) {
  if (!fab || !out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_fab_base_get_state(fab->base, out_state);
}

/** @brief md3_fab_set_on_click function. */
ui_error_t md3_fab_set_on_click(struct md3_fab *fab,
                                ui_button_on_click_t on_click,
                                void *user_data) {
  struct ui_button_base *main_btn;
  ui_error_t rc;

  if (!fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_fab_base_get_main_button(fab->base, &main_btn);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_button_base_set_on_click(main_btn, on_click, user_data);
}

/** @brief md3_fab_get_base function. */
ui_error_t md3_fab_get_base(struct md3_fab *fab,
                            struct ui_fab_base **out_base) {
  if (!fab || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = fab->base;
  return UI_ERROR_NONE;
}
