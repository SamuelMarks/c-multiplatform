/**
 * @file ui_signal.c
 * @brief Reactive signal implementation backed by c-frontend-core
 * (cfc/signals.h).
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_signal.h"
#include "../include/ui_reactive_graph.h"
#include "ui_internal_mem.h"
#include "ui_signal_internal.h"
/* clang-format on */

/** @brief Shared global cfc_signal_graph_t routed through g_ui_cfc_allocator.
 */
static cfc_signal_graph_t *g_ui_cfc_graph = NULL;

/**
 * @brief Thread-local active ui_signal_t for bridging per-instance
 * ui_equality_fn and ui_destructor_fn callbacks through cfc_signal_t.
 */
static UI_THREAD_LOCAL ui_signal_t *g_active_ui_sig = NULL;

/**
 * @brief Thread-local exact ui_error_t captured when a user callback fails
 * inside a cfc reactive operation so zero error fidelity is lost.
 */
static UI_THREAD_LOCAL ui_error_t g_last_ui_reactive_cb_err = UI_ERROR_NONE;

/**
 * @struct ui_signal
 * @brief Concrete UI signal wrapping a cfc_signal_t handle.
 */
struct ui_signal {
  cfc_signal_t *cfc_sig;          /**< Underlying c-frontend-core signal. */
  enum ui_signal_type type;       /**< UI payload type discriminator. */
  ui_equality_fn equality_fn;     /**< Optional custom UI equality callback. */
  ui_destructor_fn destructor_fn; /**< Optional custom UI destructor. */
  struct ui_arena *arena;         /**< Owning arena (NULL if heap-owned). */
  int owns_cfc_sig; /**< Non-zero if ui_signal_destroy destroys cfc_sig. */
  struct ui_reactive_node **legacy_subs; /**< Optional legacy subscribers. */
  size_t legacy_subs_count;              /**< Count of legacy subscribers. */
  size_t legacy_subs_cap;                /**< Capacity of legacy_subs[]. */
};

/**
 * @struct ui_cfc_update_ctx
 * @brief Stack context forwarding ui_update_fn to cfc_signal_update.
 */
struct ui_cfc_update_ctx {
  ui_signal_t *sig;       /**< Target UI signal. */
  ui_update_fn update_fn; /**< User update callback. */
};

/**
 * @brief Populates a `cfc_allocator_t` vtable from a validated non-NULL arena.
 *
 * @param arena Non-NULL arena handle.
 * @param out_alloc Non-NULL output allocator vtable.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_sig_arena_vtable_destroy(struct ui_arena *arena,
                                              cfc_allocator_t *out_alloc) {
  return ui_arena_as_cfc_allocator(arena, out_alloc);
}

/**
 * @brief Converts a `union ui_signal_payload` into a `cfc_signal_payload_u`.
 *
 * @param type UI payload type tag.
 * @param src Source UI payload.
 * @param out_dst Non-NULL destination cfc payload pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_sig_payload_to_cfc_destroy(enum ui_signal_type type,
                                                union ui_signal_payload src,
                                                cfc_signal_payload_u *out_dst) {
  UI_SIGNAL_PAYLOAD_TO_CFC(type, src, out_dst);
  return UI_ERROR_NONE;
}

/**
 * @brief Converts a `cfc_signal_payload_u` into a `union ui_signal_payload`.
 *
 * @param type UI payload type tag.
 * @param src Source cfc payload.
 * @param out_dst Non-NULL destination UI payload pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_sig_payload_from_cfc_destroy(enum ui_signal_type type,
                                cfc_signal_payload_u src,
                                union ui_signal_payload *out_dst) {
  UI_SIGNAL_PAYLOAD_FROM_CFC(type, src, out_dst);
  return UI_ERROR_NONE;
}

/**
 * @brief Translates a `cfc_error_e` from a reactive `cfc` operation into
 * `ui_error_t`, consuming any recorded user callback error when non-OK.
 *
 * @param cfc_rc Status returned by `cfc_signal_*`.
 * @return `UI_ERROR_NONE` when `cfc_rc == CFC_OK`, else exact `ui_error_t`.
 */
