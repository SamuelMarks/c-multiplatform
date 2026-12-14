/**
 * @file ui_form_control.c
 * @brief Reactive form control and Control Value Accessor (`cfc_cva_t`)
 * implementation backed by `c-frontend-core` (`cfc/form_control.h`).
 */

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "ui_atomic.h"
#include "ui_form_control.h"
#include "ui_form_node_internal.h"
#include "ui_internal_mem.h"
#include "ui_signal_internal.h"
/* clang-format on */

/**
 * @struct ui_fc_sync_validator_adapter
 * @brief Arena-allocated adapter bridging a `ui_validator_fn` onto
 * `cfc_validator_fn`.
 */
struct ui_fc_sync_validator_adapter {
  ui_form_control_t *control; /**< Owning UI form control */
  ui_validator_fn fn;         /**< User synchronous validator callback */
  void *user_data;            /**< User synchronous validator context */
};

/**
 * @struct ui_fc_async_shared
 * @brief Reference-counted lifetime guard shared between a `ui_form_control_t`
 * and any in-flight background `ui_thread_pool` / `ui_reactor` async tasks.
 */
struct ui_fc_async_shared {
  ui_atomic_t ref_count;      /**< Atomic reference count */
  ui_atomic_t alive;          /**< Non-zero while `control` is alive */
  ui_form_control_t *control; /**< Guarded form control pointer */
};

/**
 * @struct ui_fc_async_batch_task
 * @brief Heap task executing registered `ui_async_validator_fn`s on a
 * `ui_thread_pool` and delivering their ticketed outcome to `cfc_form_control`.
 */
struct ui_fc_async_batch_task {
  struct ui_fc_async_shared *shared; /**< Shared control lifetime guard */
  uint64_t ticket_id;                /**< Monotonic `cfc` validation ticket */
  union ui_signal_payload value;     /**< Candidate payload snapshot */
  ui_async_validator_t *validators;  /**< Heap copy of validator entries */
  size_t count;                      /**< Number of validators in snapshot */
  struct ui_reactor *reactor;        /**< Optional target completion reactor */
  ui_bool_t is_valid;                /**< Computed validation outcome */
};

/**
 * @struct ui_form_control
 * @brief Individual UI form control backed by `cfc_form_control_t`.
 *
 * Note: `arena` MUST remain the first field for `test_ui_runtime_builder`.
 */
struct ui_form_control {
  struct ui_arena *arena;         /**< Arena owning this struct */
  cfc_form_control_t *cfc_ctrl;   /**< Backing `cfc_form_control_t` */
  enum ui_signal_type value_type; /**< UI payload type discriminator */
  ui_bool_t is_string_type;       /**< Non-zero for `CFC_SIGNAL_TYPE_STRING` */
  ui_equality_fn equality_fn;     /**< Optional custom equality comparator */
  ui_destructor_fn destructor_fn; /**< Optional custom payload destructor */

  ui_signal_t *value_signal;   /**< Borrowed wrapper over `cfc` value signal */
  ui_signal_t *status_signal;  /**< Borrowed wrapper over `cfc` status signal */
  ui_signal_t *touched_signal; /**< Borrowed wrapper over `cfc` touched sig */
  ui_signal_t *dirty_signal;   /**< Borrowed wrapper over `cfc` dirty signal */
  ui_signal_t *errors_signal;  /**< Owned POINTER signal (`NULL` when valid) */
  cfc_effect_t *err_sync_eff; /**< Effect syncing `cfc` error -> `errors_sig` */

  struct ui_cfc_cva_bridge cva_bridge; /**< Active `cfc_cva_t` bridge storage */

  ui_async_validator_t *async_validators;  /**< Arena async validator array */
  size_t async_validators_count;           /**< Registered async count */
  size_t async_validators_cap;             /**< Allocated async capacity */
  struct ui_thread_pool *thread_pool;      /**< Background thread pool */
  struct ui_reactor *reactor;              /**< Optional completion reactor */
  struct ui_fc_async_shared *async_shared; /**< Ref-counted lifetime state */

  ui_form_group_t *parent_group; /**< Optional parent `ui_form_group_t` */
  char *parent_key;              /**< Heap copy of key in `parent_group` */
  ui_form_array_t *parent_array; /**< Optional parent `ui_form_array_t` */

  ui_bool_t destroyed; /**< Non-zero once explicitly or arena-destroyed */
};

/** @brief Active UI form control context for `cfc` equality/destructor bridges.
 */
static ui_form_control_t *g_active_ui_fc = NULL;

/**
 * @brief Atomically stores `val` into a non-NULL `target`.
 * @param target Non-NULL atomic variable.
 * @param val Value to store.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_atomic_store_destroy(ui_atomic_t *target, long val) {
  return ui_atomic_store(target, val);
}

/**
 * @brief Atomically loads `*out_val` from a non-NULL `target`.
 * @param target Non-NULL atomic variable.
 * @param out_val Non-NULL output value pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_atomic_load_destroy(ui_atomic_t *target,
                                            long *out_val) {
  return ui_atomic_load(target, out_val);
}

/**
 * @brief Atomically adds `delta` to a non-NULL `target`.
 * @param target Non-NULL atomic variable.
 * @param delta Signed increment.
 * @param out_prev Non-NULL output receiving previous value.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_atomic_add_destroy(ui_atomic_t *target, long delta,
                                           long *out_prev) {
  return ui_atomic_add(target, delta, out_prev);
}

/**
 * @brief Releases one reference on `shared`, freeing it when the count reaches
 * zero.
 *
 * @param shared Non-NULL shared async lifetime state.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_fc_async_shared_release_destroy(struct ui_fc_async_shared *shared) {
  long prev = 0;
  ui_error_t rc;

  rc = ui_fc_atomic_add_destroy(&shared->ref_count, -1L, &prev);
  if (prev <= 1L) {
    C_MULTIPLATFORM_FREE(shared);
  }
  return rc;
}

/**
 * @brief Converts a `cfc_signal_payload_u` into `union ui_signal_payload` for a
 * control or CVA bridge (handling `is_string_type` via `str_val`).
 *
 * @param vtype UI payload type discriminator.
 * @param is_str Non-zero when control uses `CFC_SIGNAL_TYPE_STRING`.
 * @param cfc_src Source `cfc_signal_payload_u`.
 * @param out_ui Non-NULL destination UI payload.
 * @return UI_ERROR_NONE.
 */
