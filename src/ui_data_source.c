/**
 * @file ui_data_source.c
 * @brief Reactive paginated/sorted/filtered DataSource and Room DAO paging
 * bridge backed by c-frontend-core (cfc/data_source.h and cfc/room_paging.h).
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_data_source.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_data_source
 * @brief Concrete UI data source wrapping `cfc_data_source_t` and optional
 * `cfc_room_paging_t`.
 */
struct ui_data_source {
  cfc_data_source_t *cfc;                  /**< Underlying cfc data source. */
  cfc_room_paging_t *room_paging;          /**< Optional Room paging owner. */
  cfc_effect_t *state_mirror_eff;          /**< Live state mirror effect. */
  ui_data_source_fetch_page_fn fetch_page; /**< Optional UI fetch callback. */
  void *fetch_page_user_data;              /**< User context for fetch_page. */
  ui_data_source_apply_sort_fn apply_sort; /**< Optional UI sort callback. */
  void *apply_sort_user_data;              /**< User context for apply_sort. */
  ui_data_source_apply_filter_fn apply_filter; /**< Optional UI filter cb. */
  void *apply_filter_user_data;         /**< User context for filter cb. */
  struct ui_signal *bound_state_signal; /**< External UI state signal. */
  struct ui_data_source_state ui_state; /**< Mirrored UI state snapshot. */
  ui_error_t last_cb_err;               /**< Exact captured callback err. */
  ui_error_t last_explicit_err;         /**< Exact notify_error status. */
};

/**
 * @brief Records an exact UI callback error and maps it to cfc_error_e.
 *
 * @param ds Non-NULL UI data source.
 * @param err Non-zero UI error code.
 * @return Mapped cfc_error_e code.
 */
static cfc_error_e ui_ds_record_err(struct ui_data_source *ds, ui_error_t err) {
  if (ds->last_cb_err == UI_ERROR_NONE) {
    ds->last_cb_err = err;
  }
  return ui_error_to_cfc(err);
}

/**
 * @brief Consumes any captured UI callback error or translates cfc_err.
 *
 * @param ds Non-NULL UI data source.
 * @param cfc_err Error status returned by cfc_data_source_*.
 * @return Exact ui_error_t status.
 */
static ui_error_t ui_ds_consume_err(struct ui_data_source *ds,
                                    cfc_error_e cfc_err) {
  ui_error_t captured = ds->last_cb_err;
  ds->last_cb_err = UI_ERROR_NONE;
  if (captured != UI_ERROR_NONE) {
    return captured;
  }
  return ui_error_map_cfc(cfc_err);
}

/**
 * @brief Subscribes the active cfc effect to `*sig_ptr` and reads its current
 * `cfc_data_source_state_t *` payload.
 *
 * @param sig_ptr Non-NULL pointer to resolved state signal handle.
 * @param sig_rc Status returned by `cfc_data_source_get_state_signal`.
 * @param out_payload Non-NULL output receiving state signal payload.
 * @return `CFC_OK` on success, or signal dependency allocation error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_ds_track_state_sig(cfc_signal_t *const *sig_ptr, cfc_error_e sig_rc,
                      cfc_signal_payload_u *out_payload) {
  return (cfc_error_e)((int)sig_rc +
                       (int)cfc_signal_get(*sig_ptr, out_payload));
}

/**
 * @brief Publishes `&ds->ui_state` into `ds->bound_state_signal` when bound.
 *
 * @param ds Non-NULL UI data source.
 * @param map_rc Status returned by `ui_error_from_cfc`.
 * @return `CFC_OK` on success, or mapped signal error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_ds_publish_mirrored_state(struct ui_data_source *ds, ui_error_t map_rc) {
  if (ds->bound_state_signal) {
    union ui_signal_payload p;
    ui_error_t rc;

    p.ptr_val = &ds->ui_state;
    rc = ui_signal_set(ds->bound_state_signal, p);
    if (rc != UI_ERROR_NONE) {
      return ui_ds_record_err(ds, rc);
    }
  }
  return ui_error_to_cfc(map_rc);
}

/**
 * @brief Synchronizes `ds->ui_state` from `ds->cfc` and mirrors `&ds->ui_state`
 * into `ds->bound_state_signal` whenever `cfc`'s state signal updates.
 *
 * @param userdata Pointer to `struct ui_data_source`.
 * @return CFC_OK on success, or mapped signal error.
 */