static ui_error_t ui_sig_check_cfc(cfc_error_e cfc_rc) {
  if (cfc_rc == CFC_OK) {
    return UI_ERROR_NONE;
  }
  return ui_reactive_consume_cfc_error(cfc_rc);
}

/**
 * @brief Queries active legacy `ui_reactive_node` on the calling thread.
 *
 * @param out_node Non-NULL output pointer receiving active node or NULL.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_sig_get_legacy_node_destroy(struct ui_reactive_node **out_node) {
  return ui_reactive_graph_get_current_node(out_node);
}

/**
 * @brief Peeks a validated non-NULL `cfc_signal_t` without tracking.
 *
 * @param cfc_sig Validated non-NULL `cfc_signal_t *`.
 * @param out_val Non-NULL output payload pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_sig_peek_raw_destroy(cfc_signal_t *cfc_sig,
                                          cfc_signal_payload_u *out_val) {
  return ui_error_map_cfc(cfc_signal_peek(cfc_sig, out_val));
}

/*
 * @brief Records the first user callback `ui_error_t` encountered during a cfc
 * reactive operation and returns its mapped `cfc_error_e`.
 *
 * @param err Non-zero UI callback error code.
 * @return Corresponding `cfc_error_e` enumerator.
 */
cfc_error_e ui_reactive_record_cb_error(ui_error_t err) {
  if (g_last_ui_reactive_cb_err == UI_ERROR_NONE) {
    g_last_ui_reactive_cb_err = err;
  }
  return ui_error_to_cfc(err);
}

/*
 * @brief Returns the captured exact user callback `ui_error_t` if set, or maps
 * `cfc_err` via `ui_error_map_cfc`, resetting thread-local state.
 *
 * @param cfc_err Error status returned by cfc.
 * @return Exact `ui_error_t` status.
 */
ui_error_t ui_reactive_consume_cfc_error(cfc_error_e cfc_err) {
  ui_error_t captured = g_last_ui_reactive_cb_err;
  g_last_ui_reactive_cb_err = UI_ERROR_NONE;
  if (captured != UI_ERROR_NONE) {
    return captured;
  }
  return ui_error_map_cfc(cfc_err);
}

/*
 * @brief Maps `enum ui_signal_type` to `cfc_signal_type_e`.
 *
 * @param type UI signal type tag.
 * @return Corresponding `cfc_signal_type_e` enumerator.
 */
cfc_signal_type_e ui_signal_type_to_cfc(enum ui_signal_type type) {
  switch (type) {
  case UI_SIGNAL_TYPE_INT32:
    return CFC_SIGNAL_TYPE_INT32;
  case UI_SIGNAL_TYPE_FLOAT32:
    return CFC_SIGNAL_TYPE_FLOAT32;
  case UI_SIGNAL_TYPE_BOOL:
    return CFC_SIGNAL_TYPE_BOOL;
  case UI_SIGNAL_TYPE_POINTER:
  default:
    return CFC_SIGNAL_TYPE_POINTER;
  }
}

/**
 * @brief Bridges cfc_equality_fn to the active ui_signal_t's ui_equality_fn.
 *
 * @param a First cfc payload.
 * @param b Second cfc payload.
 * @param out_equal Output cfc boolean equality flag.
 * @return CFC_OK on success, or mapped cfc_error_e on callback failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_cfc_equality_bridge(
    cfc_signal_payload_u a, cfc_signal_payload_u b, cfc_bool_e *out_equal) {
  ui_signal_t *sig = g_active_ui_sig;
  union ui_signal_payload ua;
  union ui_signal_payload ub;
  ui_bool_t eq = UI_FALSE;
  ui_error_t rc;

  ui_sig_payload_from_cfc_destroy(sig->type, a, &ua);
  ui_sig_payload_from_cfc_destroy(sig->type, b, &ub);
  /** @cond */