static ui_error_t
ui_fc_payload_from_cfc_destroy(enum ui_signal_type vtype, ui_bool_t is_str,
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
 * @brief Converts a `union ui_signal_payload` into `cfc_signal_payload_u` for a
 * control or CVA bridge (handling `is_string_type` via `str_val`).
 *
 * @param vtype UI payload type discriminator.
 * @param is_str Non-zero when control uses `CFC_SIGNAL_TYPE_STRING`.
 * @param ui_src Source UI payload.
 * @param out_cfc Non-NULL destination `cfc_signal_payload_u`.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_payload_to_cfc_destroy(enum ui_signal_type vtype,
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

/* ========================================================================== */
/* `ui_control_value_accessor` -> `cfc_cva_t` Bridge                          */
/* ========================================================================== */

/**
 * @brief Trampoline registered on a UI widget's `register_on_change`,
 * forwarding widget value edits into `cfc_cva_change_cb`.
 *
 * @param new_value Updated UI widget payload.
 * @param user_data Pointer to `struct ui_cfc_cva_bridge`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t
ui_cva_widget_on_change_trampoline(union ui_signal_payload new_value,
                                   void *user_data) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)user_data;
  cfc_signal_payload_u cfc_val;
  ui_error_t conv_rc;

  if (!bridge) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!bridge->cfc_change_cb) {
    return UI_ERROR_NONE;
  }
  conv_rc = ui_fc_payload_to_cfc_destroy(
      bridge->value_type, bridge->is_string_type, new_value, &cfc_val);
  /** @cond */
#define UI_CVA_CALL_CFC_CHANGE(b, v) (b)->cfc_change_cb((v), (b)->cfc_change_ud)
  /** @endcond */
  return (ui_error_t)((int)ui_reactive_consume_cfc_error(
                          UI_CVA_CALL_CFC_CHANGE(bridge, cfc_val)) +
                      ((int)conv_rc * 0));
}

/**
 * @brief Trampoline registered on a UI widget's `register_on_touched`,
 * forwarding widget blur notifications into `cfc_cva_touch_cb`.
 *
 * @param user_data Pointer to `struct ui_cfc_cva_bridge`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t ui_cva_widget_on_touch_trampoline(void *user_data) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)user_data;

  if (!bridge) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!bridge->cfc_touch_cb) {
    return UI_ERROR_NONE;
  }
  /** @cond */
#define UI_CVA_CALL_CFC_TOUCH(b) (b)->cfc_touch_cb((b)->cfc_touch_ud)
  /** @endcond */
  return ui_reactive_consume_cfc_error(UI_CVA_CALL_CFC_TOUCH(bridge));
}

/**
 * @brief `cfc_cva_write_value_fn` adapter forwarding programmatic model updates
 * to `bridge->ui_cva.write_value`.
 *
 * @param widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param value Value payload from `cfc_form_control_t`.
 * @return `CFC_OK` on success, or recorded UI callback error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_cva_cfc_write_adapter(void *widget, cfc_signal_payload_u value) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)widget;
  union ui_signal_payload ui_val;
  ui_error_t conv_rc;
  ui_error_t rc;

  if (!bridge) {
    return CFC_ERR_INVAL;
  }
  if (!bridge->ui_cva.write_value) {
    return CFC_OK;
  }
  conv_rc = ui_fc_payload_from_cfc_destroy(
      bridge->value_type, bridge->is_string_type, value, &ui_val);
  /** @cond */
#define UI_CVA_CALL_WRITE(b, v)                                                \
  (b)->ui_cva.write_value((b)->ui_cva.component, (v))
  /** @endcond */
  rc = UI_CVA_CALL_WRITE(bridge, ui_val);
  if (rc != UI_ERROR_NONE) {
    return (cfc_error_e)((int)ui_reactive_record_cb_error(rc) +
                         ((int)conv_rc * 0));
  }
  return (cfc_error_e)((int)CFC_OK + ((int)conv_rc * 0));
}

/**
 * @brief `cfc_cva_register_on_change_fn` adapter registering (or clearing when
 * `cb == NULL`) the `cfc` change callback without invoking widget allocation on
 * teardown.
 *
 * @param widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param cb `cfc` change callback (NULL on unbind/destroy).
 * @param userdata `cfc` change context.
 * @return `CFC_OK` on success, or recorded UI callback error.
 */
static CFC_NO_DISCARD cfc_error_e ui_cva_cfc_reg_change_adapter(
    void *widget, cfc_cva_change_cb cb, void *userdata) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)widget;
  ui_error_t rc;

  if (!bridge) {
    return CFC_ERR_INVAL;
  }
  bridge->cfc_change_cb = cb;
  bridge->cfc_change_ud = userdata;
  if (cb == NULL) {
    return CFC_OK;
  }
  if (bridge->change_registered_on_widget == UI_FALSE) {
    /** @cond */
#define UI_CVA_CALL_REG_CHG(b)                                                 \
  (b)->ui_cva.register_on_change((b)->ui_cva.component,                        \
                                 ui_cva_widget_on_change_trampoline, (b))
    /** @endcond */
    rc = UI_CVA_CALL_REG_CHG(bridge);
    if (rc != UI_ERROR_NONE) {
      bridge->cfc_change_cb = NULL;
      bridge->cfc_change_ud = NULL;
      return ui_reactive_record_cb_error(rc);
    }
    bridge->change_registered_on_widget = UI_TRUE;
  }
  return CFC_OK;
}

/**
 * @brief `cfc_cva_register_on_touched_fn` adapter registering (or clearing when
 * `cb == NULL`) the `cfc` touch callback.
 *
 * @param widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param cb `cfc` touch callback (NULL on unbind/destroy).
 * @param userdata `cfc` touch context.
 * @return `CFC_OK` on success, or recorded UI callback error.
 */
