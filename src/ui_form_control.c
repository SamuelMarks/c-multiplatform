/**
 * @file ui_form_control.c
 * @brief Core reactive form control lifecycle, reactive signals, and
 * synchronous validation backed by `c-frontend-core` (`cfc/form_control.h`).
 */

/* clang-format off */
#include "ui_form_control_internal.h"
/* clang-format on */

/** @brief Active UI form control context for `cfc` equality/destructor bridges.
 */
static ui_form_control_t *g_active_ui_fc = NULL;

/**
 * @brief Converts a `cfc_signal_payload_u` into `union ui_signal_payload`.
 * @param[in] vtype UI payload type discriminator.
 * @param[in] is_str Non-zero when control uses `CFC_SIGNAL_TYPE_STRING`.
 * @param[in] cfc_src Source `cfc_signal_payload_u`.
 * @param[out] out_ui Non-NULL destination UI payload.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_payload_from_cfc_destroy(enum ui_signal_type vtype,
                                          ui_bool_t is_str,
                                          cfc_signal_payload_u cfc_src,
                                          union ui_signal_payload *out_ui) {
  memset(out_ui, 0, sizeof(*out_ui));
  if (is_str != UI_FALSE) {
    out_ui->ptr_val = (void *)cfc_src.str_val;
  } else if (vtype == UI_SIGNAL_TYPE_INT32) {
    out_ui->int_val = (ui_int32)cfc_src.i32_val;
  } else if (vtype == UI_SIGNAL_TYPE_FLOAT32) {
    out_ui->float_val = cfc_src.f32_val;
  } else if (vtype == UI_SIGNAL_TYPE_BOOL) {
    out_ui->bool_val = (cfc_src.bool_val != CFC_FALSE) ? UI_TRUE : UI_FALSE;
  } else {
    out_ui->ptr_val = cfc_src.ptr_val;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Converts a `union ui_signal_payload` into `cfc_signal_payload_u`.
 * @param[in] vtype UI payload type discriminator.
 * @param[in] is_str Non-zero when control uses `CFC_SIGNAL_TYPE_STRING`.
 * @param[in] ui_src Source UI payload.
 * @param[out] out_cfc Non-NULL destination `cfc_signal_payload_u`.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_payload_to_cfc_destroy(enum ui_signal_type vtype,
                                        ui_bool_t is_str,
                                        union ui_signal_payload ui_src,
                                        cfc_signal_payload_u *out_cfc) {
  memset(out_cfc, 0, sizeof(*out_cfc));
  if (is_str != UI_FALSE) {
    out_cfc->str_val =
        (ui_src.ptr_val != NULL) ? (char *)ui_src.ptr_val : (char *)(size_t) "";
  } else if (vtype == UI_SIGNAL_TYPE_INT32) {
    out_cfc->i32_val = (int32_t)ui_src.int_val;
  } else if (vtype == UI_SIGNAL_TYPE_FLOAT32) {
    out_cfc->f32_val = ui_src.float_val;
  } else if (vtype == UI_SIGNAL_TYPE_BOOL) {
    out_cfc->bool_val = (ui_src.bool_val != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  } else {
    out_cfc->ptr_val = ui_src.ptr_val;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Translates a `cfc_error_e` into `ui_error_t`, consuming any recorded
 * user callback error when non-OK.
 * @param[in] cfc_rc Status returned by `cfc_form_control_*`.
 * @return `UI_ERROR_NONE` when `cfc_rc == CFC_OK`, else exact `ui_error_t`.
 */
ui_error_t ui_fc_check_cfc(cfc_error_e cfc_rc) {
  if (cfc_rc == CFC_OK) {
    return UI_ERROR_NONE;
  }
  return ui_reactive_consume_cfc_error(cfc_rc);
}

/**
 * @brief Bridges `cfc_equality_fn` onto `g_active_ui_fc->equality_fn`.
 * @param[in] a First `cfc` signal payload.
 * @param[in] b Second `cfc` signal payload.
 * @param[out] out_equal Output receiving `CFC_TRUE` if equal.
 * @return `CFC_OK` on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e ui_fc_equality_bridge(cfc_signal_payload_u a,
                                                        cfc_signal_payload_u b,
                                                        cfc_bool_e *out_equal) {
  ui_form_control_t *fc = g_active_ui_fc;
  union ui_signal_payload ua;
  union ui_signal_payload ub;
  ui_bool_t eq = UI_FALSE;
  ui_error_t rc;

  if (!fc) {
    *out_equal = (memcmp(&a, &b, sizeof(a)) == 0) ? CFC_TRUE : CFC_FALSE;
    return CFC_OK;
  }
  ui_fc_payload_from_cfc_destroy(fc->value_type, fc->is_string_type, a, &ua);
  ui_fc_payload_from_cfc_destroy(fc->value_type, fc->is_string_type, b, &ub);
  /** @cond */
