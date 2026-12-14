/**
 * @file ui_control_value_accessor.h
 * @brief Interfaces bridging UI components (`ui_input_base`,
 * `ui_checkbox_base`, `ui_toggle_base`, `ui_select_base`, `ui_slider_base`,
 * etc.) to reactive form controls via `c-frontend-core` (`cfc_cva_t`).
 */

#ifndef UI_CONTROL_VALUE_ACCESSOR_H
#define UI_CONTROL_VALUE_ACCESSOR_H

/* clang-format off */
#include "cfc/cva.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_signal.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Forward declaration of the component.
 */
struct ui_component;

/**
 * @brief Function pointer for writing a value to the view (component).
 *
 * @param component The UI component.
 * @param value The value to write.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_cva_write_value_fn)(void *component,
                                            union ui_signal_payload value);

/**
 * @brief Function pointer for registering a callback when the view value
 * changes.
 *
 * @param component The UI component.
 * @param callback The callback to invoke on change.
 * @param user_data Opaque user data for the callback.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_cva_register_on_change_fn)(
    void *component,
    ui_error_t (*callback)(union ui_signal_payload new_value, void *user_data),
    void *user_data);

/**
 * @brief Function pointer for registering a callback when the view is touched.
 *
 * @param component The UI component.
 * @param callback The callback to invoke on touch.
 * @param user_data Opaque user data for the callback.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_cva_register_on_touched_fn)(
    void *component, ui_error_t (*callback)(void *user_data), void *user_data);

/**
 * @brief Function pointer for setting the disabled state of the view.
 *
 * @param component The UI component.
 * @param is_disabled Whether it is disabled.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_cva_set_disabled_state_fn)(void *component,
                                                   ui_bool_t is_disabled);

/**
 * @brief Control Value Accessor vtable interface bridging a UI widget and a
 * reactive form control.
 */
struct ui_control_value_accessor {
  void *component; /**< Pointer to the underlying component instance */
  ui_cva_write_value_fn
      write_value; /**< Function to write a value to the component */
  ui_cva_register_on_change_fn
      register_on_change; /**< Function to register an on-change callback */
  ui_cva_register_on_touched_fn
      register_on_touched; /**< Function to register an on-touched callback */
  ui_cva_set_disabled_state_fn
      set_disabled_state; /**< Function to set the disabled state */
};

/**
 * @brief Adapter state bridging a `struct ui_control_value_accessor` onto a
 * `cfc_cva_t` descriptor.
 */
struct ui_cfc_cva_bridge {
  struct ui_control_value_accessor ui_cva; /**< Wrapped UI CVA vtable */
  enum ui_signal_type value_type;          /**< UI payload discriminator */
  ui_bool_t is_string_type;                /**< Non-zero for STRING controls */
  cfc_cva_change_cb cfc_change_cb;         /**< Active `cfc` change listener */
  void *cfc_change_ud;                     /**< Active `cfc` change context */
  cfc_cva_touch_cb cfc_touch_cb;           /**< Active `cfc` touch listener */
  void *cfc_touch_ud;                      /**< Active `cfc` touch context */
  ui_bool_t change_registered_on_widget;   /**< Widget hook registered once */
  ui_bool_t touch_registered_on_widget;    /**< Widget blur registered once */
};

/**
 * @brief Bridges any `struct ui_control_value_accessor` (`ui_input_base`,
 * `ui_checkbox_base`, `ui_toggle_base`, `ui_select_base`, `ui_slider_base`,
 * Material 3, or Cupertino control) into a `cfc_cva_t` vtable usable with
 * `cfc_form_control_bind_cva`.
 *
 * @param ui_cva Non-NULL source UI Control Value Accessor.
 * @param value_type UI signal payload type of the target control.
 * @param bridge_storage Non-NULL caller/control-owned bridge state whose
 * lifetime spans the CVA binding.
 * @param out_cfc_cva Non-NULL output receiving populated `cfc_cva_t`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_control_value_accessor_to_cfc(
    const struct ui_control_value_accessor *ui_cva,
    enum ui_signal_type value_type, struct ui_cfc_cva_bridge *bridge_storage,
    cfc_cva_t *out_cfc_cva);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_CONTROL_VALUE_ACCESSOR_H */