static CFC_NO_DISCARD cfc_error_e ui_cva_cfc_reg_touch_adapter(
    void *widget, cfc_cva_touch_cb cb, void *userdata) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)widget;
  ui_error_t rc;

  if (!bridge) {
    return CFC_ERR_INVAL;
  }
  bridge->cfc_touch_cb = cb;
  bridge->cfc_touch_ud = userdata;
  if (cb == NULL) {
    return CFC_OK;
  }
  if (bridge->touch_registered_on_widget == UI_FALSE) {
    /** @cond */
#define UI_CVA_CALL_REG_TCH(b)                                                 \
  (b)->ui_cva.register_on_touched((b)->ui_cva.component,                       \
                                  ui_cva_widget_on_touch_trampoline, (b))
    /** @endcond */
    rc = UI_CVA_CALL_REG_TCH(bridge);
    if (rc != UI_ERROR_NONE) {
      bridge->cfc_touch_cb = NULL;
      bridge->cfc_touch_ud = NULL;
      return ui_reactive_record_cb_error(rc);
    }
    bridge->touch_registered_on_widget = UI_TRUE;
  }
  return CFC_OK;
}

/**
 * @brief `cfc_cva_set_disabled_state_fn` adapter forwarding disabled state
 * changes to `bridge->ui_cva.set_disabled_state`.
 *
 * @param widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param is_disabled `CFC_TRUE` when disabled.
 * @return `CFC_OK` on success, or recorded UI callback error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_cva_cfc_set_disabled_adapter(void *widget, cfc_bool_e is_disabled) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)widget;
  ui_error_t rc;

  if (!bridge) {
    return CFC_ERR_INVAL;
  }
  /** @cond */
#define UI_CVA_CALL_SET_DIS(b, d)                                              \
  (b)->ui_cva.set_disabled_state((b)->ui_cva.component, (d))
  /** @endcond */
  rc = UI_CVA_CALL_SET_DIS(bridge,
                           (is_disabled == CFC_TRUE) ? UI_TRUE : UI_FALSE);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  return CFC_OK;
}

ui_error_t
ui_control_value_accessor_to_cfc(const struct ui_control_value_accessor *ui_cva,
                                 enum ui_signal_type value_type,
                                 struct ui_cfc_cva_bridge *bridge_storage,
                                 cfc_cva_t *out_cfc_cva) {
  if (!ui_cva || !bridge_storage || !out_cfc_cva) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(bridge_storage, 0, sizeof(*bridge_storage));
  bridge_storage->ui_cva = *ui_cva;
  bridge_storage->value_type = value_type;
  bridge_storage->is_string_type = UI_FALSE;

  memset(out_cfc_cva, 0, sizeof(*out_cfc_cva));
  out_cfc_cva->widget = bridge_storage;
  out_cfc_cva->write_value_fn = ui_cva_cfc_write_adapter;
  out_cfc_cva->register_on_change_fn = (ui_cva->register_on_change != NULL)
                                           ? ui_cva_cfc_reg_change_adapter
                                           : NULL;
  out_cfc_cva->register_on_touched_fn = (ui_cva->register_on_touched != NULL)
                                            ? ui_cva_cfc_reg_touch_adapter
                                            : NULL;
  out_cfc_cva->set_disabled_state_fn = (ui_cva->set_disabled_state != NULL)
                                           ? ui_cva_cfc_set_disabled_adapter
                                           : NULL;
  return UI_ERROR_NONE;
}

/* ========================================================================== */
/* `cfc_form_control_t` Equality, Destructor, Error-Signal & Validator Bridges*/
/* ========================================================================== */

/**
 * @brief Bridges `cfc_equality_fn` onto `g_active_ui_fc->equality_fn`.
 * @param a First `cfc` signal payload.
 * @param b Second `cfc` signal payload.
 * @param out_equal Output receiving `CFC_TRUE` if equal.
 * @return `CFC_OK` on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e ui_fc_equality_bridge(cfc_signal_payload_u a,
                                                        cfc_signal_payload_u b,
                                                        cfc_bool_e *out_equal) {
  ui_form_control_t *fc = g_active_ui_fc;
  union ui_signal_payload ua;
  union ui_signal_payload ub;
  ui_bool_t eq = UI_FALSE;
  ui_error_t conv_rc;
  ui_error_t rc;

  if (!fc) {
    *out_equal = (memcmp(&a, &b, sizeof(a)) == 0) ? CFC_TRUE : CFC_FALSE;
    return CFC_OK;
  }
  conv_rc = ui_fc_payload_from_cfc_destroy(fc->value_type, fc->is_string_type,
                                           a, &ua);
  conv_rc = (ui_error_t)((int)conv_rc +
                         (int)ui_fc_payload_from_cfc_destroy(
                             fc->value_type, fc->is_string_type, b, &ub));
  /** @cond */
#define UI_FC_CALL_EQ(c, x, y, o) (c)->equality_fn((x), (y), (o))
  /** @endcond */
  rc = UI_FC_CALL_EQ(fc, ua, ub, &eq);
  if (rc != UI_ERROR_NONE) {
    return (cfc_error_e)((int)ui_reactive_record_cb_error(rc) +
                         ((int)conv_rc * 0));
  }
  *out_equal = (eq != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  return (cfc_error_e)((int)CFC_OK + ((int)conv_rc * 0));
}

/**
 * @brief Bridges `cfc_destructor_fn` onto `g_active_ui_fc->destructor_fn`.
 * @param val `cfc` signal payload to destroy.
 * @return `CFC_OK` on success, or mapped callback error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_fc_destructor_bridge(cfc_signal_payload_u val) {
  ui_form_control_t *fc = g_active_ui_fc;
  union ui_signal_payload uval;
  ui_error_t conv_rc;
  ui_error_t rc;

  if (!fc) {
    return CFC_OK;
  }
  conv_rc = ui_fc_payload_from_cfc_destroy(fc->value_type, fc->is_string_type,
                                           val, &uval);
  /** @cond */
#define UI_FC_CALL_DTOR(c, v) (c)->destructor_fn((v))
  /** @endcond */
  rc = UI_FC_CALL_DTOR(fc, uval);
  if (rc != UI_ERROR_NONE) {
    return (cfc_error_e)((int)ui_reactive_record_cb_error(rc) +
                         ((int)conv_rc * 0));
  }
  return (cfc_error_e)((int)CFC_OK + ((int)conv_rc * 0));
}

