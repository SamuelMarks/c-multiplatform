/**
 * @file ui_effect.c
 * @brief Reactive side-effect implementation backed by c-frontend-core
 * (cfc/signals.h).
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_effect.h"
#include "ui_internal_mem.h"
#include "ui_signal_internal.h"
/* clang-format on */

/**
 * @struct ui_effect
 * @brief Concrete UI reactive side-effect wrapping cfc_effect_t.
 */
struct ui_effect {
  cfc_effect_t *cfc_eff;             /**< Underlying cfc_effect_t handle. */
  cfc_signal_graph_t *graph;         /**< Shared reactive signal graph. */
  ui_effect_fn effect_fn;            /**< User side-effect callback. */
  ui_effect_cleanup_fn cleanup_fn;   /**< Optional user cleanup disposer. */
  void *user_data;                   /**< Opaque user callback context. */
  struct ui_reactor *target_reactor; /**< Optional target reactor. */
  struct ui_arena *arena;            /**< Owning arena (NULL if heap-owned). */
  cfc_allocator_t arena_alloc;       /**< Cached arena allocator vtable. */
  int running_on_reactor; /**< Non-zero while reactor task is executing. */
  int has_run_on_reactor; /**< Non-zero once reactor effect ran at least once.
                           */
};

static ui_error_t ui_effect_reactor_run(void *user_data);

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection toggle forcing `ui_reactor_wake` to fail in tests. */
int g_effect_mock_wake_fail = 0;

/**
 * @brief Mock wrapper around `ui_reactor_wake` supporting fault injection.
 *
 * @param reactor Target reactor handle.
 * @return `UI_ERROR_IO_FAILED` when fault-injected, else real status.
 */
static ui_error_t mock_effect_reactor_wake(struct ui_reactor *reactor) {
  if (g_effect_mock_wake_fail != 0) {
    return UI_ERROR_IO_FAILED;
  }
  return (ui_reactor_wake)(reactor);
}
#undef ui_reactor_wake
/** @cond */
#define ui_reactor_wake mock_effect_reactor_wake
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/**
 * @brief Populates a `cfc_allocator_t` vtable from a validated non-NULL arena.
 *
 * @param arena Non-NULL arena handle.
 * @param out_alloc Non-NULL output allocator vtable.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_eff_arena_vtable_destroy(struct ui_arena *arena,
                                              cfc_allocator_t *out_alloc) {
  return ui_arena_as_cfc_allocator(arena, out_alloc);
}

/**
 * @brief Translates a `cfc_error_e` from a reactive `cfc` operation into
 * `ui_error_t`, consuming any recorded user callback error when non-OK.
 *
 * @param cfc_rc Status returned by `cfc_effect_*`.
 * @return `UI_ERROR_NONE` when `cfc_rc == CFC_OK`, else exact `ui_error_t`.
 */
static ui_error_t ui_eff_check_cfc(cfc_error_e cfc_rc) {
  if (cfc_rc == CFC_OK) {
    return UI_ERROR_NONE;
  }
  return ui_reactive_consume_cfc_error(cfc_rc);
}

/**
 * @brief Destroys `*cfc_eff_ptr` and translates any failure, consuming any
 * captured user callback error.
 *
 * @param cfc_eff_ptr Non-NULL pointer to `cfc_effect_t *` handle.
 * @return `UI_ERROR_NONE` on success, or exact `ui_error_t`.
 */
static ui_error_t ui_effect_destroy_cfc_destroy(cfc_effect_t **cfc_eff_ptr) {
  return ui_eff_check_cfc(cfc_effect_destroy(cfc_eff_ptr));
}

/**
 * @brief Bridges cfc_effect_fn to ui_effect_fn (scheduling onto target_reactor
 * when target_reactor is bound and we are triggered from an upstream mutation).
 *
 * @param userdata Pointer to struct ui_effect.
 * @return CFC_OK on success, or mapped cfc_error_e on failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_cfc_effect_bridge(void *userdata) {
  ui_effect_t *eff = (ui_effect_t *)userdata;
  ui_error_t rc;

  if (eff->target_reactor && !eff->running_on_reactor) {
    rc = ui_reactor_schedule(eff->target_reactor, ui_effect_reactor_run, eff);
    if (rc != UI_ERROR_NONE) {
      return ui_reactive_record_cb_error(rc);
    }
    return ui_error_to_cfc(ui_reactor_wake(eff->target_reactor));
  }

  /** @cond */
