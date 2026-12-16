/**
 * @file ui_context_menu_base.c
 * @brief ui_context_menu_base.c implementation.
 */
/* clang-format off */
#include "ui_context_menu_base.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for context menu tests. */
int g_context_menu_mock_fail = 0;

/**
 * @brief mock_context_menu_menu_destroy.
 * @param menu Parameter menu.
 * @return Return value.
 */
static ui_error_t mock_context_menu_menu_destroy(struct ui_menu_base *menu) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_context_menu_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_menu_base_destroy)(menu));
}
#undef ui_menu_base_destroy
/** @cond */
#define ui_menu_base_destroy mock_context_menu_menu_destroy
/** @endcond */
#endif

/**
 * @struct ui_context_menu_base
 * @brief Internal representation of a context menu component.
 */
struct ui_context_menu_base {
  struct ui_menu_base *menu;            /**< menu */
  struct ui_signal *open_signal;        /**< open_signal */
  struct ui_computed *animating_signal; /**< animating_signal */
};

/*
 * @brief ui_context_menu_base_create.
 * @param out_menu Parameter out_menu.
 * @return Return value.
 */
ui_error_t ui_context_menu_base_create(struct ui_context_menu_base **out_menu) {
  struct ui_context_menu_base *ctx_menu = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ctx_menu = (struct ui_context_menu_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_context_menu_base));
  if (!ctx_menu) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ctx_menu, 0, sizeof(*ctx_menu));

  rc = ui_menu_base_create(&ctx_menu->menu);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_menu = ctx_menu;
  return UI_ERROR_NONE;

cleanup:
  C_MULTIPLATFORM_FREE(ctx_menu);
  return rc;
}

/*
 * @brief ui_context_menu_base_destroy.
 * @param menu Parameter menu.
 * @return Return value.
 */
ui_error_t ui_context_menu_base_destroy(struct ui_context_menu_base *menu) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!menu) {
    return UI_ERROR_NONE;
  }
  if (menu->menu) {
    rc = ui_error_coalesce_destroy(rc, ui_menu_base_destroy(menu->menu));
  }
  C_MULTIPLATFORM_FREE(menu);
  return rc;
}

/*
 * @brief ui_context_menu_base_get_menu.
 * @param menu Parameter menu.
 * @param out_menu Parameter out_menu.
 * @return Return value.
 */
ui_error_t ui_context_menu_base_get_menu(struct ui_context_menu_base *menu,
                                         struct ui_menu_base **out_menu) {
  if (!menu || !out_menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_menu = menu->menu;
  return UI_ERROR_NONE;
}

/*
 * @brief ui_context_menu_base_open_at.
 * @param menu Parameter menu.
 * @param director Parameter director.
 * @param target_x Parameter target_x.
 * @param target_y Parameter target_y.
 * @param menu_width Parameter menu_width.
 * @param menu_height Parameter menu_height.
 * @param viewport_width Parameter viewport_width.
 * @param viewport_height Parameter viewport_height.
 * @return Return value.
 */
ui_error_t ui_context_menu_base_open_at(struct ui_context_menu_base *menu,
                                        struct ui_overlay_director *director,
                                        int target_x, int target_y,
                                        int menu_width, int menu_height,
                                        int viewport_width,
                                        int viewport_height) {
  int clamped_x = target_x;
  int clamped_y = target_y;

  if (!menu || !director) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Clamp X */
  if (clamped_x + menu_width > viewport_width) {
    clamped_x = viewport_width - menu_width;
  }
  if (clamped_x < 0) {
    clamped_x = 0;
  }

  /* Clamp Y */
  if (clamped_y + menu_height > viewport_height) {
    clamped_y = viewport_height - menu_height;
  }
  if (clamped_y < 0) {
    clamped_y = 0;
  }

  return ui_menu_base_open_at(menu->menu, director, clamped_x, clamped_y);
}

/*
 * @brief ui_context_menu_base_bind_open.
 * @param widget Parameter widget.
 * @param open_signal Parameter open_signal.
 * @return Return value.
 */
ui_error_t ui_context_menu_base_bind_open(struct ui_context_menu_base *widget,
                                          struct ui_signal *open_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->open_signal = open_signal;
  return UI_ERROR_NONE;
}

/*
 * @brief ui_context_menu_base_get_animating_signal.
 * @param widget Parameter widget.
 * @param out_animating Parameter out_animating.
 * @return Return value.
 */
ui_error_t
ui_context_menu_base_get_animating_signal(struct ui_context_menu_base *widget,
                                          struct ui_computed **out_animating) {
  if (!widget || !out_animating) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_animating = widget->animating_signal;
  return UI_ERROR_NONE;
}