#define UI_SIG_CALL_EQ(s, pa, pb, peq) (s)->equality_fn((pa), (pb), (peq))
  /** @endcond */
  rc = UI_SIG_CALL_EQ(sig, ua, ub, &eq);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  *out_equal = (eq != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  return CFC_OK;
}

/**
 * @brief Bridges cfc_destructor_fn to the active ui_signal_t's
 * ui_destructor_fn.
 *
 * @param val cfc payload being released.
 * @return CFC_OK on success, or mapped cfc_error_e on destructor failure.
 */
static CFC_NO_DISCARD cfc_error_e
ui_cfc_destructor_bridge(cfc_signal_payload_u val) {
  ui_signal_t *sig = g_active_ui_sig;
  union ui_signal_payload uval;
  ui_error_t rc;

  ui_sig_payload_from_cfc_destroy(sig->type, val, &uval);
  /** @cond */
#define UI_SIG_CALL_DEST(s, pv) (s)->destructor_fn((pv))
  /** @endcond */
  rc = UI_SIG_CALL_DEST(sig, uval);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  return CFC_OK;
}

/**
 * @brief Bridges cfc_signal_update_fn to a caller-supplied ui_update_fn.
 *
 * @param current_val Current cfc signal payload.
 * @param userdata Pointer to struct ui_cfc_update_ctx.
 * @param out_new_val Output next cfc signal payload.
 * @return CFC_OK on success, or mapped cfc_error_e on update callback failure.
 */
static CFC_NO_DISCARD cfc_error_e
ui_cfc_update_bridge(cfc_signal_payload_u current_val, void *userdata,
                     cfc_signal_payload_u *out_new_val) {
  struct ui_cfc_update_ctx *ctx = (struct ui_cfc_update_ctx *)userdata;
  union ui_signal_payload ucur;
  union ui_signal_payload unext;
  ui_error_t rc;

  memset(&unext, 0, sizeof(unext));
  ui_sig_payload_from_cfc_destroy(ctx->sig->type, current_val, &ucur);
  /** @cond */
#define UI_SIG_CALL_UPD(c, cur, nxt) (c)->update_fn((cur), (nxt))
  /** @endcond */
  rc = UI_SIG_CALL_UPD(ctx, ucur, &unext);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  ui_sig_payload_to_cfc_destroy(ctx->sig->type, unext, out_new_val);
  return CFC_OK;
}

/**
 * @brief Adds a legacy ui_reactive_node subscriber if not already subscribed.
 *
 * @param sig Non-NULL signal handle.
 * @param node Non-NULL legacy reactive node.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t ui_signal_add_legacy_sub(ui_signal_t *sig,
                                           struct ui_reactive_node *node) {
  size_t i;
  size_t new_cap;
  struct ui_reactive_node **new_arr = NULL;

  for (i = 0; i < sig->legacy_subs_count; ++i) {
    if (sig->legacy_subs[i] == node) {
      return UI_ERROR_NONE;
    }
  }
  if (sig->legacy_subs_count >= sig->legacy_subs_cap) {
    new_cap = (sig->legacy_subs_cap == 0) ? 4 : (sig->legacy_subs_cap * 2);
    new_arr = (struct ui_reactive_node **)C_MULTIPLATFORM_REALLOC(
        sig->legacy_subs, new_cap * sizeof(struct ui_reactive_node *));
    if (!new_arr) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    sig->legacy_subs = new_arr;
    sig->legacy_subs_cap = new_cap;
  }
  sig->legacy_subs[sig->legacy_subs_count] = node;
  sig->legacy_subs_count += 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Notifies any legacy ui_reactive_node subscribers attached to sig.
 *
 * @param sig Non-NULL signal handle.
 * @return UI_ERROR_NONE on success, or the first subscriber error.
 */
