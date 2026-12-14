/**
 * @file ui_computed.c
 * @brief Reactive computed derived signal implementation backed by
 * c-frontend-core (cfc/signals.h).
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_computed.h"
#include "ui_internal_mem.h"
#include "ui_signal_internal.h"
/* clang-format on */

/**
 * @struct ui_computed
 * @brief Concrete UI computed derived signal wrapping cfc_computed_t.
 */
struct ui_computed {
  cfc_computed_t *cfc_comp; /**< Underlying c-frontend-core computed handle. */
  ui_compute_fn compute_fn; /**< User derivation callback. */
  void *user_data;          /**< Opaque user context for compute_fn. */
  enum ui_signal_type type; /**< UI payload type discriminator. */
  struct ui_arena *arena;   /**< Owning arena (NULL if heap-owned). */
};

/**
 * @brief Converts a `union ui_signal_payload` into a `cfc_signal_payload_u`.
 *
 * @param type UI payload type tag.
 * @param src Source UI payload.
 * @param out_dst Non-NULL destination cfc payload pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_comp_payload_to_cfc_destroy(enum ui_signal_type type,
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
ui_comp_payload_from_cfc_destroy(enum ui_signal_type type,
                                 cfc_signal_payload_u src,
                                 union ui_signal_payload *out_dst) {
  UI_SIGNAL_PAYLOAD_FROM_CFC(type, src, out_dst);
  return UI_ERROR_NONE;
}

/**
 * @brief Populates a `cfc_allocator_t` vtable from a validated non-NULL arena.
 *
 * @param arena Non-NULL arena handle.
 * @param out_alloc Non-NULL output allocator vtable.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_comp_arena_vtable_destroy(struct ui_arena *arena,
                                               cfc_allocator_t *out_alloc) {
  return ui_arena_as_cfc_allocator(arena, out_alloc);
}

/**
 * @brief Bridges cfc_compute_fn to a caller-supplied ui_compute_fn.
 *
 * @param userdata Pointer to struct ui_computed.
 * @param out_val Output cfc payload.
 * @return CFC_OK on success, or mapped cfc_error_e on compute_fn failure.
 */
static CFC_NO_DISCARD cfc_error_e
ui_cfc_compute_bridge(void *userdata, cfc_signal_payload_u *out_val) {
  ui_computed_t *comp = (ui_computed_t *)userdata;
  union ui_signal_payload uval;
  ui_error_t rc;

  memset(&uval, 0, sizeof(uval));
  /** @cond */
#define UI_COMP_CALL_FN(c, pv) (c)->compute_fn((c)->user_data, (pv))
  /** @endcond */
  rc = UI_COMP_CALL_FN(comp, &uval);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  ui_comp_payload_to_cfc_destroy(comp->type, uval, out_val);
  return CFC_OK;
}

/**
 * @brief Arena LIFO cleanup callback unregistering an arena-allocated computed
 * node from the reactive graph before arena blocks are released.
 *
 * @param user_data Pointer to the arena-allocated ui_computed_t.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_computed_arena_cleanup(void *user_data) {
  ui_computed_t *comp = (ui_computed_t *)user_data;
  return ui_error_map_cfc(cfc_computed_destroy(&comp->cfc_comp));
}

/**
 * @brief Creates a new computed derived signal backed by `cfc_computed_t`.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param compute_fn Non-NULL derivation callback.
 * @param user_data User data passed to `compute_fn`.
 * @param type Payload type discriminator.
 * @param mode Signal synchronization mode.
 * @param out_computed Non-NULL output pointer receiving created handle.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE on cycle, or error code.
 */
