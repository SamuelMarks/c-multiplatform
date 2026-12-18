/**
 * @file ui_cva_bridge.c
 * @brief Control Value Accessor (`ui_control_value_accessor` -> `cfc_cva_t`)
 * widget adapters and form control CVA binding APIs.
 */

/* clang-format off */
#include "ui_form_control_internal.h"
/* clang-format on */

/**
 * @brief Trampoline registered on a UI widget's `register_on_change`,
 * forwarding widget value edits into `cfc_cva_change_cb`.
 *
 * @param[in] new_value Updated UI widget payload.
 * @param[in,out] user_data Pointer to `struct ui_cfc_cva_bridge`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t
ui_cva_widget_on_change_trampoline(union ui_signal_payload new_value,
                                   void *user_data) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)user_data;
  cfc_signal_payload_u cfc_val;

  if (!bridge) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!bridge->cfc_change_cb) {
    return UI_ERROR_NONE;
  }
  ui_fc_payload_to_cfc_destroy(bridge->value_type, bridge->is_string_type,
                               new_value, &cfc_val);
  /** @cond */
#define UI_CVA_CALL_CFC_CHANGE(b, v) (b)->cfc_change_cb((v), (b)->cfc_change_ud)
  /** @endcond */
  return ui_reactive_consume_cfc_error(UI_CVA_CALL_CFC_CHANGE(bridge, cfc_val));
}

/**
 * @brief Trampoline registered on a UI widget's `register_on_touched`,
 * forwarding widget blur notifications into `cfc_cva_touch_cb`.
 *
 * @param[in,out] user_data Pointer to `struct ui_cfc_cva_bridge`.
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
 * @param[in,out] widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param[in] value Value payload from `cfc_form_control_t`.
 * @return `CFC_OK` on success, or recorded UI callback error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_cva_cfc_write_adapter(void *widget, cfc_signal_payload_u value) {
  struct ui_cfc_cva_bridge *bridge = (struct ui_cfc_cva_bridge *)widget;
  union ui_signal_payload ui_val;
  ui_error_t rc;

  if (!bridge) {
    return CFC_ERR_INVAL;
  }
  if (!bridge->ui_cva.write_value) {
    return CFC_OK;
  }
  ui_fc_payload_from_cfc_destroy(bridge->value_type, bridge->is_string_type,
                                 value, &ui_val);
  /** @cond */
#define UI_CVA_CALL_WRITE(b, v)                                                \
  (b)->ui_cva.write_value((b)->ui_cva.component, (v))
  /** @endcond */
  rc = UI_CVA_CALL_WRITE(bridge, ui_val);
  if (rc != UI_ERROR_NONE) {
    return ui_reactive_record_cb_error(rc);
  }
  return CFC_OK;
}

/**
 * @brief `cfc_cva_register_on_change_fn` adapter registering (or clearing when
 * `cb == NULL`) the `cfc` change callback without invoking widget allocation on
 * teardown.
 *
 * @param[in,out] widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param[in] cb `cfc` change callback (NULL on unbind/destroy).
 * @param[in] userdata `cfc` change context.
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
 * @param[in,out] widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param[in] cb `cfc` touch callback (NULL on unbind/destroy).
 * @param[in] userdata `cfc` touch context.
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
 * @param[in,out] widget Pointer to `struct ui_cfc_cva_bridge`.
 * @param[in] is_disabled `CFC_TRUE` when disabled.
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

/**
 * @brief Adapts a `ui_control_value_accessor` into a `cfc_cva_t` vtable.
 * @param[in] ui_cva Source UI widget CVA.
 * @param[in] value_type UI payload type tag.
 * @param[out] bridge_storage Caller-owned bridge state storage.
 * @param[out] out_cfc_cva Output `cfc_cva_t` descriptor.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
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

/**
 * @brief Adapts a validated non-NULL `ui_control_value_accessor` into a
 * `cfc_cva_t` descriptor.
 * @param[in] cva Non-NULL UI control value accessor.
 * @param[in] value_type UI value type tag.
 * @param[out] bridge Non-NULL bridge storage.
 * @param[out] out_cfc_cva Non-NULL output `cfc_cva_t`.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_cva_to_cfc_destroy(
    const struct ui_control_value_accessor *cva, enum ui_signal_type value_type,
    struct ui_cfc_cva_bridge *bridge, cfc_cva_t *out_cfc_cva) {
  return ui_control_value_accessor_to_cfc(cva, value_type, bridge, out_cfc_cva);
}

/**
 * @brief Binds a UI widget `ui_control_value_accessor` onto `control`.
 * @param[in,out] control Target form control.
 * @param[in] cva Widget CVA descriptor.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t
ui_form_control_bind_cva(ui_form_control_t *control,
                         const struct ui_control_value_accessor *cva) {
  cfc_cva_t cfc_cva;
  ui_error_t rc = UI_ERROR_NONE;

  if (!control || !control->cfc_ctrl || !cva) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_fc_check_cfc(cfc_form_control_bind_cva(control->cfc_ctrl, NULL));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ui_fc_cva_to_cfc_destroy(cva, control->value_type, &control->cva_bridge,
                           &cfc_cva);
  control->cva_bridge.is_string_type = control->is_string_type;

  return ui_fc_check_cfc(
      cfc_form_control_bind_cva(control->cfc_ctrl, &cfc_cva));
}

/**
 * @brief Binds or unbinds (`cva == NULL`) a native `cfc_cva_t` onto `control`.
 * @param[in,out] control Target form control.
 * @param[in] cva Optional `cfc_cva_t` descriptor.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_bind_cfc_cva(ui_form_control_t *control,
                                        const cfc_cva_t *cva) {
  return ui_reactive_consume_cfc_error(
      cfc_form_control_bind_cva(control ? control->cfc_ctrl : NULL, cva));
}