#define UI_FC_CALL_EQ(c, x, y, o) (c)->equality_fn((x), (y), (o))
  /** @endcond */
  rc = UI_FC_CALL_EQ(fc, ua, ub, &eq);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  *out_equal = (eq != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  return CFC_OK;
}

/**
 * @brief Bridges `cfc_destructor_fn` onto `g_active_ui_fc->destructor_fn`.
 * @param[in] val `cfc` signal payload to destroy.
 * @return `CFC_OK` on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_fc_destructor_bridge(cfc_signal_payload_u val) {
  ui_form_control_t *fc = g_active_ui_fc;
  union ui_signal_payload uval;
  ui_error_t rc;

  if (!fc) {
    return CFC_OK;
  }
  ui_fc_payload_from_cfc_destroy(fc->value_type, fc->is_string_type, val,
                                 &uval);
  /** @cond */
#define UI_FC_CALL_DTOR(c, v) (c)->destructor_fn((v))
  /** @endcond */
  rc = UI_FC_CALL_DTOR(fc, uval);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  return CFC_OK;
}

/**
 * @brief Retrieves the borrowed error signal from a live `cfc_form_control_t`.
 * @param[in] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[out] out_sig Non-NULL output receiving error signal handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_get_err_sig_destroy(const cfc_form_control_t *cfc_ctrl,
                                            cfc_signal_t **out_sig) {
  return ui_error_map_cfc(cfc_form_control_get_error_signal(cfc_ctrl, out_sig));
}

/**
 * @brief Retrieves the borrowed value signal from a live `cfc_form_control_t`.
 * @param[in] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[out] out_sig Non-NULL output receiving value signal handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_get_val_sig_destroy(const cfc_form_control_t *cfc_ctrl,
                                            cfc_signal_t **out_sig) {
  return ui_error_map_cfc(cfc_form_control_get_value_signal(cfc_ctrl, out_sig));
}

/**
 * @brief Retrieves the borrowed status signal from a live `cfc_form_control_t`.
 * @param[in] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[out] out_sig Non-NULL output receiving status signal handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_fc_get_status_sig_destroy(const cfc_form_control_t *cfc_ctrl,
                             cfc_signal_t **out_sig) {
  return ui_error_map_cfc(
      cfc_form_control_get_status_signal(cfc_ctrl, out_sig));
}

/**
 * @brief Retrieves the borrowed touched signal from a live
 * `cfc_form_control_t`.
 * @param[in] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[out] out_sig Non-NULL output receiving touched signal handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_fc_get_touched_sig_destroy(const cfc_form_control_t *cfc_ctrl,
                              cfc_signal_t **out_sig) {
  return ui_error_map_cfc(
      cfc_form_control_get_touched_signal(cfc_ctrl, out_sig));
}

/**
 * @brief Retrieves the borrowed dirty signal from a live `cfc_form_control_t`.
 * @param[in] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[out] out_sig Non-NULL output receiving dirty signal handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_fc_get_dirty_sig_destroy(const cfc_form_control_t *cfc_ctrl,
                            cfc_signal_t **out_sig) {
  return ui_error_map_cfc(cfc_form_control_get_dirty_signal(cfc_ctrl, out_sig));
}

/**
 * @brief Reactive `cfc_effect_t` mirroring `cfc_form_control_get_error_signal`
 * into `control->errors_signal`.
 * @param[in,out] userdata Pointer to `ui_form_control_t`.
 * @return `CFC_OK` on success, or mapped error.
 */
static CFC_NO_DISCARD cfc_error_e ui_fc_error_sync_effect_cb(void *userdata) {
  ui_form_control_t *ctrl = (ui_form_control_t *)userdata;
  cfc_signal_t *cfc_err_sig = NULL;
  const char *err_str = "";
  union ui_signal_payload ui_p;
  cfc_error_e cfc_rc;

  ui_fc_get_err_sig_destroy(ctrl->cfc_ctrl, &cfc_err_sig);
  cfc_rc = cfc_signal_string_get(cfc_err_sig, &err_str);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }

  memset(&ui_p, 0, sizeof(ui_p));
  ui_p.ptr_val = (err_str[0] != '\0') ? (void *)(size_t)err_str : NULL;
  return ui_error_to_cfc(ui_signal_set(ctrl->errors_signal, ui_p));
}