ui_error_t ui_computed_create(struct ui_arena *arena, ui_compute_fn compute_fn,
                              void *user_data, enum ui_signal_type type,
                              enum ui_signal_mode mode,
                              ui_computed_t **out_computed) {
  cfc_signal_graph_t *graph = NULL;
  cfc_allocator_t arena_alloc;
  cfc_signal_options_t opts;
  ui_computed_t *comp = NULL;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!out_computed || !compute_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_computed = NULL;
  if (mode != UI_SIGNAL_MODE_SINGLE_THREADED &&
      mode != UI_SIGNAL_MODE_MULTI_THREADED) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (arena) {
    void *raw = NULL;
    ui_comp_arena_vtable_destroy(arena, &arena_alloc);
    rc = ui_arena_alloc(arena, sizeof(ui_computed_t), sizeof(void *), &raw);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    comp = (ui_computed_t *)raw;
  } else {
    comp = (ui_computed_t *)C_MULTIPLATFORM_MALLOC(sizeof(ui_computed_t));
    if (!comp) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  memset(comp, 0, sizeof(*comp));
  comp->compute_fn = compute_fn;
  comp->user_data = user_data;
  comp->type = type;
  comp->arena = arena;

  memset(&opts, 0, sizeof(opts));
  opts.alloc = arena ? &arena_alloc : &g_ui_cfc_allocator;
  opts.sync_mode = (mode == UI_SIGNAL_MODE_MULTI_THREADED)
                       ? CFC_SYNC_MULTI_THREADED
                       : CFC_SYNC_SINGLE_THREADED;

  cfc_rc = cfc_computed_create_in_graph(graph, ui_cfc_compute_bridge, comp,
                                        ui_signal_type_to_cfc(type), &opts,
                                        &comp->cfc_comp);
  if (cfc_rc != CFC_OK) {
    if (!arena) {
      C_MULTIPLATFORM_FREE(comp);
    }
    return ui_reactive_consume_cfc_error(cfc_rc);
  }

  if (arena) {
    rc = ui_arena_register_cleanup(arena, ui_computed_arena_cleanup, comp);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_cfc(rc, cfc_computed_destroy(&comp->cfc_comp));
    }
  }

  *out_computed = comp;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the current derived value and tracks reactive dependency edges.
 *
 * @param computed Non-NULL live computed signal handle.
 * @param out_value Non-NULL output payload pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE on cycle, or error code.
 */
ui_error_t ui_computed_get(ui_computed_t *computed,
                           union ui_signal_payload *out_value) {
  cfc_signal_payload_u cfc_val;
  cfc_error_e cfc_rc;

  if (!computed || !out_value || !computed->cfc_comp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_computed_get(computed->cfc_comp, &cfc_val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_comp_payload_from_cfc_destroy(computed->type, cfc_val, out_value);
}

/**
 * @brief Reads the cached derived value without registering a dependency edge.
 *
 * @param computed Non-NULL live computed signal handle.
 * @param out_value Non-NULL output payload pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE if evaluating, or error.
 */
ui_error_t ui_computed_peek(ui_computed_t *computed,
                            union ui_signal_payload *out_value) {
  cfc_signal_payload_u cfc_val;
  cfc_error_e cfc_rc;

  if (!computed || !out_value || !computed->cfc_comp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_computed_peek(computed->cfc_comp, &cfc_val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_comp_payload_from_cfc_destroy(computed->type, cfc_val, out_value);
}

/**
 * @brief Retrieves the underlying `cfc_computed_t` handle owned by `computed`.
 *
 * @param computed Non-NULL UI computed signal handle.
 * @param out_cfc_computed Non-NULL output pointer receiving `cfc_computed_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_computed_get_cfc(ui_computed_t *computed,
                               cfc_computed_t **out_cfc_computed) {
  if (!computed || !out_cfc_computed || !computed->cfc_comp) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_computed = computed->cfc_comp;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys the computed signal.
 *
 * @param computed Computed signal handle to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
ui_error_t ui_computed_destroy(ui_computed_t *computed) {
  cfc_computed_t *cfc_comp;

  if (!computed) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_comp = computed->cfc_comp;
  computed->cfc_comp = NULL;
  if (!computed->arena) {
    C_MULTIPLATFORM_FREE(computed);
  }
  return ui_error_map_cfc(cfc_computed_destroy(&cfc_comp));
}