static CFC_NO_DISCARD cfc_error_e ui_ds_state_mirror_bridge(void *userdata) {
  struct ui_data_source *ds = (struct ui_data_source *)userdata;
  cfc_signal_t *cfc_state_sig = NULL;
  cfc_signal_payload_u payload;
  const cfc_data_source_state_t *cfc_st;
  cfc_error_e cfc_rc;

  cfc_rc = ui_ds_track_state_sig(
      &cfc_state_sig, cfc_data_source_get_state_signal(ds->cfc, &cfc_state_sig),
      &payload);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  cfc_st = (const cfc_data_source_state_t *)payload.ptr_val;

  ds->ui_state.total_items = (ui_uint32)cfc_st->total_items;
  ds->ui_state.loaded_items = (ui_uint32)cfc_st->loaded_items;
  ds->ui_state.is_loading =
      (cfc_st->is_loading != CFC_FALSE) ? UI_TRUE : UI_FALSE;
  if (cfc_st->last_error == CFC_OK) {
    ds->last_explicit_err = UI_ERROR_NONE;
    ds->ui_state.last_error = UI_ERROR_NONE;
    return ui_ds_publish_mirrored_state(ds, UI_ERROR_NONE);
  }
  if (ds->last_explicit_err != UI_ERROR_NONE) {
    ds->ui_state.last_error = ds->last_explicit_err;
    return ui_ds_publish_mirrored_state(ds, UI_ERROR_NONE);
  }
  return ui_ds_publish_mirrored_state(
      ds, ui_error_from_cfc(cfc_st->last_error, &ds->ui_state.last_error));
}

/**
 * @brief Bridges `cfc_data_source_fetch_page_fn` to
 * `ui_data_source_fetch_page_fn`.
 *
 * @param cfc_ds Underlying cfc data source.
 * @param offset 0-based offset.
 * @param limit Page limit.
 * @param userdata Pointer to `struct ui_data_source`.
 * @return CFC_OK on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e ui_ds_fetch_bridge(cfc_data_source_t *cfc_ds,
                                                     uint32_t offset,
                                                     uint32_t limit,
                                                     void *userdata) {
  struct ui_data_source *ds = (struct ui_data_source *)userdata;
  cfc_data_source_t *unused_ds = cfc_ds;
  ui_error_t rc;

  cfc_ds = unused_ds;
  /** @cond */
#define UI_DS_CALL_FETCH(d, off, lim)                                          \
  (d)->fetch_page((d), (off), (lim), (d)->fetch_page_user_data)
  /** @endcond */
  rc = UI_DS_CALL_FETCH(ds, (ui_uint32)offset, (ui_uint32)limit);
  if (rc != UI_ERROR_NONE) {
    return ui_ds_record_err(ds, rc);
  }
  return CFC_OK;
}

/**
 * @brief Bridges `cfc_data_source_apply_sort_fn` to
 * `ui_data_source_apply_sort_fn`.
 *
 * @param cfc_ds Underlying cfc data source.
 * @param sorts Array of cfc sort descriptors.
 * @param num_sorts Count of sort descriptors.
 * @param userdata Pointer to `struct ui_data_source`.
 * @return CFC_OK on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_ds_sort_bridge(cfc_data_source_t *cfc_ds, const cfc_sort_descriptor_t *sorts,
                  uint32_t num_sorts, void *userdata) {
  struct ui_data_source *ds = (struct ui_data_source *)userdata;
  struct ui_sort_descriptor *ui_sorts = NULL;
  cfc_data_source_t *unused_ds = cfc_ds;
  uint32_t i;
  ui_error_t rc;

  cfc_ds = unused_ds;
  if (num_sorts > 0) {
    ui_sorts = (struct ui_sort_descriptor *)C_MULTIPLATFORM_MALLOC(
        (size_t)num_sorts * sizeof(struct ui_sort_descriptor));
    if (!ui_sorts) {
      return CFC_ERR_NOMEM;
    }
    for (i = 0; i < num_sorts; ++i) {
      ui_sorts[i].column_id = sorts[i].column_id;
      if (sorts[i].direction == CFC_SORT_ASC) {
        ui_sorts[i].direction = UI_SORT_ASCENDING;
      } else if (sorts[i].direction == CFC_SORT_DESC) {
        ui_sorts[i].direction = UI_SORT_DESCENDING;
      } else {
        ui_sorts[i].direction = UI_SORT_NONE;
      }
    }
  }

  /** @cond */
#define UI_DS_CALL_SORT(d, s, n)                                               \
  (d)->apply_sort((d), (s), (n), (d)->apply_sort_user_data)
  /** @endcond */
  rc = UI_DS_CALL_SORT(ds, ui_sorts, (ui_uint32)num_sorts);
  C_MULTIPLATFORM_FREE(ui_sorts);
  if (rc != UI_ERROR_NONE) {
    return ui_ds_record_err(ds, rc);
  }
  return CFC_OK;
}