/**
 * @brief Bridges a `ui_validator_fn` onto `cfc_validator_fn`.
 * @param[in] cfc_ctrl Underlying `cfc_form_control_t *`.
 * @param[in] value Candidate `cfc_signal_payload_u`.
 * @param[in] userdata Pointer to `struct ui_fc_sync_validator_adapter`.
 * @param[out] out_valid Output receiving `CFC_TRUE` or `CFC_FALSE`.
 * @param[out] out_error_msg Non-NULL output receiving validator error message.
 * @return `CFC_OK` always.
 */
static CFC_NO_DISCARD cfc_error_e ui_fc_sync_validator_bridge(
    cfc_form_control_t *cfc_ctrl, cfc_signal_payload_u value, void *userdata,
    cfc_bool_e *out_valid, const char **out_error_msg) {
  struct ui_fc_sync_validator_adapter *ad =
      (struct ui_fc_sync_validator_adapter *)userdata;
  cfc_form_control_t *unused_c = cfc_ctrl;
  union ui_signal_payload uval;
  ui_bool_t valid = UI_FALSE;
  ui_error_t rc;

  cfc_ctrl = unused_c;
  ui_fc_payload_from_cfc_destroy(ad->control->value_type,
                                 ad->control->is_string_type, value, &uval);
  /** @cond */
#define UI_FC_CALL_SYNC_VAL(a, v, o)                                           \
  (a)->fn((a)->control, (v), (a)->user_data, (o))
  /** @endcond */
  rc = UI_FC_CALL_SYNC_VAL(ad, uval, &valid);
  if (rc != UI_ERROR_NONE) {
    *out_valid = CFC_FALSE;
    *out_error_msg = "Validation failed";
    return CFC_OK;
  }
  *out_valid = (valid != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  *out_error_msg = (*out_valid == CFC_TRUE) ? NULL : "Validation failed";
  return CFC_OK;
}

/**
 * @brief Removes `key` from `grp` during control teardown.
 * @param[in,out] grp Non-NULL parent UI form group.
 * @param[in] key Field key name in `grp`.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fc_remove_key_destroy(ui_form_group_t *grp,
                                           const char *key) {
  return ui_form_group_remove(grp, key);
}

/**
 * @brief Detaches `self_node` from `arr` during control teardown.
 * @param[in,out] arr Non-NULL parent UI form array.
 * @param[in] self_node Child control node being torn down.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fc_detach_arr_destroy(ui_form_array_t *arr,
                                           ui_form_node_t self_node) {
  return _ui_form_array_detach_child_node(arr, self_node);
}

/**
 * @brief Destroys `ctrl->cfc_ctrl` with `g_active_ui_fc` bound.
 * @param[in,out] ctrl Non-NULL form control being torn down.
 * @return `UI_ERROR_NONE` on success, or exact callback/cfc error.
 */
static ui_error_t ui_fc_destroy_cfc_ctrl_destroy(ui_form_control_t *ctrl) {
  ui_form_control_t *prev_fc = g_active_ui_fc;
  cfc_error_e cfc_rc;

  g_active_ui_fc = ctrl;
  cfc_rc = cfc_form_control_destroy(&ctrl->cfc_ctrl);
  g_active_ui_fc = prev_fc;
  return ui_fc_check_cfc(cfc_rc);
}

/**
 * @brief Detaches `control` from any attached parent `ui_form_group_t` or
 * `ui_form_array_t`.
 * @param[in,out] control Form control being torn down.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t
ui_form_control_detach_parent_destroy(ui_form_control_t *control) {
  ui_error_t rc = UI_ERROR_NONE;

  if (control->parent_group != NULL) {
    ui_form_group_t *grp = control->parent_group;
    char *key = control->parent_key;
    control->parent_group = NULL;
    control->parent_key = NULL;
    rc = ui_error_coalesce_destroy(rc, ui_fc_remove_key_destroy(grp, key));
    C_MULTIPLATFORM_FREE(key);
  } else {
    C_MULTIPLATFORM_FREE(control->parent_key);
    control->parent_key = NULL;
  }

  if (control->parent_array != NULL) {
    ui_form_array_t *arr = control->parent_array;
    ui_form_node_t self_node;
    control->parent_array = NULL;
    memset(&self_node, 0, sizeof(self_node));
    self_node.type = UI_FORM_NODE_CONTROL;
    self_node.node.control = control;
    rc =
        ui_error_coalesce_destroy(rc, ui_fc_detach_arr_destroy(arr, self_node));
  }
  return rc;
}

/**
 * @brief Internal idempotent teardown invoked by `ui_form_control_destroy` and
 * `ui_arena_register_cleanup`.
 * @param[in,out] user_data Non-NULL pointer to `ui_form_control_t`.
 * @return UI_ERROR_NONE on success, or earliest cleanup error.
 */
static ui_error_t ui_form_control_teardown_destroy(void *user_data) {
  ui_form_control_t *ctrl = (ui_form_control_t *)user_data;
  ui_error_t rc = UI_ERROR_NONE;

  if (ctrl->destroyed != UI_FALSE) {
    return UI_ERROR_NONE;
  }
  ctrl->destroyed = UI_TRUE;

  if (ctrl->async_shared != NULL) {
    struct ui_fc_async_shared *sh = ctrl->async_shared;
    ctrl->async_shared = NULL;
    rc = ui_error_coalesce_destroy(rc, ui_fc_mutex_lock_destroy(sh->mutex));
    rc = ui_error_coalesce_destroy(rc,
                                   ui_fc_atomic_store_destroy(&sh->alive, 0));
    sh->control = NULL;
    rc = ui_error_coalesce_destroy(rc, ui_fc_mutex_unlock_destroy(sh->mutex));
    rc = ui_error_coalesce_destroy(rc, ui_fc_async_shared_release_destroy(sh));
  }

  rc = ui_error_coalesce_destroy(rc,
                                 ui_form_control_detach_parent_destroy(ctrl));

  if (ctrl->err_sync_eff != NULL) {
    rc = ui_error_coalesce_cfc_destroy(rc,
                                       cfc_effect_destroy(&ctrl->err_sync_eff));
  }

  if (ctrl->errors_signal != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(ctrl->errors_signal));
    ctrl->errors_signal = NULL;
  }
  if (ctrl->dirty_signal != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(ctrl->dirty_signal));
    ctrl->dirty_signal = NULL;
  }
  if (ctrl->touched_signal != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(ctrl->touched_signal));
    ctrl->touched_signal = NULL;
  }
  if (ctrl->status_signal != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(ctrl->status_signal));
    ctrl->status_signal = NULL;
  }
  if (ctrl->value_signal != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(ctrl->value_signal));
    ctrl->value_signal = NULL;
  }

  rc = ui_error_coalesce_destroy(rc, ui_fc_destroy_cfc_ctrl_destroy(ctrl));
  return rc;
}