#define UI_EFF_CALL_FN(e) (e)->effect_fn((e)->user_data)
  /** @endcond */
  rc = UI_EFF_CALL_FN(eff);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  return CFC_OK;
}

/**
 * @brief Bridges cfc_effect_cleanup_fn to ui_effect_cleanup_fn.
 *
 * @param userdata Pointer to struct ui_effect.
 * @return CFC_OK on success, or mapped cfc_error_e on cleanup failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_cfc_effect_cleanup_bridge(void *userdata) {
  ui_effect_t *eff = (ui_effect_t *)userdata;
  ui_error_t rc;

  /** @cond */
#define UI_EFF_CALL_CLEANUP(e) (e)->cleanup_fn((e)->user_data)
  /** @endcond */
  rc = UI_EFF_CALL_CLEANUP(eff);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  return CFC_OK;
}

/**
 * @brief Executes an effect callback on its bound target_reactor. On the
 * initial reactor poll (when cfc_eff is NULL), initializes cfc_effect_t on the
 * reactor thread so dependency tracking captures reads inside effect_fn.
 *
 * @param user_data Pointer to struct ui_effect.
 * @return UI_ERROR_NONE on success, or percolated effect error.
 */
static ui_error_t ui_effect_reactor_run(void *user_data) {
  ui_effect_t *eff = (ui_effect_t *)user_data;
  cfc_signal_options_t opts;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  if (!eff->effect_fn) {
    C_MULTIPLATFORM_FREE(eff);
    return UI_ERROR_NONE;
  }

  if (!eff->cfc_eff) {
    memset(&opts, 0, sizeof(opts));
    opts.alloc = eff->arena ? &eff->arena_alloc : &g_ui_cfc_allocator;
    opts.sync_mode = CFC_SYNC_MULTI_THREADED;
    eff->running_on_reactor = 1;
    cfc_rc = cfc_effect_create_in_graph(eff->graph, ui_cfc_effect_bridge, NULL,
                                        eff, NULL, &opts, &eff->cfc_eff);
    if (cfc_rc != CFC_OK) {
      eff->running_on_reactor = 0;
      return ui_reactive_consume_cfc_error(cfc_rc);
    }
    eff->running_on_reactor = 0;
    eff->has_run_on_reactor = 1;
    return UI_ERROR_NONE;
  }

  if (eff->cleanup_fn) {
    rc = UI_EFF_CALL_CLEANUP(eff);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_EFF_CALL_FN(eff);
}

/**
 * @brief Invokes `eff->cleanup_fn(eff->user_data)` during effect teardown.
 *
 * @param eff Non-NULL effect with non-NULL `cleanup_fn`.
 * @return Status returned by `eff->cleanup_fn`.
 */
static ui_error_t ui_effect_invoke_cleanup_destroy(ui_effect_t *eff) {
  return UI_EFF_CALL_CLEANUP(eff);
}

/**
 * @brief Arena LIFO cleanup callback unregistering an arena-allocated effect
 * from the reactive graph before arena blocks are released.
 *
 * @param user_data Pointer to the arena-allocated ui_effect_t.
 * @return UI_ERROR_NONE on success, or percolated cleanup error.
 */
static ui_error_t ui_effect_arena_cleanup(void *user_data) {
  ui_effect_t *eff = (ui_effect_t *)user_data;
  ui_error_t rc = UI_ERROR_NONE;

  if (eff->cfc_eff) {
    cfc_effect_t *cfc_eff = eff->cfc_eff;
    eff->cfc_eff = NULL;
    rc = ui_error_coalesce_destroy(rc, ui_effect_destroy_cfc_destroy(&cfc_eff));
  }

  if (eff->target_reactor && eff->has_run_on_reactor && eff->cleanup_fn) {
    eff->has_run_on_reactor = 0;
    rc = ui_error_coalesce_destroy(rc, ui_effect_invoke_cleanup_destroy(eff));
  }

  return rc;
}

/*
 * @brief Creates a new reactive side-effect with an optional cleanup disposer.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param effect_fn Non-NULL side-effect callback.
 * @param cleanup_fn Optional cleanup callback run before re-exec and destroy.
 * @param user_data Opaque user context passed to callbacks.
 * @param target_reactor Optional target reactor for marshaled execution.
 * @param out_effect Non-NULL output pointer receiving created effect.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_effect_create_with_cleanup(struct ui_arena *arena,
                                         ui_effect_fn effect_fn,
                                         ui_effect_cleanup_fn cleanup_fn,
                                         void *user_data,
                                         struct ui_reactor *target_reactor,
                                         ui_effect_t **out_effect) {
  cfc_signal_graph_t *graph = NULL;
  cfc_signal_options_t opts;
  ui_effect_t *eff = NULL;
  int scheduled_on_reactor = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_effect || !effect_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_effect = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (arena) {
    void *raw = NULL;
    rc = ui_arena_alloc(arena, sizeof(ui_effect_t), sizeof(void *), &raw);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    eff = (ui_effect_t *)raw;
    memset(eff, 0, sizeof(*eff));
    ui_eff_arena_vtable_destroy(arena, &eff->arena_alloc);
  } else {
    eff = (ui_effect_t *)C_MULTIPLATFORM_MALLOC(sizeof(ui_effect_t));
    if (!eff) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
    memset(eff, 0, sizeof(*eff));
  }

  eff->graph = graph;
  eff->effect_fn = effect_fn;
  eff->cleanup_fn = cleanup_fn;
  eff->user_data = user_data;
  eff->target_reactor = target_reactor;
  eff->arena = arena;

  if (arena) {
    rc = ui_arena_register_cleanup(arena, ui_effect_arena_cleanup, eff);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  if (target_reactor) {
    rc = ui_reactor_schedule(target_reactor, ui_effect_reactor_run, eff);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    scheduled_on_reactor = 1;
    rc = ui_reactor_wake(target_reactor);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  } else {
    memset(&opts, 0, sizeof(opts));
    opts.alloc = arena ? &eff->arena_alloc : &g_ui_cfc_allocator;
    opts.sync_mode = CFC_SYNC_MULTI_THREADED;

    rc = ui_eff_check_cfc(cfc_effect_create_in_graph(
        graph, ui_cfc_effect_bridge,
        cleanup_fn ? ui_cfc_effect_cleanup_bridge : NULL, eff, NULL, &opts,
        &eff->cfc_eff));
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  *out_effect = eff;
  eff = NULL;

cleanup:
  if (eff != NULL) {
    if (!arena) {
      if (scheduled_on_reactor) {
        eff->effect_fn = NULL;
      } else {
        C_MULTIPLATFORM_FREE(eff);
      }
    }
  }
  return rc;
}

/*
 * @brief Creates a new reactive side-effect without a cleanup disposer.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param effect_fn Non-NULL side-effect callback.
 * @param user_data Opaque user context passed to `effect_fn`.
 * @param target_reactor Optional target reactor for marshaled execution.
 * @param out_effect Non-NULL output pointer receiving created effect.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_effect_create(struct ui_arena *arena, ui_effect_fn effect_fn,
                            void *user_data, struct ui_reactor *target_reactor,
                            ui_effect_t **out_effect) {
  return ui_effect_create_with_cleanup(arena, effect_fn, NULL, user_data,
                                       target_reactor, out_effect);
}

/*
 * @brief Destroys the reactive side-effect and invokes any active cleanup.
 *
 * @param effect Effect handle to destroy.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_effect_destroy(ui_effect_t *effect) {
  ui_error_t rc;

  if (!effect) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_effect_arena_cleanup(effect);
  if (rc != UI_ERROR_NONE) {
    if (!effect->arena) {
      C_MULTIPLATFORM_FREE(effect);
    }
    return rc;
  }
  if (!effect->arena) {
    C_MULTIPLATFORM_FREE(effect);
  }
  return UI_ERROR_NONE;
}