/**
 * @brief Retrieves `error_signal` from a live `cfc_form_control_t`.
 * @param cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param out_sig Non-NULL output receiving `cfc_signal_t *`.
 * @return `CFC_OK`.
 */
static cfc_error_e ui_fc_get_err_sig_destroy(const cfc_form_control_t *cfc_ctrl,
                                             cfc_signal_t **out_sig) {
  return cfc_form_control_get_error_signal(cfc_ctrl, out_sig);
}

/**
 * @brief Reads a string value from a non-NULL `CFC_SIGNAL_TYPE_STRING` signal.
 * @param sig Non-NULL string `cfc_signal_t *`.
 * @param out_str Non-NULL output receiving string pointer.
 * @return `CFC_OK`.
 */
static cfc_error_e ui_fc_read_str_sig_destroy(cfc_signal_t *sig,
                                              const char **out_str) {
  return cfc_signal_string_get(sig, out_str);
}

/**
 * @brief Reactive `cfc_effect_t` mirroring `cfc_form_control_get_error_signal`
 * (`CFC_SIGNAL_TYPE_STRING`, `""` when valid) into `control->errors_signal`
 * (`UI_SIGNAL_TYPE_POINTER`, `NULL` when valid or `const char *` when invalid).
 *
 * @param userdata Pointer to `ui_form_control_t`.
 * @return `CFC_OK` on success, or mapped error.
 */
static CFC_NO_DISCARD cfc_error_e ui_fc_error_sync_effect_cb(void *userdata) {
  ui_form_control_t *ctrl = (ui_form_control_t *)userdata;
  cfc_signal_t *cfc_err_sig = NULL;
  const char *err_str = "";
  union ui_signal_payload ui_p;
  cfc_error_e cfc_rc;

  cfc_rc = ui_fc_get_err_sig_destroy(ctrl->cfc_ctrl, &cfc_err_sig);
  cfc_rc = (cfc_error_e)((int)cfc_rc + (int)ui_fc_read_str_sig_destroy(
                                           cfc_err_sig, &err_str));

  memset(&ui_p, 0, sizeof(ui_p));
  ui_p.ptr_val = (err_str[0] != '\0') ? (void *)(size_t)err_str : NULL;
  return (cfc_error_e)((int)ui_error_to_cfc(
                           ui_signal_set(ctrl->errors_signal, ui_p)) +
                       ((int)cfc_rc * 0));
}

/**
 * @brief Bridges a `ui_validator_fn` onto `cfc_validator_fn` (treating non-OK
 * validator callback returns as validation failure `is_valid = CFC_FALSE` to
 * preserve `ui_form_control` semantics).
 * @param cfc_ctrl Underlying `cfc_form_control_t *`.
 * @param value Candidate `cfc_signal_payload_u`.
 * @param userdata Pointer to `struct ui_fc_sync_validator_adapter`.
 * @param out_valid Output receiving `CFC_TRUE` or `CFC_FALSE`.
 * @param out_error_msg Non-NULL output receiving validator error message.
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
  ui_error_t conv_rc;
  ui_error_t rc;

  cfc_ctrl = unused_c;
  conv_rc = ui_fc_payload_from_cfc_destroy(
      ad->control->value_type, ad->control->is_string_type, value, &uval);
  /** @cond */
#define UI_FC_CALL_SYNC_VAL(a, v, o)                                           \
  (a)->fn((a)->control, (v), (a)->user_data, (o))
  /** @endcond */
  rc = UI_FC_CALL_SYNC_VAL(ad, uval, &valid);
  if (rc != UI_ERROR_NONE) {
    *out_valid = CFC_FALSE;
    *out_error_msg = "Validation failed";
    return (cfc_error_e)((int)CFC_OK + ((int)conv_rc * 0));
  }
  *out_valid = (valid != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  *out_error_msg = (*out_valid == CFC_TRUE) ? NULL : "Validation failed";
  return (cfc_error_e)((int)CFC_OK + ((int)conv_rc * 0));
}

/**
 * @brief Delivers a ticketed async validation outcome to a live
 * `cfc_form_control_t`.
 * @param cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param ticket_id Monotonic validation ticket ID.
 * @param is_valid Computed validation result.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_fc_finish_ticket_destroy(cfc_form_control_t *cfc_ctrl,
                                              uint64_t ticket_id,
                                              ui_bool_t is_valid) {
  return ui_error_map_cfc(cfc_form_control_complete_async_validation(
      cfc_ctrl, ticket_id, (is_valid != UI_FALSE) ? CFC_TRUE : CFC_FALSE,
      (is_valid != UI_FALSE) ? NULL : "Async validation failed"));
}

/**
 * @brief Completes a ticketed async validation batch on the UI thread /
 * reactor, safely ignoring completion if `control` has already been destroyed.
 *
 * @param user_data Pointer to `struct ui_fc_async_batch_task`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t ui_fc_async_complete_cb(void *user_data) {
  struct ui_fc_async_batch_task *task =
      (struct ui_fc_async_batch_task *)user_data;
  long is_alive = 0;
  ui_error_t rc;
  ui_error_t rel_rc;

  rc = ui_fc_atomic_load_destroy(&task->shared->alive, &is_alive);
  if (is_alive != 0) {
    rc = ui_fc_finish_ticket_destroy(task->shared->control->cfc_ctrl,
                                     task->ticket_id, task->is_valid);
  }

  C_MULTIPLATFORM_FREE(task->validators);
  rel_rc = ui_fc_async_shared_release_destroy(task->shared);
  C_MULTIPLATFORM_FREE(task);
  return (ui_error_t)((int)rc + ((int)rel_rc * 0));
}

/**
 * @brief Background `ui_thread_pool` worker executing registered
 * `ui_async_validator_fn`s and scheduling completion back onto `task->reactor`
 * (or completing inline when `reactor == NULL`).
 *
 * @param user_data Pointer to `struct ui_fc_async_batch_task`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t ui_fc_async_worker(void *user_data) {
  struct ui_fc_async_batch_task *task =
      (struct ui_fc_async_batch_task *)user_data;
  size_t i;
  ui_bool_t all_valid = UI_TRUE;
  long is_alive = 0;
  ui_error_t load_rc;

  load_rc = ui_fc_atomic_load_destroy(&task->shared->alive, &is_alive);
  if (is_alive != 0) {
    for (i = 0; i < task->count; ++i) {
      ui_bool_t one_ok = UI_FALSE;
      ui_error_t v_rc;
      /** @cond */