/**
 * @brief Shared constructor creating a `ui_form_control_t` backed by
 * `cfc_form_control_t`.
 * @param[in,out] arena Owning `struct ui_arena *`.
 * @param[in] cfc_init Initial `cfc_signal_payload_u`.
 * @param[in] cfc_type Underlying `cfc_signal_type_e`.
 * @param[in] ui_type Public `enum ui_signal_type`.
 * @param[in] is_string_type Non-zero when created via
 * `ui_form_control_create_string`.
 * @param[in] equality_fn Optional custom equality callback.
 * @param[in] destructor_fn Optional custom destructor callback.
 * @param[in] mode Signal threading mode.
 * @param[out] out_control Output receiving created `ui_form_control_t *`.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_form_control_create_internal(
    struct ui_arena *arena, cfc_signal_payload_u cfc_init,
    cfc_signal_type_e cfc_type, enum ui_signal_type ui_type,
    ui_bool_t is_string_type, ui_equality_fn equality_fn,
    ui_destructor_fn destructor_fn, enum ui_signal_mode mode,
    ui_form_control_t **out_control) {
  ui_form_control_t *ctrl = NULL;
  cfc_signal_graph_t *graph = NULL;
  cfc_form_control_config_t cfg;
  cfc_signal_t *cfc_sig = NULL;
  union ui_signal_payload null_payload;
  ui_form_control_t *prev_fc = NULL;
  int active_pushed = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!arena || !out_control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_control = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_form_control), 8, (void **)&ctrl);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  memset(ctrl, 0, sizeof(*ctrl));
  ctrl->arena = arena;
  ctrl->value_type = ui_type;
  ctrl->is_string_type = is_string_type;
  ctrl->equality_fn = equality_fn;
  ctrl->destructor_fn = destructor_fn;

  memset(&cfg, 0, sizeof(cfg));
  cfg.allocator = &g_ui_cfc_allocator;
  cfg.signal_graph = graph;
  cfg.equality_fn = (equality_fn != NULL) ? ui_fc_equality_bridge : NULL;
  cfg.destructor_fn = (destructor_fn != NULL) ? ui_fc_destructor_bridge : NULL;

  prev_fc = g_active_ui_fc;
  g_active_ui_fc = ctrl;
  active_pushed = 1;
  rc = ui_fc_check_cfc(
      cfc_form_control_create(cfc_init, cfc_type, &cfg, &ctrl->cfc_ctrl));
  if (rc != UI_ERROR_NONE) {
    ctrl = NULL;
    goto cleanup;
  }
  g_active_ui_fc = prev_fc;
  active_pushed = 0;

  ui_fc_get_val_sig_destroy(ctrl->cfc_ctrl, &cfc_sig);
  rc =
      ui_signal_wrap_borrowed_cfc(arena, cfc_sig, ui_type, &ctrl->value_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  ui_fc_get_status_sig_destroy(ctrl->cfc_ctrl, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_INT32,
                                   &ctrl->status_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  ui_fc_get_touched_sig_destroy(ctrl->cfc_ctrl, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_BOOL,
                                   &ctrl->touched_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  ui_fc_get_dirty_sig_destroy(ctrl->cfc_ctrl, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_BOOL,
                                   &ctrl->dirty_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  memset(&null_payload, 0, sizeof(null_payload));
  null_payload.ptr_val = NULL;
  rc = ui_signal_create(arena, null_payload, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                        mode, &ctrl->errors_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_error_map_cfc(
      cfc_effect_create_in_graph(graph, ui_fc_error_sync_effect_cb, NULL, ctrl,
                                 NULL, NULL, &ctrl->err_sync_eff));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_arena_register_cleanup(arena, ui_form_control_teardown_destroy, ctrl);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_control = ctrl;
  ctrl = NULL;

cleanup:
  if (active_pushed) {
    g_active_ui_fc = prev_fc;
  }
  if (ctrl != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_form_control_teardown_destroy(ctrl));
  }
  return rc;
}

/**
 * @brief Creates a typed `ui_form_control_t` in `arena`.
 * @param[in,out] arena Owning memory arena.
 * @param[in] initial_value Initial value payload.
 * @param[in] type Signal payload type.
 * @param[in] equality_fn Optional equality comparator.
 * @param[in] destructor_fn Optional payload destructor.
 * @param[in] mode Signal synchronization mode.
 * @param[out] out_control Receives created form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_create(struct ui_arena *arena,
                                  union ui_signal_payload initial_value,
                                  enum ui_signal_type type,
                                  ui_equality_fn equality_fn,
                                  ui_destructor_fn destructor_fn,
                                  enum ui_signal_mode mode,
                                  ui_form_control_t **out_control) {
  cfc_signal_payload_u cfc_init;

  ui_fc_payload_to_cfc_destroy(type, UI_FALSE, initial_value, &cfc_init);
  return ui_form_control_create_internal(
      arena, cfc_init, ui_signal_type_to_cfc(type), type, UI_FALSE, equality_fn,
      destructor_fn, mode, out_control);
}

/**
 * @brief Creates a string-backed `ui_form_control_t` in `arena`.
 * @param[in,out] arena Owning memory arena.
 * @param[in] initial_str Optional initial UTF-8 string.
 * @param[in] mode Signal synchronization mode.
 * @param[out] out_control Receives created form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_create_string(struct ui_arena *arena,
                                         const char *initial_str,
                                         enum ui_signal_mode mode,
                                         ui_form_control_t **out_control) {
  cfc_signal_payload_u cfc_init;

  memset(&cfc_init, 0, sizeof(cfc_init));
  cfc_init.str_val =
      (initial_str != NULL) ? (char *)(size_t)initial_str : (char *)(size_t) "";
  return ui_form_control_create_internal(
      arena, cfc_init, CFC_SIGNAL_TYPE_STRING, UI_SIGNAL_TYPE_POINTER, UI_TRUE,
      NULL, NULL, mode, out_control);
}

/**
 * @brief Sets a new value on `control` and triggers validation/CVA sync.
 * @param[in,out] control Target form control.
 * @param[in] new_value New value payload.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_set_value(ui_form_control_t *control,
                                     union ui_signal_payload new_value) {
  cfc_signal_payload_u cfc_val;
  ui_form_control_t *prev_fc = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!control || !control->cfc_ctrl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ui_fc_payload_to_cfc_destroy(control->value_type, control->is_string_type,
                               new_value, &cfc_val);
  prev_fc = g_active_ui_fc;
  g_active_ui_fc = control;
  rc = ui_fc_check_cfc(cfc_form_control_set_value(control->cfc_ctrl, cfc_val));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  g_active_ui_fc = prev_fc;
  return rc;
}

/**
 * @brief Patches a new value onto `control`.
 * @param[in,out] control Target form control.
 * @param[in] new_value New value payload.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_patch_value(ui_form_control_t *control,
                                       union ui_signal_payload new_value) {
  return ui_form_control_set_value(control, new_value);
}

/**
 * @brief Resets `control` to its initial value and clears dirty/touched flags.
 * @param[in,out] control Target form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_reset(ui_form_control_t *control) {
  ui_form_control_t *prev_fc = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!control || !control->cfc_ctrl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  prev_fc = g_active_ui_fc;
  g_active_ui_fc = control;
  rc = ui_fc_check_cfc(cfc_form_control_reset(control->cfc_ctrl));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  g_active_ui_fc = prev_fc;
  return rc;
}

/**
 * @brief Marks `control` as touched.
 * @param[in,out] control Target form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_mark_as_touched(ui_form_control_t *control) {
  return ui_error_map_cfc(
      cfc_form_control_mark_as_touched(control ? control->cfc_ctrl : NULL));
}

/**
 * @brief Marks `control` as pristine (not dirty).
 * @param[in,out] control Target form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_mark_as_pristine(ui_form_control_t *control) {
  return ui_error_map_cfc(
      cfc_form_control_mark_as_pristine(control ? control->cfc_ctrl : NULL));
}

/**
 * @brief Disables `control` and notifies any bound CVA widget.
 * @param[in,out] control Target form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_disable(ui_form_control_t *control) {
  return ui_reactive_consume_cfc_error(
      cfc_form_control_disable(control ? control->cfc_ctrl : NULL));
}

/**
 * @brief Re-enables `control` and notifies any bound CVA widget.
 * @param[in,out] control Target form control.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_enable(ui_form_control_t *control) {
  return ui_reactive_consume_cfc_error(
      cfc_form_control_enable(control ? control->cfc_ctrl : NULL));
}

/**
 * @brief Retrieves the reactive value signal of `control`.
 * @param[in] control Target form control.
 * @param[out] out_signal Receives value signal pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t ui_form_control_get_value_signal(ui_form_control_t *control,
                                            ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->value_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the reactive validation status signal of `control`.
 * @param[in] control Target form control.
 * @param[out] out_signal Receives status signal pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t ui_form_control_get_status_signal(ui_form_control_t *control,
                                             ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->status_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the reactive touched boolean signal of `control`.
 * @param[in] control Target form control.
 * @param[out] out_signal Receives touched signal pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t ui_form_control_get_touched_signal(ui_form_control_t *control,
                                              ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->touched_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the reactive dirty boolean signal of `control`.
 * @param[in] control Target form control.
 * @param[out] out_signal Receives dirty signal pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t ui_form_control_get_dirty_signal(ui_form_control_t *control,
                                            ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->dirty_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the reactive error-message pointer signal of `control`.
 * @param[in] control Target form control.
 * @param[out] out_signal Receives errors signal pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t ui_form_control_get_errors_signal(ui_form_control_t *control,
                                             ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->errors_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Explicitly sets or clears (`NULL`) a custom error message on
 * `control`.
 * @param[in,out] control Target form control.
 * @param[in] error_msg Error message string or `NULL` to clear.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_set_error(ui_form_control_t *control,
                                     const char *error_msg) {
  return ui_error_map_cfc(cfc_form_control_set_error(
      control ? control->cfc_ctrl : NULL, error_msg));
}

/**
 * @brief Queries the current validation error message on `control`.
 * @param[in] control Target form control.
 * @param[out] out_error_msg Receives current error string.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_get_error(const ui_form_control_t *control,
                                     const char **out_error_msg) {
  return ui_error_map_cfc(cfc_form_control_get_error(
      control ? control->cfc_ctrl : NULL, out_error_msg));
}

/**
 * @brief Explicitly destroys `control` (idempotent with arena cleanup).
 * @param[in,out] control Form control to destroy.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_destroy(ui_form_control_t *control) {
  if (!control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_form_control_teardown_destroy(control);
}

/**
 * @brief Appends a synchronous `ui_validator_fn` to `control`.
 * @param[in,out] control Target form control.
 * @param[in] validator Synchronous validator callback.
 * @param[in] user_data Opaque user context.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_add_validator(ui_form_control_t *control,
                                         ui_validator_fn validator,
                                         void *user_data) {
  struct ui_fc_sync_validator_adapter *adapter = NULL;
  ui_error_t alloc_rc;

  if (!control || !control->cfc_ctrl || !validator) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  alloc_rc =
      ui_arena_alloc(control->arena, sizeof(*adapter), 8, (void **)&adapter);
  if (alloc_rc != UI_ERROR_NONE) {
    return alloc_rc;
  }
  adapter->control = control;
  adapter->fn = validator;
  adapter->user_data = user_data;

  return ui_error_map_cfc(cfc_form_control_add_validator(
      control->cfc_ctrl, ui_fc_sync_validator_bridge, adapter));
}

/**
 * @brief Appends a native `cfc_validator_fn` to `control`.
 * @param[in,out] control Target form control.
 * @param[in] validator_fn Native `cfc` validator callback.
 * @param[in] userdata Opaque user context.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_add_cfc_validator(ui_form_control_t *control,
                                             cfc_validator_fn validator_fn,
                                             void *userdata) {
  return ui_error_map_cfc(cfc_form_control_add_validator(
      control ? control->cfc_ctrl : NULL, validator_fn, userdata));
}

/**
 * @brief Evaluates all synchronous (and triggers asynchronous) validators on
 * `control`.
 * @param[in,out] control Target form control.
 * @param[out] out_status Optional pointer receiving updated status.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_validate(ui_form_control_t *control,
                                    enum ui_form_status *out_status) {
  cfc_form_status_e cfc_st = CFC_FORM_VALID;
  cfc_error_e cfc_rc;

  cfc_rc =
      cfc_form_control_validate(control ? control->cfc_ctrl : NULL, &cfc_st);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  if (out_status) {
    *out_status = (enum ui_form_status)cfc_st;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the underlying `cfc_form_control_t *` handle.
 * @param[in] control Target form control.
 * @param[out] out_cfc Receives underlying `cfc_form_control_t *`.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t ui_form_control_get_cfc(const ui_form_control_t *control,
                                   cfc_form_control_t **out_cfc) {
  if (!control || !control->cfc_ctrl || !out_cfc) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc = control->cfc_ctrl;
  return UI_ERROR_NONE;
}

/**
 * @brief Internal query returning whether `control` stores
 * `CFC_SIGNAL_TYPE_STRING`.
 * @param[in] control Target form control.
 * @param[out] out_is_string Receives `UI_TRUE` for string controls.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t _ui_form_control_is_string(const ui_form_control_t *control,
                                      ui_bool_t *out_is_string) {
  if (!control || !out_is_string) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_is_string = control->is_string_type;
  return UI_ERROR_NONE;
}

/**
 * @brief Internal helper linking `ctrl` to a parent group or array.
 * @param[in,out] ctrl Target form control.
 * @param[in,out] parent_group Optional owning form group.
 * @param[in] parent_key Optional field key in `parent_group`.
 * @param[in,out] parent_array Optional owning form array.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t _ui_form_control_set_parent(ui_form_control_t *ctrl,
                                       ui_form_group_t *parent_group,
                                       const char *parent_key,
                                       ui_form_array_t *parent_array) {
  char *new_key = NULL;

  if (!ctrl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (parent_key != NULL) {
    new_key = C_MULTIPLATFORM_STRDUP(parent_key);
    if (!new_key) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }
  if (ctrl->parent_key != NULL) {
    C_MULTIPLATFORM_FREE(ctrl->parent_key);
  }
  ctrl->parent_key = new_key;
  ctrl->parent_group = parent_group;
  ctrl->parent_array = parent_array;
  return UI_ERROR_NONE;
}