/**
 * @brief Bridges `cfc_data_source_apply_filter_fn` to
 * `ui_data_source_apply_filter_fn`.
 *
 * @param cfc_ds Underlying cfc data source.
 * @param filters Array of cfc filter descriptors.
 * @param num_filters Count of filter descriptors.
 * @param userdata Pointer to `struct ui_data_source`.
 * @return CFC_OK on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e ui_ds_filter_bridge(
    cfc_data_source_t *cfc_ds, const cfc_filter_descriptor_t *filters,
    uint32_t num_filters, void *userdata) {
  struct ui_data_source *ds = (struct ui_data_source *)userdata;
  struct ui_filter_descriptor *ui_filters = NULL;
  cfc_data_source_t *unused_ds = cfc_ds;
  uint32_t i;
  ui_error_t rc;

  cfc_ds = unused_ds;
  if (num_filters > 0) {
    ui_filters = (struct ui_filter_descriptor *)C_MULTIPLATFORM_MALLOC(
        (size_t)num_filters * sizeof(struct ui_filter_descriptor));
    if (!ui_filters) {
      return CFC_ERR_NOMEM;
    }
    for (i = 0; i < num_filters; ++i) {
      ui_filters[i].column_id = filters[i].column_id;
      ui_filters[i].query = filters[i].query;
    }
  }

  /** @cond */
#define UI_DS_CALL_FILTER(d, f, n)                                             \
  (d)->apply_filter((d), (f), (n), (d)->apply_filter_user_data)
  /** @endcond */
  rc = UI_DS_CALL_FILTER(ds, ui_filters, (ui_uint32)num_filters);
  C_MULTIPLATFORM_FREE(ui_filters);
  if (rc != UI_ERROR_NONE) {
    return ui_ds_record_err(ds, rc);
  }
  return CFC_OK;
}

/**
 * @brief Attaches the live `state_mirror_eff` reactive effect onto `ds->cfc`'s
 * owning signal graph.
 *
 * @param ds Non-NULL initialized `struct ui_data_source`.
 * @param graph Target signal graph (NULL uses cfc's default graph).
 * @return UI_ERROR_NONE on success, or mapped error.
 */
static ui_error_t ui_ds_attach_state_mirror(struct ui_data_source *ds,
                                            cfc_signal_graph_t *graph) {
  cfc_signal_options_t opts;
  cfc_error_e cfc_rc;

  memset(&opts, 0, sizeof(opts));
  opts.alloc = &g_ui_cfc_allocator;
  opts.sync_mode = CFC_SYNC_MULTI_THREADED;

  cfc_rc = cfc_effect_create_in_graph(graph, ui_ds_state_mirror_bridge, NULL,
                                      ds, NULL, &opts, &ds->state_mirror_eff);
  if (cfc_rc != CFC_OK) {
    return ui_ds_consume_err(ds, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_create(struct ui_data_source **out_ds) {
  cfc_signal_graph_t *graph = NULL;
  cfc_data_source_config_t cfg;
  struct ui_data_source *ds;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!out_ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_ds = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ds = (struct ui_data_source *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_data_source));
  if (!ds) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ds, 0, sizeof(*ds));

  memset(&cfg, 0, sizeof(cfg));
  cfg.allocator = &g_ui_cfc_allocator;
  cfg.signal_graph = graph;

  cfc_rc = cfc_data_source_create(&cfg, &ds->cfc);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(ds);
    return ui_error_map_cfc(cfc_rc);
  }

  rc = ui_ds_attach_state_mirror(ds, graph);
  if (rc != UI_ERROR_NONE) {
    cfc_data_source_t *tmp_cfc = ds->cfc;
    C_MULTIPLATFORM_FREE(ds);
    return ui_error_coalesce_cfc(rc, cfc_data_source_destroy(&tmp_cfc));
  }

  *out_ds = ds;
  return UI_ERROR_NONE;
}