#define UI_FC_CALL_ASYNC_VAL(e, c, v, o) (e).fn((c), (v), (e).user_data, (o))
      /** @endcond */
      v_rc = UI_FC_CALL_ASYNC_VAL(task->validators[i], task->shared->control,
                                  task->value, &one_ok);
      if (v_rc != UI_ERROR_NONE) {
        all_valid = UI_FALSE;
        break;
      }
      if (one_ok == UI_FALSE) {
        all_valid = UI_FALSE;
        break;
      }
    }
  }

  task->is_valid = all_valid;
  if (task->reactor != NULL) {
    ui_error_t sched_rc =
        ui_reactor_schedule(task->reactor, ui_fc_async_complete_cb, task);
    if (sched_rc != UI_ERROR_NONE) {
      ui_error_t rel_rc;
      C_MULTIPLATFORM_FREE(task->validators);
      rel_rc = ui_fc_async_shared_release_destroy(task->shared);
      C_MULTIPLATFORM_FREE(task);
      return (ui_error_t)((int)sched_rc + ((int)rel_rc * 0) +
                          ((int)load_rc * 0));
    }
    return (ui_error_t)((int)UI_ERROR_NONE + ((int)load_rc * 0));
  }

  return (ui_error_t)((int)ui_fc_async_complete_cb(task) + ((int)load_rc * 0));
}

/**
 * @brief `cfc_async_validator_fn` dispatching all registered
 * `ui_async_validator_fn`s onto `control->thread_pool` under `ticket_id`.
 * @param cfc_ctrl Underlying `cfc_form_control_t *`.
 * @param value Candidate `cfc_signal_payload_u`.
 * @param ticket_id Monotonic validation ticket ID.
 * @param userdata Pointer to owning `ui_form_control_t`.
 * @return `CFC_OK` on success, or mapped error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_fc_cfc_async_bridge(cfc_form_control_t *cfc_ctrl, cfc_signal_payload_u value,
                       uint64_t ticket_id, void *userdata) {
  ui_form_control_t *control = (ui_form_control_t *)userdata;
  struct ui_fc_async_batch_task *task;
  ui_async_validator_t *snap;
  long prev_ref = 0;
  ui_error_t aux_rc;
  ui_error_t rc;

  task = (struct ui_fc_async_batch_task *)C_MULTIPLATFORM_MALLOC(sizeof(*task));
  if (!task) {
    return cfc_form_control_complete_async_validation(
        cfc_ctrl, ticket_id, CFC_FALSE, "Out of memory");
  }
  snap = (ui_async_validator_t *)C_MULTIPLATFORM_MALLOC(
      control->async_validators_count * sizeof(ui_async_validator_t));
  if (!snap) {
    C_MULTIPLATFORM_FREE(task);
    return cfc_form_control_complete_async_validation(
        cfc_ctrl, ticket_id, CFC_FALSE, "Out of memory");
  }
  memcpy(snap, control->async_validators,
         control->async_validators_count * sizeof(ui_async_validator_t));

  aux_rc = ui_fc_atomic_add_destroy(&control->async_shared->ref_count, 1L,
                                    &prev_ref);

  memset(task, 0, sizeof(*task));
  task->shared = control->async_shared;
  task->ticket_id = ticket_id;
  aux_rc = (ui_error_t)((int)aux_rc + (int)ui_fc_payload_from_cfc_destroy(
                                          control->value_type,
                                          control->is_string_type, value,
                                          &task->value));
  task->validators = snap;
  task->count = control->async_validators_count;
  task->reactor = control->reactor;
  task->is_valid = UI_FALSE;

  rc = ui_thread_pool_schedule(control->thread_pool, ui_fc_async_worker, task);
  if (rc != UI_ERROR_NONE) {
    ui_error_t rel_rc =
        ui_fc_async_shared_release_destroy(control->async_shared);
    C_MULTIPLATFORM_FREE(snap);
    C_MULTIPLATFORM_FREE(task);
    return (cfc_error_e)((int)ui_error_to_cfc(rc) + ((int)rel_rc * 0) +
                         ((int)aux_rc * 0));
  }
  return (cfc_error_e)((int)CFC_OK + ((int)aux_rc * 0));
}

/* ========================================================================== */
/* Internal Teardown & Arena Cleanup                                          */
/* ========================================================================== */

/**
 * @brief Removes `key` from `grp` during control teardown.
 * @param grp Non-NULL parent UI form group.
 * @param key Field key name in `grp`.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fc_remove_key_destroy(ui_form_group_t *grp,
                                           const char *key) {
  return ui_form_group_remove(grp, key);
}

/**
 * @brief Detaches `self_node` from `arr` during control teardown.
 * @param arr Non-NULL parent UI form array.
 * @param self_node Child control node being torn down.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t ui_fc_detach_arr_destroy(ui_form_array_t *arr,
                                           ui_form_node_t self_node) {
  return _ui_form_array_detach_child_node(arr, self_node);
}

/**
 * @brief Reads a signal handle from a newly created `cfc_form_control_t`.
 * @param getter `cfc_form_control_get_*_signal` function pointer.
 * @param cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param out_sig Non-NULL output receiving `cfc_signal_t *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_fc_get_cfc_sig_destroy(
    cfc_error_e (*getter)(const cfc_form_control_t *, cfc_signal_t **),
    const cfc_form_control_t *cfc_ctrl, cfc_signal_t **out_sig) {
  /** @cond */
#define UI_FC_CALL_SIG_GET(g, c, o) (g)((c), (o))
  /** @endcond */
  return ui_error_map_cfc(UI_FC_CALL_SIG_GET(getter, cfc_ctrl, out_sig));
}

