/**
 * @file md3_swipe_action.c
 * @brief Implementation of Material 3 Swipe-to-Action container wrapping
 * ui_swipe_action_base.
 */

/* clang-format off */
#include "material3/md3_swipe_action.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_swipe_action_base_update. */
static ui_error_t mock_swipe_action_base_update(struct ui_swipe_action_base *b,
                                                float d) {
  if (g_md3_containment_mock_fail == 18)
    return UI_ERROR_UNKNOWN;
  return (ui_swipe_action_base_update)(b, d);
}
/** @brief Mock wrapper for ui_swipe_action_base_commit. */
static ui_error_t
mock_swipe_action_base_commit(struct ui_swipe_action_base *b) {
  if (g_md3_containment_mock_fail == 19)
    return UI_ERROR_UNKNOWN;
  return (ui_swipe_action_base_commit)(b);
}
/** @brief Mock wrapper for ui_swipe_action_base_init. */
static ui_error_t mock_swipe_action_base_init(struct ui_swipe_action_base *b,
                                              struct ui_component *comp) {
  if (g_md3_containment_mock_fail == 35)
    return UI_ERROR_UNKNOWN;
  return (ui_swipe_action_base_init)(b, comp);
}
/** @cond */
#undef ui_swipe_action_base_update
#define ui_swipe_action_base_update mock_swipe_action_base_update
#undef ui_swipe_action_base_commit
#define ui_swipe_action_base_commit mock_swipe_action_base_commit
#undef ui_swipe_action_base_init
#define ui_swipe_action_base_init mock_swipe_action_base_init
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_swipe_action                                                          */
/* ========================================================================= */

/** @brief md3_swipe_action_create function. */
ui_error_t md3_swipe_action_create(struct ui_engine *engine,
                                   struct md3_swipe_action **out_action) {
  struct md3_swipe_action *act = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_action) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  act = (struct md3_swipe_action *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_swipe_action));
  if (!act) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(act, 0, sizeof(struct md3_swipe_action));

  act->threshold_ratio = 0.40f;
  act->is_dismissed = 0;

  rc = ui_swipe_action_base_init(&act->base, (struct ui_component *)0x1234);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_action = act;
  act = NULL;

cleanup:
  if (act) {
    md3_swipe_action_destroy(act);
  }
  return rc;
}

/** @brief md3_swipe_action_destroy function. */
ui_error_t md3_swipe_action_destroy(struct md3_swipe_action *action) {
  if (!action) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(action);
  return UI_ERROR_NONE;
}

/** @brief md3_swipe_action_update function. */
ui_error_t md3_swipe_action_update(struct md3_swipe_action *action,
                                   float delta_x) {
  ui_error_t rc;

  if (!action) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_swipe_action_base_update(&action->base, delta_x);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

/** @brief md3_swipe_action_commit function. */
ui_error_t md3_swipe_action_commit(struct md3_swipe_action *action) {
  ui_error_t rc;

  if (!action) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_swipe_action_base_commit(&action->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (action->base.state == UI_SWIPE_ACTION_REVEALED_LEFT ||
      action->base.state == UI_SWIPE_ACTION_REVEALED_RIGHT) {
    action->is_dismissed = 1;
  }

  return UI_ERROR_NONE;
}