static ui_error_t ui_signal_notify_legacy_subs(ui_signal_t *sig) {
  size_t i;
  ui_error_t first_err = UI_ERROR_NONE;

  for (i = 0; i < sig->legacy_subs_count; ++i) {
    struct ui_reactive_node *sub = sig->legacy_subs[i];
    if (sub->notify_fn) {
      ui_error_t nrc;
      /** @cond */
#define UI_SIG_CALL_LEGACY_NOTIFY(n) (n)->notify_fn((n)->user_data)
      /** @endcond */
      nrc = UI_SIG_CALL_LEGACY_NOTIFY(sub);
      if (nrc != UI_ERROR_NONE && first_err == UI_ERROR_NONE) {
        first_err = nrc;
      }
    }
  }
  return first_err;
}

/**
 * @brief Destroys the underlying cfc_signal_t and restores the active UI signal
 * pointer.
 *
 * @param cfc_sig Pointer to the cfc_signal_t handle to destroy.
 * @param prev_sig Previous active UI signal pointer to restore.
 * @return UI_ERROR_NONE on success, or percolated destructor error.
 */
static ui_error_t ui_sig_cfc_destroy(cfc_signal_t **cfc_sig,
                                     ui_signal_t *prev_sig) {
  cfc_error_e cfc_rc = cfc_signal_destroy(cfc_sig);
  g_active_ui_sig = prev_sig;
  return ui_sig_check_cfc(cfc_rc);
}

/**
 * @brief Arena teardown callback invoked by `ui_arena_destroy()` for every
 *        arena-allocated `ui_signal_t` still holding a live `cfc_signal_t`.
 *
 * @param user_data Pointer to the arena-allocated ui_signal_t.
 * @return UI_ERROR_NONE on success, or percolated destructor error.
 */
static ui_error_t ui_signal_arena_cleanup(void *user_data) {
  ui_signal_t *sig = (ui_signal_t *)user_data;
  cfc_signal_t *cfc_sig = NULL;
  ui_signal_t *prev_sig = NULL;

  if (sig->legacy_subs) {
    C_MULTIPLATFORM_FREE(sig->legacy_subs);
    sig->legacy_subs = NULL;
    sig->legacy_subs_count = 0;
    sig->legacy_subs_cap = 0;
  }

  if (!sig->cfc_sig || !sig->owns_cfc_sig) {
    sig->cfc_sig = NULL;
    return UI_ERROR_NONE;
  }

  cfc_sig = sig->cfc_sig;
  sig->cfc_sig = NULL;
  prev_sig = g_active_ui_sig;
  g_active_ui_sig = sig;

  return ui_sig_cfc_destroy(&cfc_sig, prev_sig);
}

/*
 * @brief Obtains the shared `cfc_signal_graph_t` backing UI reactive nodes.
 *
 * @param out_graph Non-NULL output pointer receiving the graph handle.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_get_default_graph(cfc_signal_graph_t **out_graph) {
  cfc_error_e cfc_rc;

  if (!out_graph) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!g_ui_cfc_graph) {
    cfc_rc = cfc_signal_graph_create(&g_ui_cfc_allocator,
                                     CFC_SYNC_MULTI_THREADED, &g_ui_cfc_graph);
    if (cfc_rc != CFC_OK) {
      return ui_error_map_cfc(cfc_rc);
    }
  }
  *out_graph = g_ui_cfc_graph;
  return UI_ERROR_NONE;
}

/**
 * @brief Shuts down and frees the shared default `cfc_signal_graph_t`.
 *
 * @return UI_ERROR_NONE on success, or UI_ERROR_CONFLICT if live nodes exist.
 */
ui_error_t ui_signal_shutdown_default_graph(void) {
  return ui_error_map_cfc(cfc_signal_graph_destroy(&g_ui_cfc_graph));
}

