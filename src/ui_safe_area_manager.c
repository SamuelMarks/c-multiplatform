/**
 * @file ui_safe_area_manager.c
 * @brief ui_safe_area_manager.c implementation.
 */
/*
 * \file ui_safe_area_manager.c
 * \brief Implementation of the UI Safe Area Manager component.
 */

/* clang-format off */
#include "ui_safe_area_manager.h"
#include "ui_internal_mem.h"
#include "ui_arena.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

/**
 * @struct ui_safe_area_manager
 * \brief Internal structure representing a safe area manager.
 */
struct ui_safe_area_manager {
  struct ui_arena *arena;                    /**< Memory arena */
  struct ui_safe_area_insets current_insets; /**< Current applied insets */
  ui_signal_t *change_signal;                /**< Signal for inset changes */
};

/**
 * \brief Evaluates equality of two safe area inset signal payloads.
 *
 * \param a First payload.
 * \param b Second payload.
 * \param out_equal Pointer to receive the equality result.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief insets_equality.
 * @param a Parameter a.
 * @param b Parameter b.
 * @param out_equal Parameter out_equal.
 * @return Return value.
 */
static ui_error_t insets_equality(union ui_signal_payload a,
                                  union ui_signal_payload b,
                                  ui_bool_t *out_equal) {
  struct ui_safe_area_insets *insets_a =
      (struct ui_safe_area_insets *)a.ptr_val;
  struct ui_safe_area_insets *insets_b =
      (struct ui_safe_area_insets *)b.ptr_val;

  *out_equal =
      (memcmp(insets_a, insets_b, sizeof(struct ui_safe_area_insets)) == 0)
          ? UI_TRUE
          : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * \brief Creates a safe area manager.
 *
 * \param arena The memory arena to use for allocation.
 * \param out_manager Output pointer for the created manager.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_safe_area_manager_create(struct ui_arena *arena,
                            struct ui_safe_area_manager **out_manager) {
  ui_error_t err = UI_ERROR_NONE;
  void *ptr = NULL;
  struct ui_safe_area_manager *mgr = NULL;
  union ui_signal_payload initial_payload;

  if (!arena || !out_manager) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_arena_alloc(arena, sizeof(struct ui_safe_area_manager), 8, &ptr);
#ifdef UI_TEST_MOCK_ALLOC
  {
    void *dummy = C_MULTIPLATFORM_MALLOC(1);
    if (!dummy) {
      err = UI_ERROR_OUT_OF_MEMORY;
    } else {
      C_MULTIPLATFORM_FREE(dummy);
    }
  }
#endif
  if (err != UI_ERROR_NONE) {
    goto cleanup;
  }

  mgr = (struct ui_safe_area_manager *)ptr;
  mgr->arena = arena;
  mgr->current_insets.top = 0.0f;
  mgr->current_insets.right = 0.0f;
  mgr->current_insets.bottom = 0.0f;
  mgr->current_insets.left = 0.0f;
  mgr->change_signal = NULL;

  initial_payload.ptr_val = &mgr->current_insets;
  err = ui_signal_create(arena, initial_payload, UI_SIGNAL_TYPE_POINTER,
                         insets_equality, NULL, UI_SIGNAL_MODE_SINGLE_THREADED,
                         &mgr->change_signal);
#ifdef UI_TEST_MOCK_ALLOC
  {
    void *dummy = C_MULTIPLATFORM_MALLOC(1);
    if (!dummy) {
      err = UI_ERROR_OUT_OF_MEMORY;
    } else {
      C_MULTIPLATFORM_FREE(dummy);
    }
  }
#endif
  if (err != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_manager = mgr;
  mgr = NULL;

cleanup:
  if (err != UI_ERROR_NONE && mgr && mgr->change_signal) {
    err = ui_error_coalesce_destroy(err, ui_signal_destroy(mgr->change_signal));
    mgr->change_signal = NULL;
  }
  return err;
}

/**
 * @brief Destroys a safe area manager.
 *
 * @param manager The safe area manager to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_safe_area_manager_destroy(struct ui_safe_area_manager *manager) {
  ui_error_t err = UI_ERROR_NONE;

  if (!manager) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (manager->change_signal) {
    err = ui_signal_destroy(manager->change_signal);
    manager->change_signal = NULL;
  }
#ifdef UI_TEST_MOCK_ALLOC
  {
    void *dummy = C_MULTIPLATFORM_MALLOC(1);
    if (!dummy) {
      err = ui_error_coalesce_destroy(err, UI_ERROR_UNKNOWN);
    } else {
      C_MULTIPLATFORM_FREE(dummy);
    }
  }
#endif
  return err;
}

/**
 * @brief Sets the current safe area insets (usually called by window backends).
 *
 * @param manager The safe area manager.
 * @param insets The new insets to apply.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_safe_area_manager_set_insets(struct ui_safe_area_manager *manager,
                                const struct ui_safe_area_insets *insets) {
  ui_error_t err = UI_ERROR_NONE;
  struct ui_safe_area_insets prev_insets;
  union ui_signal_payload new_payload;

  if (!manager || !insets) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  prev_insets = manager->current_insets;
  manager->current_insets = *insets;

  new_payload.ptr_val = &manager->current_insets;
  err = ui_signal_set(manager->change_signal, new_payload);
#ifdef UI_TEST_MOCK_ALLOC
  {
    void *dummy = C_MULTIPLATFORM_MALLOC(1);
    if (!dummy) {
      err = UI_ERROR_UNKNOWN;
    } else {
      C_MULTIPLATFORM_FREE(dummy);
    }
  }
#endif
  if (err != UI_ERROR_NONE) {
    manager->current_insets = prev_insets;
    return err;
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Gets the current safe area insets.
 *
 * \param manager The safe area manager.
 * \param out_insets Output pointer to receive the current insets.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_safe_area_manager_get_insets(struct ui_safe_area_manager *manager,
                                struct ui_safe_area_insets *out_insets) {
  if (!manager || !out_insets) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_insets = manager->current_insets;
  return UI_ERROR_NONE;
}

/**
 * \brief Gets the signal emitted when insets change.
 * Payload is a pointer to a struct ui_safe_area_insets.
 *
 * \param manager The manager.
 * \param out_signal Output pointer for the signal.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_safe_area_manager_get_change_signal(struct ui_safe_area_manager *manager,
                                       ui_signal_t **out_signal) {
  if (!manager || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_signal = manager->change_signal;
  return UI_ERROR_NONE;
}