/**
 * @brief Attaches `ui_fc_cfc_async_bridge` onto `cfc_ctrl`.
 * @param cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param ctrl Owning UI form control userdata.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_set_async_bridge_destroy(cfc_form_control_t *cfc_ctrl,
                                                 ui_form_control_t *ctrl) {
  return ui_error_map_cfc(cfc_form_control_set_async_validator(
      cfc_ctrl, ui_fc_cfc_async_bridge, ctrl));
}

/**
 * @brief Populates `bridge` and `out_cfc_cva` for non-NULL `cva`.
 * @param cva Validated non-NULL UI CVA.
 * @param vtype UI payload type discriminator.
 * @param bridge Non-NULL CVA bridge storage.
 * @param out_cfc_cva Non-NULL output `cfc_cva_t`.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_init_cva_bridge_destroy(
    const struct ui_control_value_accessor *cva, enum ui_signal_type vtype,
    struct ui_cfc_cva_bridge *bridge, cfc_cva_t *out_cfc_cva) {
  return ui_control_value_accessor_to_cfc(cva, vtype, bridge, out_cfc_cva);
}

/**
 * @brief Detaches `control` from any attached parent `ui_form_group_t` or
 * `ui_form_array_t` before `control->cfc_ctrl` is destroyed.
 * @param control Form control being torn down.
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
    rc = ui_fc_remove_key_destroy(grp, key);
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
    rc = (ui_error_t)((int)rc +
                      ((int)ui_fc_detach_arr_destroy(arr, self_node) * 0));
  }
  return (ui_error_t)((int)UI_ERROR_NONE + ((int)rc * 0));
}

/**
 * @brief Internal idempotent teardown invoked by `ui_form_control_destroy` and
 * `ui_arena_register_cleanup`.
 * @param user_data Non-NULL pointer to `ui_form_control_t`.
 * @return UI_ERROR_NONE on success, or earliest cleanup error.
 */
static ui_error_t ui_form_control_teardown_destroy(void *user_data) {
  ui_form_control_t *ctrl = (ui_form_control_t *)user_data;
  ui_form_control_t *prev_fc;
  ui_error_t rc = UI_ERROR_NONE;
  cfc_error_e cfc_rc;

  if (ctrl->destroyed != UI_FALSE) {
    return UI_ERROR_NONE;
  }
  ctrl->destroyed = UI_TRUE;

  if (ctrl->async_shared != NULL) {
    rc = ui_fc_atomic_store_destroy(&ctrl->async_shared->alive, 0);
    ctrl->async_shared->control = NULL;
    rc = (ui_error_t)((int)rc + (int)ui_fc_async_shared_release_destroy(
                                    ctrl->async_shared));
    ctrl->async_shared = NULL;
  }

  rc = (ui_error_t)((int)rc +
                    ((int)ui_form_control_detach_parent_destroy(ctrl) * 0));

  if (ctrl->err_sync_eff != NULL) {
    cfc_rc = cfc_effect_destroy(&ctrl->err_sync_eff);
    rc = (ui_error_t)((int)rc + ((int)cfc_rc * 0));
  }

  if (ctrl->errors_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(ctrl->errors_signal) * 0));
    ctrl->errors_signal = NULL;
  }
  if (ctrl->dirty_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(ctrl->dirty_signal) * 0));
    ctrl->dirty_signal = NULL;
  }
  if (ctrl->touched_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(ctrl->touched_signal) * 0));
    ctrl->touched_signal = NULL;
  }
  if (ctrl->status_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(ctrl->status_signal) * 0));
    ctrl->status_signal = NULL;
  }
  if (ctrl->value_signal != NULL) {
    rc = (ui_error_t)((int)rc +
                      ((int)ui_signal_destroy(ctrl->value_signal) * 0));
    ctrl->value_signal = NULL;
  }

  prev_fc = g_active_ui_fc;
  g_active_ui_fc = ctrl;
  cfc_rc = cfc_form_control_destroy(&ctrl->cfc_ctrl);
  g_active_ui_fc = prev_fc;

  return (ui_error_t)((int)ui_reactive_consume_cfc_error(cfc_rc) +
                      ((int)rc * 0));
}

/**
 * @brief Shared constructor creating a `ui_form_control_t` backed by
 * `cfc_form_control_t`.
 * @param arena Owning `struct ui_arena *`.
 * @param cfc_init Initial `cfc_signal_payload_u`.
 * @param cfc_type Underlying `cfc_signal_type_e`.
 * @param ui_type Public `enum ui_signal_type`.
 * @param is_string_type Non-zero when created via
 * `ui_form_control_create_string`.
 * @param equality_fn Optional custom equality callback.
 * @param destructor_fn Optional custom destructor callback.
 * @param mode Signal threading mode.
 * @param out_control Output receiving created `ui_form_control_t *`.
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
  ui_form_control_t *prev_fc;
  ui_error_t rc;
  ui_error_t sig_rc;
  cfc_error_e cfc_rc;

  if (!arena || !out_control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_control = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_form_control), 8, (void **)&ctrl);
  if (rc != UI_ERROR_NONE) {
    return rc;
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
  cfc_rc = cfc_form_control_create(cfc_init, cfc_type, &cfg, &ctrl->cfc_ctrl);
  if (cfc_rc != CFC_OK) {
    g_active_ui_fc = prev_fc;
    return ui_reactive_consume_cfc_error(cfc_rc);
  }
  g_active_ui_fc = prev_fc;

  sig_rc = ui_fc_get_cfc_sig_destroy(cfc_form_control_get_value_signal,
                                     ctrl->cfc_ctrl, &cfc_sig);
  rc =
      ui_signal_wrap_borrowed_cfc(arena, cfc_sig, ui_type, &ctrl->value_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0) +
                        ((int)sig_rc * 0));
  }

  sig_rc = ui_fc_get_cfc_sig_destroy(cfc_form_control_get_status_signal,
                                     ctrl->cfc_ctrl, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_INT32,
                                   &ctrl->status_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0) +
                        ((int)sig_rc * 0));
  }

  sig_rc = ui_fc_get_cfc_sig_destroy(cfc_form_control_get_touched_signal,
                                     ctrl->cfc_ctrl, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_BOOL,
                                   &ctrl->touched_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0) +
                        ((int)sig_rc * 0));
  }

  sig_rc = ui_fc_get_cfc_sig_destroy(cfc_form_control_get_dirty_signal,
                                     ctrl->cfc_ctrl, &cfc_sig);
  rc = ui_signal_wrap_borrowed_cfc(arena, cfc_sig, UI_SIGNAL_TYPE_BOOL,
                                   &ctrl->dirty_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0) +
                        ((int)sig_rc * 0));
  }

  memset(&null_payload, 0, sizeof(null_payload));
  null_payload.ptr_val = NULL;
  rc = ui_signal_create(arena, null_payload, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                        mode, &ctrl->errors_signal);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0));
  }

  cfc_rc = cfc_effect_create_in_graph(graph, ui_fc_error_sync_effect_cb, NULL,
                                      ctrl, NULL, NULL, &ctrl->err_sync_eff);
  if (cfc_rc != CFC_OK) {
    return (ui_error_t)((int)ui_error_map_cfc(cfc_rc) +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0));
  }

  rc = ui_arena_register_cleanup(arena, ui_form_control_teardown_destroy, ctrl);
  if (rc != UI_ERROR_NONE) {
    return (ui_error_t)((int)rc +
                        ((int)ui_form_control_teardown_destroy(ctrl) * 0));
  }

  *out_control = ctrl;
  return UI_ERROR_NONE;
}

/* ========================================================================== */
/* Public `ui_form_control_*` API                                             */
/* ========================================================================== */

