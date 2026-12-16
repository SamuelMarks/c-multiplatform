/**
 * @file md3_fab_menu.c
 * @brief Implementation of Material 3 FAB Menu / Speed Dial component.
 */

/* clang-format off */
#include "material3/md3_fab_menu.h"
#include "ui_internal_mem.h"
#include "ui_component.h"
#include <string.h>
/* clang-format on */
#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for md3_fab_menu tests. */
int g_md3_fab_menu_mock_fail = 0;

/** @brief Mock wrapper for ui_component_create. */
static ui_error_t mock_component_create(struct ui_component **out) {
  if (g_md3_fab_menu_mock_fail == 1)
    return UI_ERROR_UNKNOWN;
  return (ui_component_create)(out);
}
/** @brief Mock wrapper for ui_speed_dial_base_init. */
static ui_error_t mock_speed_dial_base_init(struct ui_speed_dial_base *b,
                                            struct ui_component *c) {
  if (g_md3_fab_menu_mock_fail == 2)
    return UI_ERROR_UNKNOWN;
  return (ui_speed_dial_base_init)(b, c);
}
/** @brief Mock wrapper for ui_speed_dial_base_cleanup. */
static ui_error_t mock_speed_dial_base_cleanup(struct ui_speed_dial_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_fab_menu_mock_fail == 3) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_speed_dial_base_cleanup)(b));
}
/** @brief Mock wrapper for ui_component_destroy. */
static ui_error_t mock_component_destroy(struct ui_component *c) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_fab_menu_mock_fail == 4) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(c));
}
/** @brief Mock wrapper for md3_fab_get_base. */
static ui_error_t mock_md3_fab_get_base(struct md3_fab *f,
                                        struct ui_fab_base **out) {
  if (g_md3_fab_menu_mock_fail == 5)
    return UI_ERROR_UNKNOWN;
  return (md3_fab_get_base)(f, out);
}
/** @brief Mock wrapper for ui_speed_dial_base_add_action. */
static ui_error_t mock_speed_dial_base_add_action(struct ui_speed_dial_base *b,
                                                  int id,
                                                  struct ui_fab_base *fb) {
  if (g_md3_fab_menu_mock_fail == 6)
    return UI_ERROR_UNKNOWN;
  return (ui_speed_dial_base_add_action)(b, id, fb);
}

/** @cond */
#undef ui_component_create
#define ui_component_create mock_component_create
#undef ui_speed_dial_base_init
#define ui_speed_dial_base_init mock_speed_dial_base_init
#undef ui_speed_dial_base_cleanup
#define ui_speed_dial_base_cleanup mock_speed_dial_base_cleanup
#undef ui_component_destroy
#define ui_component_destroy mock_component_destroy
#undef md3_fab_get_base
#define md3_fab_get_base mock_md3_fab_get_base
#undef ui_speed_dial_base_add_action
#define ui_speed_dial_base_add_action mock_speed_dial_base_add_action
/** @endcond */
#endif

/** @brief md3_fab_menu_action structure. */
struct md3_fab_menu_action {
  int id;                           /**< id field. */
  struct md3_fab *fab;              /**< fab field. */
  char *label;                      /**< label field. */
  struct md3_fab_menu_action *next; /**< next field. */
};

/** @brief md3_fab_menu structure. */
struct md3_fab_menu {
  struct ui_speed_dial_base base;        /**< base field. */
  struct ui_component *component;        /**< component field. */
  enum md3_fab_menu_direction direction; /**< direction field. */
  struct md3_fab *primary_fab;           /**< primary_fab field. */
  int is_expanded;                       /**< is_expanded field. */
  struct md3_fab_menu_action *actions;   /**< actions field. */
};