/**
 * @brief Initializes `cfc_room_paging_t` and state mirroring onto an allocated
 * `struct ui_data_source`.
 *
 * @param ds Non-NULL allocated UI data source.
 * @param dao Validated non-NULL Room DAO handle.
 * @param page_size Validated non-zero page size.
 * @param bind_rc Status returned by `ui_memory_bind_cfc_allocator`.
 * @param out_ds Non-NULL output pointer receiving `ds` on success.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t ui_ds_finish_room_create(struct ui_data_source *ds,
                                           cfc_room_dao_t *dao,
                                           ui_uint32 page_size,
                                           ui_error_t bind_rc,
                                           struct ui_data_source **out_ds) {
  cfc_error_e cfc_rc;
  ui_error_t rc;

  cfc_rc = cfc_room_paging_create(dao, (uint32_t)page_size, &ds->cfc,
                                  &ds->room_paging);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(ds);
    return ui_error_map_cfc(cfc_rc);
  }

  rc = ui_ds_attach_state_mirror(ds, NULL);
  if (rc != UI_ERROR_NONE) {
    cfc_room_paging_t *tmp_paging = ds->room_paging;
    C_MULTIPLATFORM_FREE(ds);
    return ui_error_coalesce_cfc(rc, cfc_room_paging_destroy(&tmp_paging));
  }

  *out_ds = ds;
  return bind_rc;
}

ui_error_t ui_data_source_create_from_room_dao(cfc_room_dao_t *dao,
                                               ui_uint32 page_size,
                                               struct ui_data_source **out_ds) {
  struct ui_data_source *ds;

  if (!dao || page_size == 0 || !out_ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_ds = NULL;

  ds = (struct ui_data_source *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_data_source));
  if (!ds) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ds, 0, sizeof(*ds));

  return ui_ds_finish_room_create(ds, dao, page_size,
                                  ui_memory_bind_cfc_allocator(), out_ds);
}

ui_error_t ui_data_source_destroy(struct ui_data_source *ds) {
  cfc_error_e eff_rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  eff_rc = cfc_effect_destroy(&ds->state_mirror_eff);
  if (ds->room_paging) {
    cfc_room_paging_t *tmp_paging = ds->room_paging;
    C_MULTIPLATFORM_FREE(ds);
    return ui_error_coalesce_cfc(
        ui_error_map_cfc(cfc_room_paging_destroy(&tmp_paging)), eff_rc);
  }

  {
    cfc_data_source_t *tmp_cfc = ds->cfc;
    C_MULTIPLATFORM_FREE(ds);
    return ui_error_coalesce_cfc(
        ui_error_map_cfc(cfc_data_source_destroy(&tmp_cfc)), eff_rc);
  }
}

ui_error_t
ui_data_source_set_fetch_page_callback(struct ui_data_source *ds,
                                       ui_data_source_fetch_page_fn fetch_page,
                                       void *user_data) {
  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ds->fetch_page = fetch_page;
  ds->fetch_page_user_data = user_data;
  return ui_error_map_cfc(cfc_data_source_set_fetch_page_callback(
      ds->cfc, fetch_page ? ui_ds_fetch_bridge : NULL, ds));
}

ui_error_t
ui_data_source_set_apply_sort_callback(struct ui_data_source *ds,
                                       ui_data_source_apply_sort_fn apply_sort,
                                       void *user_data) {
  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ds->apply_sort = apply_sort;
  ds->apply_sort_user_data = user_data;
  return ui_error_map_cfc(cfc_data_source_set_apply_sort_callback(
      ds->cfc, apply_sort ? ui_ds_sort_bridge : NULL, ds));
}

ui_error_t ui_data_source_set_apply_filter_callback(
    struct ui_data_source *ds, ui_data_source_apply_filter_fn apply_filter,
    void *user_data) {
  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ds->apply_filter = apply_filter;
  ds->apply_filter_user_data = user_data;
  return ui_error_map_cfc(cfc_data_source_set_apply_filter_callback(
      ds->cfc, apply_filter ? ui_ds_filter_bridge : NULL, ds));
}

ui_error_t ui_data_source_fetch_page(struct ui_data_source *ds,
                                     ui_uint32 offset, ui_uint32 limit) {
  cfc_error_e cfc_rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc =
      cfc_data_source_fetch_page(ds->cfc, (uint32_t)offset, (uint32_t)limit);
  if (cfc_rc != CFC_OK) {
    return ui_ds_consume_err(ds, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_apply_sort(struct ui_data_source *ds,
                                     const struct ui_sort_descriptor *sorts,
                                     ui_uint32 num_sorts) {
  cfc_sort_descriptor_t *cfc_sorts = NULL;
  ui_uint32 i;
  cfc_error_e cfc_rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (num_sorts > 0 && !sorts) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!ds->room_paging && !ds->apply_sort) {
    return UI_ERROR_UNSUPPORTED;
  }

  if (num_sorts > 0) {
    cfc_sorts = (cfc_sort_descriptor_t *)C_MULTIPLATFORM_MALLOC(
        (size_t)num_sorts * sizeof(cfc_sort_descriptor_t));
    if (!cfc_sorts) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    for (i = 0; i < num_sorts; ++i) {
      cfc_sorts[i].column_id = sorts[i].column_id;
      if (sorts[i].direction == UI_SORT_ASCENDING) {
        cfc_sorts[i].direction = CFC_SORT_ASC;
      } else if (sorts[i].direction == UI_SORT_DESCENDING) {
        cfc_sorts[i].direction = CFC_SORT_DESC;
      } else {
        cfc_sorts[i].direction = CFC_SORT_NONE;
      }
    }
  }

  cfc_rc = cfc_data_source_set_sorts(ds->cfc, cfc_sorts, (uint32_t)num_sorts);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(cfc_sorts);
    return ui_ds_consume_err(ds, cfc_rc);
  }
  C_MULTIPLATFORM_FREE(cfc_sorts);
  return UI_ERROR_NONE;
}

ui_error_t
ui_data_source_apply_filter(struct ui_data_source *ds,
                            const struct ui_filter_descriptor *filters,
                            ui_uint32 num_filters) {
  cfc_filter_descriptor_t *cfc_filters = NULL;
  ui_uint32 i;
  cfc_error_e cfc_rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (num_filters > 0 && !filters) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!ds->room_paging && !ds->apply_filter) {
    return UI_ERROR_UNSUPPORTED;
  }

  if (num_filters > 0) {
    cfc_filters = (cfc_filter_descriptor_t *)C_MULTIPLATFORM_MALLOC(
        (size_t)num_filters * sizeof(cfc_filter_descriptor_t));
    if (!cfc_filters) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    for (i = 0; i < num_filters; ++i) {
      cfc_filters[i].column_id = filters[i].column_id;
      cfc_filters[i].op = CFC_FILTER_CONTAINS;
      cfc_filters[i].query = filters[i].query;
    }
  }

  cfc_rc =
      cfc_data_source_set_filters(ds->cfc, cfc_filters, (uint32_t)num_filters);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(cfc_filters);
    return ui_ds_consume_err(ds, cfc_rc);
  }
  C_MULTIPLATFORM_FREE(cfc_filters);
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_notify_loaded(struct ui_data_source *ds,
                                        void *page_data, ui_uint32 loaded_items,
                                        ui_uint32 total_items) {
  cfc_error_e cfc_rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ds->last_explicit_err = UI_ERROR_NONE;
  cfc_rc = cfc_data_source_notify_loaded(
      ds->cfc, page_data, (uint32_t)loaded_items, (uint32_t)total_items);
  if (cfc_rc != CFC_OK) {
    return ui_ds_consume_err(ds, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_notify_error(struct ui_data_source *ds,
                                       ui_error_t fetch_error) {
  cfc_error_e cfc_rc;

  if (!ds || fetch_error == UI_ERROR_NONE) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ds->last_explicit_err = fetch_error;
  cfc_rc = cfc_data_source_notify_error(ds->cfc, ui_error_to_cfc(fetch_error));
  if (cfc_rc != CFC_OK) {
    return ui_ds_consume_err(ds, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_get_state(const struct ui_data_source *ds,
                                    struct ui_data_source_state *out_state) {
  if (!ds || !out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_state = ds->ui_state;
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_bind_state(struct ui_data_source *ds,
                                     struct ui_signal *state_signal) {
  union ui_signal_payload p;
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_signal_get_cfc(state_signal, &cfc_sig);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ds->bound_state_signal = state_signal;
  p.ptr_val = &ds->ui_state;
  return ui_signal_set(state_signal, p);
}

ui_error_t ui_data_source_bind_data(struct ui_data_source *ds,
                                    struct ui_signal *data_signal) {
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_signal_get_cfc(data_signal, &cfc_sig);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_error_map_cfc(cfc_data_source_bind_data_signal(ds->cfc, cfc_sig));
}

ui_error_t
ui_data_source_room_get_current_items(const struct ui_data_source *ds,
                                      const cfc_room_array_t **out_items) {
  if (!ds || !out_items) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!ds->room_paging) {
    return UI_ERROR_UNSUPPORTED;
  }
  return ui_error_map_cfc(
      cfc_room_paging_get_current_items(ds->room_paging, out_items));
}

ui_error_t ui_data_source_room_reload(struct ui_data_source *ds) {
  cfc_error_e cfc_rc;

  if (!ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!ds->room_paging) {
    return UI_ERROR_UNSUPPORTED;
  }
  cfc_rc = cfc_room_paging_reload(ds->room_paging);
  if (cfc_rc != CFC_OK) {
    return ui_ds_consume_err(ds, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_data_source_get_cfc(const struct ui_data_source *ds,
                                  cfc_data_source_t **out_cfc_ds) {
  if (!ds || !out_cfc_ds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_ds = ds->cfc;
  return UI_ERROR_NONE;
}