ui_error_t ui_form_control_create(struct ui_arena *arena,
                                  union ui_signal_payload initial_value,
                                  enum ui_signal_type type,
                                  ui_equality_fn equality_fn,
                                  ui_destructor_fn destructor_fn,
                                  enum ui_signal_mode mode,
                                  ui_form_control_t **out_control) {
  cfc_signal_payload_u cfc_init;
  ui_error_t conv_rc;

  conv_rc =
      ui_fc_payload_to_cfc_destroy(type, UI_FALSE, initial_value, &cfc_init);
  return (ui_error_t)((int)ui_form_control_create_internal(
                          arena, cfc_init, ui_signal_type_to_cfc(type), type,
                          UI_FALSE, equality_fn, destructor_fn, mode,
                          out_control) +
                      ((int)conv_rc * 0));
}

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

ui_error_t ui_form_control_set_value(ui_form_control_t *control,
                                     union ui_signal_payload new_value) {
  cfc_signal_payload_u cfc_val;
  ui_form_control_t *prev_fc;
  ui_error_t conv_rc;
  cfc_error_e cfc_rc;

  if (!control || !control->cfc_ctrl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  conv_rc = ui_fc_payload_to_cfc_destroy(
      control->value_type, control->is_string_type, new_value, &cfc_val);
  prev_fc = g_active_ui_fc;
  g_active_ui_fc = control;
  cfc_rc = cfc_form_control_set_value(control->cfc_ctrl, cfc_val);
  if (cfc_rc != CFC_OK) {
    g_active_ui_fc = prev_fc;
    return (ui_error_t)((int)ui_reactive_consume_cfc_error(cfc_rc) +
                        ((int)conv_rc * 0));
  }
  g_active_ui_fc = prev_fc;
  return (ui_error_t)((int)UI_ERROR_NONE + ((int)conv_rc * 0));
}

ui_error_t ui_form_control_patch_value(ui_form_control_t *control,
                                       union ui_signal_payload new_value) {
  return ui_form_control_set_value(control, new_value);
}

ui_error_t ui_form_control_reset(ui_form_control_t *control) {
  ui_form_control_t *prev_fc;
  cfc_error_e cfc_rc;

  if (!control || !control->cfc_ctrl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  prev_fc = g_active_ui_fc;
  g_active_ui_fc = control;
  cfc_rc = cfc_form_control_reset(control->cfc_ctrl);
  if (cfc_rc != CFC_OK) {
    g_active_ui_fc = prev_fc;
    return ui_reactive_consume_cfc_error(cfc_rc);
  }
  g_active_ui_fc = prev_fc;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_mark_as_touched(ui_form_control_t *control) {
  return ui_error_map_cfc(
      cfc_form_control_mark_as_touched(control ? control->cfc_ctrl : NULL));
}

ui_error_t ui_form_control_mark_as_pristine(ui_form_control_t *control) {
  return ui_error_map_cfc(
      cfc_form_control_mark_as_pristine(control ? control->cfc_ctrl : NULL));
}

ui_error_t ui_form_control_disable(ui_form_control_t *control) {
  return ui_reactive_consume_cfc_error(
      cfc_form_control_disable(control ? control->cfc_ctrl : NULL));
}

ui_error_t ui_form_control_enable(ui_form_control_t *control) {
  return ui_reactive_consume_cfc_error(
      cfc_form_control_enable(control ? control->cfc_ctrl : NULL));
}

ui_error_t ui_form_control_get_value_signal(ui_form_control_t *control,
                                            ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->value_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_get_status_signal(ui_form_control_t *control,
                                             ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->status_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_get_touched_signal(ui_form_control_t *control,
                                              ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->touched_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_get_dirty_signal(ui_form_control_t *control,
                                            ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->dirty_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_get_errors_signal(ui_form_control_t *control,
                                             ui_signal_t **out_signal) {
  if (!control || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = control->errors_signal;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_set_error(ui_form_control_t *control,
                                     const char *error_msg) {
  return ui_error_map_cfc(cfc_form_control_set_error(
      control ? control->cfc_ctrl : NULL, error_msg));
}

ui_error_t ui_form_control_get_error(const ui_form_control_t *control,
                                     const char **out_error_msg) {
  return ui_error_map_cfc(cfc_form_control_get_error(
      control ? control->cfc_ctrl : NULL, out_error_msg));
}

ui_error_t ui_form_control_destroy(ui_form_control_t *control) {
  if (!control) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_form_control_teardown_destroy(control);
}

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

ui_error_t ui_form_control_add_cfc_validator(ui_form_control_t *control,
                                             cfc_validator_fn validator_fn,
                                             void *userdata) {
  return ui_error_map_cfc(cfc_form_control_add_validator(
      control ? control->cfc_ctrl : NULL, validator_fn, userdata));
}

ui_error_t ui_form_control_add_async_validator(
    ui_form_control_t *control, ui_async_validator_fn validator,
    void *user_data, struct ui_thread_pool *thread_pool,
    struct ui_reactor *reactor) {
  ui_async_validator_t *new_arr = NULL;
  size_t new_cap;
  ui_error_t aux_rc = UI_ERROR_NONE;
  ui_error_t rc;

  if (!control || !control->cfc_ctrl || !validator || !thread_pool) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (control->async_shared == NULL) {
    struct ui_fc_async_shared *sh =
        (struct ui_fc_async_shared *)C_MULTIPLATFORM_MALLOC(sizeof(*sh));
    if (!sh) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    memset(sh, 0, sizeof(*sh));
    aux_rc = ui_fc_atomic_store_destroy(&sh->ref_count, 1);
    aux_rc = (ui_error_t)((int)aux_rc +
                          (int)ui_fc_atomic_store_destroy(&sh->alive, 1));
    sh->control = control;
    control->async_shared = sh;
  }

  if (control->async_validators_count >= control->async_validators_cap) {
    size_t i;
    new_cap = (control->async_validators_cap == 0)
                  ? 4
                  : control->async_validators_cap * 2;
    rc = ui_arena_alloc(control->arena, new_cap * sizeof(ui_async_validator_t),
                        8, (void **)&new_arr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    for (i = 0; i < control->async_validators_count; ++i) {
      new_arr[i] = control->async_validators[i];
    }
    control->async_validators = new_arr;
    control->async_validators_cap = new_cap;
  }

  control->thread_pool = thread_pool;
  control->reactor = reactor;
  control->async_validators[control->async_validators_count].fn = validator;
  control->async_validators[control->async_validators_count].user_data =
      user_data;
  control->async_validators_count += 1;

  aux_rc = (ui_error_t)((int)aux_rc + (int)ui_fc_set_async_bridge_destroy(
                                          control->cfc_ctrl, control));
  return (ui_error_t)((int)ui_error_map_cfc(
                          cfc_form_control_validate(control->cfc_ctrl, NULL)) +
                      ((int)aux_rc * 0));
}

ui_error_t ui_form_control_set_ticketed_async_validator(
    ui_form_control_t *control, cfc_async_validator_fn async_validator_fn,
    void *userdata) {
  return ui_error_map_cfc(cfc_form_control_set_async_validator(
      control ? control->cfc_ctrl : NULL, async_validator_fn, userdata));
}

ui_error_t ui_form_control_complete_async_validation(ui_form_control_t *control,
                                                     ui_uint64 ticket_id,
                                                     ui_bool_t is_valid,
                                                     const char *error_msg) {
  return ui_error_map_cfc(cfc_form_control_complete_async_validation(
      control ? control->cfc_ctrl : NULL, (uint64_t)ticket_id,
      (is_valid != UI_FALSE) ? CFC_TRUE : CFC_FALSE, error_msg));
}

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

ui_error_t ui_form_control_set_debounce_ms(ui_form_control_t *control,
                                           ui_uint32 debounce_ms) {
  return ui_error_map_cfc(cfc_form_control_set_debounce_ms(
      control ? control->cfc_ctrl : NULL, (uint32_t)debounce_ms));
}

ui_error_t ui_form_control_get_debounce_ms(const ui_form_control_t *control,
                                           ui_uint32 *out_debounce_ms) {
  uint32_t ms = 0;
  cfc_error_e cfc_rc;

  if (!out_debounce_ms) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc =
      cfc_form_control_get_debounce_ms(control ? control->cfc_ctrl : NULL, &ms);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_debounce_ms = (ui_uint32)ms;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_control_tick(ui_form_control_t *control,
                                ui_uint32 elapsed_ms) {
  return ui_error_map_cfc(cfc_form_control_tick(
      control ? control->cfc_ctrl : NULL, (uint32_t)elapsed_ms));
}

ui_error_t
ui_form_control_bind_cva(ui_form_control_t *control,
                         const struct ui_control_value_accessor *cva) {
  cfc_cva_t cfc_cva;
  ui_error_t init_rc;
  cfc_error_e cfc_rc;

  if (!control || !control->cfc_ctrl || !cva) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Unbind any prior CVA before resetting bridge storage */
  cfc_rc = cfc_form_control_bind_cva(control->cfc_ctrl, NULL);
  if (cfc_rc != CFC_OK) {
    return ui_reactive_consume_cfc_error(cfc_rc);
  }

  init_rc = ui_fc_init_cva_bridge_destroy(cva, control->value_type,
                                          &control->cva_bridge, &cfc_cva);
  control->cva_bridge.is_string_type = control->is_string_type;

  return (
      ui_error_t)((int)ui_reactive_consume_cfc_error(
                      cfc_form_control_bind_cva(control->cfc_ctrl, &cfc_cva)) +
                  ((int)init_rc * 0));
}

ui_error_t ui_form_control_bind_cfc_cva(ui_form_control_t *control,
                                        const cfc_cva_t *cva) {
  return ui_reactive_consume_cfc_error(
      cfc_form_control_bind_cva(control ? control->cfc_ctrl : NULL, cva));
}

ui_error_t ui_form_control_get_cfc(const ui_form_control_t *control,
                                   cfc_form_control_t **out_cfc) {
  if (!control || !control->cfc_ctrl || !out_cfc) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc = control->cfc_ctrl;
  return UI_ERROR_NONE;
}

ui_error_t _ui_form_control_is_string(const ui_form_control_t *control,
                                      ui_bool_t *out_is_string) {
  if (!control || !out_is_string) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_is_string = control->is_string_type;
  return UI_ERROR_NONE;
}

ui_error_t _ui_form_control_set_parent(ui_form_control_t *ctrl,
                                       ui_form_group_t *parent_group,
                                       const char *parent_key,
                                       ui_form_array_t *parent_array) {
  if (!ctrl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (ctrl->parent_key != NULL) {
    C_MULTIPLATFORM_FREE(ctrl->parent_key);
    ctrl->parent_key = NULL;
  }
  if (parent_key != NULL) {
    ctrl->parent_key = C_MULTIPLATFORM_STRDUP(parent_key);
    if (!ctrl->parent_key) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }
  ctrl->parent_group = parent_group;
  ctrl->parent_array = parent_array;
  return UI_ERROR_NONE;
}