/**
 * @brief Helper wrapper to clean up speed dial base for destroy coalescing.
 * @param base Speed dial base pointer.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
speed_dial_base_cleanup_destroy(struct ui_speed_dial_base *base) {
  return ui_speed_dial_base_cleanup(base);
}

/** @brief md3_fab_menu_create function. */
ui_error_t md3_fab_menu_create(struct ui_engine *engine,
                               enum md3_fab_menu_direction direction,
                               struct md3_fab_menu **out_menu) {
  struct md3_fab_menu *menu = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_menu || direction >= MD3_FAB_MENU_DIRECTION_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  menu = (struct md3_fab_menu *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_fab_menu));
  if (!menu) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(menu, 0, sizeof(struct md3_fab_menu));

  rc = ui_component_create(&menu->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_speed_dial_base_init(&menu->base, menu->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  menu->direction = direction;
  *out_menu = menu;
  menu = NULL;

cleanup:
  if (menu) {
    md3_fab_menu_destroy(menu);
  }
  return rc;
}

/** @brief md3_fab_menu_destroy function. */
ui_error_t md3_fab_menu_destroy(struct md3_fab_menu *menu) {
  ui_error_t rc = UI_ERROR_NONE;
  struct md3_fab_menu_action *curr = NULL;
  struct md3_fab_menu_action *next = NULL;

  if (!menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(rc,
                                 speed_dial_base_cleanup_destroy(&menu->base));

  curr = menu->actions;
  while (curr) {
    next = curr->next;
    if (curr->label) {
      C_MULTIPLATFORM_FREE(curr->label);
    }
    C_MULTIPLATFORM_FREE(curr);
    curr = next;
  }

  if (menu->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(menu->component));
  }

  C_MULTIPLATFORM_FREE(menu);
  return rc;
}

/** @brief md3_fab_menu_set_primary_fab function. */
ui_error_t md3_fab_menu_set_primary_fab(struct md3_fab_menu *menu,
                                        struct md3_fab *fab) {
  if (!menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  menu->primary_fab = fab;
  return UI_ERROR_NONE;
}

/** @brief md3_fab_menu_add_action function. */
ui_error_t md3_fab_menu_add_action(struct md3_fab_menu *menu, int id,
                                   struct md3_fab *fab, const char *label) {
  struct md3_fab_menu_action *action = NULL;
  struct ui_fab_base *fab_base = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  size_t label_len = 0;

  if (!menu || !fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = md3_fab_get_base(fab, &fab_base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  action = (struct md3_fab_menu_action *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_fab_menu_action));
  if (!action) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(action, 0, sizeof(struct md3_fab_menu_action));

  action->id = id;
  action->fab = fab;

  if (label) {
    label_len = strlen(label);
    action->label = (char *)C_MULTIPLATFORM_MALLOC(label_len + 1);
    if (!action->label) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
#if defined(_MSC_VER)
    strcpy_s(action->label, label_len + 1, label);
#else
    strcpy(action->label, label);
#endif
  }

  rc = ui_speed_dial_base_add_action(&menu->base, id, fab_base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  action->next = menu->actions;
  menu->actions = action;
  action = NULL;

cleanup:
  if (action) {
    if (action->label) {
      C_MULTIPLATFORM_FREE(action->label);
    }
    C_MULTIPLATFORM_FREE(action);
  }
  return rc;
}

/** @brief md3_fab_menu_get_base function. */
ui_error_t md3_fab_menu_get_base(struct md3_fab_menu *menu,
                                 struct ui_speed_dial_base **out_base) {
  if (!menu || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = &menu->base;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets menu expansion state explicitly.
 */
ui_error_t md3_fab_menu_set_expanded(struct md3_fab_menu *menu, int expanded) {
  if (!menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  menu->is_expanded = expanded;
  return UI_ERROR_NONE;
}

/**
 * @brief Toggles menu expansion state with spring transitions.
 */
ui_error_t md3_fab_menu_toggle(struct md3_fab_menu *menu) {
  if (!menu) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return md3_fab_menu_set_expanded(menu, !menu->is_expanded);
}