/*
 * @brief Creates a new signal backed by `cfc_signal_t`.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param initial_value Initial payload value.
 * @param type Payload type discriminator.
 * @param equality_fn Optional custom equality callback.
 * @param destructor_fn Optional custom destructor callback.
 * @param mode Signal synchronization mode.
 * @param out_signal Non-NULL output pointer receiving created signal.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t
ui_signal_create(struct ui_arena *arena, union ui_signal_payload initial_value,
                 enum ui_signal_type type, ui_equality_fn equality_fn,
                 ui_destructor_fn destructor_fn, enum ui_signal_mode mode,
                 ui_signal_t **out_signal) {
  cfc_signal_graph_t *graph = NULL;
  cfc_allocator_t arena_alloc;
  cfc_signal_options_t opts;
  cfc_signal_payload_u cfc_init;
  ui_signal_t *sig = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = NULL;
  if (mode != UI_SIGNAL_MODE_SINGLE_THREADED &&
      mode != UI_SIGNAL_MODE_MULTI_THREADED) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (arena) {
    void *raw = NULL;
    ui_sig_arena_vtable_destroy(arena, &arena_alloc);
    rc = ui_arena_alloc(arena, sizeof(ui_signal_t), sizeof(void *), &raw);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    sig = (ui_signal_t *)raw;
  } else {
    sig = (ui_signal_t *)C_MULTIPLATFORM_MALLOC(sizeof(ui_signal_t));
    if (!sig) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
  }

  memset(sig, 0, sizeof(*sig));
  sig->type = type;
  sig->equality_fn = equality_fn;
  sig->destructor_fn = destructor_fn;
  sig->arena = arena;
  sig->owns_cfc_sig = 1;

  memset(&opts, 0, sizeof(opts));
  opts.alloc = arena ? &arena_alloc : &g_ui_cfc_allocator;
  opts.sync_mode = (mode == UI_SIGNAL_MODE_MULTI_THREADED)
                       ? CFC_SYNC_MULTI_THREADED
                       : CFC_SYNC_SINGLE_THREADED;
  opts.equality_fn = equality_fn ? ui_cfc_equality_bridge : NULL;
  opts.destructor_fn = destructor_fn ? ui_cfc_destructor_bridge : NULL;

  memset(&cfc_init, 0, sizeof(cfc_init));
  ui_sig_payload_to_cfc_destroy(type, initial_value, &cfc_init);
  rc = ui_error_map_cfc(cfc_signal_create_in_graph(
      graph, cfc_init, ui_signal_type_to_cfc(type), &opts, &sig->cfc_sig));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (arena) {
    rc = ui_arena_register_cleanup(arena, ui_signal_arena_cleanup, sig);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  *out_signal = sig;
  sig = NULL;

cleanup:
  if (sig != NULL) {
    if (sig->cfc_sig != NULL) {
      ui_signal_t *prev_sig = g_active_ui_sig;
      g_active_ui_sig = sig;
      rc = ui_error_coalesce_cfc_destroy(rc, cfc_signal_destroy(&sig->cfc_sig));
      g_active_ui_sig = prev_sig;
      g_last_ui_reactive_cb_err = UI_ERROR_NONE;
    }
    if (!arena) {
      C_MULTIPLATFORM_FREE(sig);
    }
  }
  return rc;
}

/*
 * @brief Wraps an existing borrowed `cfc_signal_t` as a non-owning UI signal.
 *
 * @param arena Optional arena for wrapper storage (NULL uses heap).
 * @param cfc_sig Non-NULL borrowed `cfc_signal_t` handle.
 * @param type UI payload type tag corresponding to `cfc_sig`.
 * @param out_signal Non-NULL output pointer receiving wrapper `ui_signal_t`.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_wrap_borrowed_cfc(struct ui_arena *arena,
                                       cfc_signal_t *cfc_sig,
                                       enum ui_signal_type type,
                                       ui_signal_t **out_signal) {
  ui_signal_t *sig = NULL;
  ui_error_t rc;

  if (!cfc_sig || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = NULL;

  if (arena) {
    void *raw = NULL;
    rc = ui_arena_alloc(arena, sizeof(ui_signal_t), sizeof(void *), &raw);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    sig = (ui_signal_t *)raw;
  } else {
    sig = (ui_signal_t *)C_MULTIPLATFORM_MALLOC(sizeof(ui_signal_t));
    if (!sig) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  memset(sig, 0, sizeof(*sig));
  sig->cfc_sig = cfc_sig;
  sig->type = type;
  sig->arena = arena;
  sig->owns_cfc_sig = 0;

  if (arena) {
    rc = ui_arena_register_cleanup(arena, ui_signal_arena_cleanup, sig);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  *out_signal = sig;
  return UI_ERROR_NONE;
}

/*
 * @brief Gets the current value of the signal and tracks reactive dependencies.
 *
 * @param signal Non-NULL live signal handle.
 * @param out_value Non-NULL output payload pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_get(ui_signal_t *signal,
                         union ui_signal_payload *out_value) {
  struct ui_reactive_node *legacy_node = NULL;
  cfc_signal_payload_u cfc_val;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  if (!signal || !out_value || !signal->cfc_sig) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ui_sig_get_legacy_node_destroy(&legacy_node);
  if (legacy_node) {
    rc = ui_signal_add_legacy_sub(signal, legacy_node);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  cfc_rc = cfc_signal_get(signal->cfc_sig, &cfc_val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_sig_payload_from_cfc_destroy(signal->type, cfc_val, out_value);
}

/*
 * @brief Reads the current value of the signal without registering a
 * dependency.
 *
 * @param signal Non-NULL live signal handle.
 * @param out_value Non-NULL output payload pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_peek(ui_signal_t *signal,
                          union ui_signal_payload *out_value) {
  cfc_signal_payload_u cfc_val;
  cfc_error_e cfc_rc;

  if (!out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_signal_peek(signal ? signal->cfc_sig : NULL, &cfc_val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_sig_payload_from_cfc_destroy(signal->type, cfc_val, out_value);
}

/*
 * @brief Sets the value of the signal, propagating updates through the DAG.
 *
 * @param signal Non-NULL live signal handle.
 * @param new_value New payload value to store.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_set(ui_signal_t *signal,
                         union ui_signal_payload new_value) {
  cfc_signal_payload_u old_val;
  cfc_signal_payload_u cfc_new;
  cfc_signal_payload_u cur_val;
  ui_signal_t *prev_sig = NULL;
  int active_pushed = 0;
  int has_legacy = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!signal || !signal->cfc_sig) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(&old_val, 0, sizeof(old_val));
  memset(&cfc_new, 0, sizeof(cfc_new));
  memset(&cur_val, 0, sizeof(cur_val));

  has_legacy = (signal->legacy_subs_count > 0) ? 1 : 0;
  if (has_legacy) {
    ui_sig_peek_raw_destroy(signal->cfc_sig, &old_val);
  }

  ui_sig_payload_to_cfc_destroy(signal->type, new_value, &cfc_new);
  prev_sig = g_active_ui_sig;
  g_active_ui_sig = signal;
  active_pushed = 1;

  rc = ui_sig_check_cfc(cfc_signal_set(signal->cfc_sig, cfc_new));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  g_active_ui_sig = prev_sig;
  active_pushed = 0;

  if (has_legacy) {
    ui_sig_peek_raw_destroy(signal->cfc_sig, &cur_val);
    if (memcmp(&old_val, &cur_val, sizeof(old_val)) != 0) {
      rc = ui_signal_notify_legacy_subs(signal);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
  }

cleanup:
  if (active_pushed) {
    g_active_ui_sig = prev_sig;
  }
  return rc;
}

/*
 * @brief Updates the value of the signal using a functional update callback.
 *
 * @param signal Non-NULL live signal handle.
 * @param update_fn Non-NULL functional update callback.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_update(ui_signal_t *signal, ui_update_fn update_fn) {
  struct ui_cfc_update_ctx ctx;
  cfc_signal_payload_u old_val;
  cfc_signal_payload_u cur_val;
  ui_signal_t *prev_sig = NULL;
  int active_pushed = 0;
  int has_legacy = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!signal || !update_fn || !signal->cfc_sig) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(&old_val, 0, sizeof(old_val));
  memset(&cur_val, 0, sizeof(cur_val));

  has_legacy = (signal->legacy_subs_count > 0) ? 1 : 0;
  if (has_legacy) {
    ui_sig_peek_raw_destroy(signal->cfc_sig, &old_val);
  }

  ctx.sig = signal;
  ctx.update_fn = update_fn;
  prev_sig = g_active_ui_sig;
  g_active_ui_sig = signal;
  active_pushed = 1;

  rc = ui_sig_check_cfc(
      cfc_signal_update(signal->cfc_sig, ui_cfc_update_bridge, &ctx));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  g_active_ui_sig = prev_sig;
  active_pushed = 0;

  if (has_legacy) {
    ui_sig_peek_raw_destroy(signal->cfc_sig, &cur_val);
    if (memcmp(&old_val, &cur_val, sizeof(old_val)) != 0) {
      rc = ui_signal_notify_legacy_subs(signal);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
  }

cleanup:
  if (active_pushed) {
    g_active_ui_sig = prev_sig;
  }
  return rc;
}

/*
 * @brief Destroys the signal and runs any configured destructor callback.
 *
 * @param signal Signal handle to destroy.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_destroy(ui_signal_t *signal) {
  ui_error_t rc;

  if (!signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_signal_arena_cleanup(signal);
  if (rc != UI_ERROR_NONE) {
    if (!signal->arena) {
      C_MULTIPLATFORM_FREE(signal);
    }
    return rc;
  }

  if (!signal->arena) {
    C_MULTIPLATFORM_FREE(signal);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Begins a coalesced reactive mutation batch transaction.
 *
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_batch_begin(void) {
  cfc_signal_graph_t *graph = NULL;
  ui_error_t rc;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_error_map_cfc(cfc_signal_batch_begin(graph));
}

/**
 * @brief Ends a coalesced reactive mutation batch and flushes dirty nodes.
 *
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_batch_end(void) {
  cfc_signal_graph_t *graph = NULL;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  cfc_rc = cfc_signal_batch_end(graph);
  if (cfc_rc != CFC_OK) {
    return ui_reactive_consume_cfc_error(cfc_rc);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Enters an untracked read scope suppressing dependency registration.
 *
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_untracked_begin(void) {
  cfc_signal_graph_t *graph = NULL;
  ui_error_t rc;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_error_map_cfc(cfc_signal_untracked_begin(graph));
}

/**
 * @brief Exits an untracked read scope previously opened by
 * `ui_signal_untracked_begin`.
 *
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_signal_untracked_end(void) {
  cfc_signal_graph_t *graph = NULL;
  ui_error_t rc;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_error_map_cfc(cfc_signal_untracked_end(graph));
}

/*
 * @brief Retrieves the underlying `cfc_signal_t` handle owned by `signal`.
 *
 * @param signal Non-NULL UI signal handle.
 * @param out_cfc_signal Non-NULL output pointer receiving `cfc_signal_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_signal_get_cfc(ui_signal_t *signal,
                             cfc_signal_t **out_cfc_signal) {
  if (!signal || !out_cfc_signal || !signal->cfc_sig) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_signal = signal->cfc_sig;
  return UI_ERROR_NONE;
}
