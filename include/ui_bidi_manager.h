/**
 * @file ui_bidi_manager.h
 * @brief Bidirectional text, DOM/CSS logical layout direction, and reactive
 * `cfc_i18n_get_rtl_signal` direction manager.
 */

#ifndef UI_BIDI_MANAGER_H
#define UI_BIDI_MANAGER_H

/* clang-format off */
#include "cfc/signals.h"
#include "ui_css_logical.h"
#include "ui_dom_node.h"
#include "ui_error.h"
#include "ui_event.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Represents the bidirectional text and layout direction.
 */
enum ui_bidi_direction {
  UI_BIDI_DIR_LTR = 0, /**< Left-To-Right (Default) */
  UI_BIDI_DIR_RTL = 1  /**< Right-To-Left */
};

/**
 * @brief Sets the global bidirectional text and CSS logical layout direction.
 *
 * When a root DOM node has been bound via `ui_bidi_bind_root_node`, updates its
 * `"dir"` and CSS `"direction"` attributes (`"ltr"` or `"rtl"`), and on
 * Emscripten WASM pushes `"dir"` to the web bridge root element.
 *
 * @param direction The new global direction (`UI_BIDI_DIR_LTR` or
 * `UI_BIDI_DIR_RTL`).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_bidi_set_direction(enum ui_bidi_direction direction);

/**
 * @brief Gets the current global bidirectional text direction.
 *
 * @param out_dir Non-NULL pointer receiving the current global direction.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_bidi_get_direction(enum ui_bidi_direction *out_dir);

/**
 * @brief Maps the active global `ui_bidi_direction` directly to the
 * corresponding CSS logical layout `enum ui_css_direction`
 * (`UI_CSS_DIRECTION_LTR` or `UI_CSS_DIRECTION_RTL`) for
 * `ui_css_logical_to_physical_edge`.
 *
 * @param out_css_dir Non-NULL pointer receiving the active CSS logical
 * direction.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_bidi_get_css_direction(enum ui_css_direction *out_css_dir);

/**
 * @brief Binds (or unbinds when `root_node` is NULL) a root `ui_dom_node *` so
 * direction changes (including reactive `cfc_i18n_get_rtl_signal` transitions)
 * automatically synchronize `"dir"` and CSS `"direction"` attributes on the
 * root element for CSS logical layout calculation.
 *
 * @param root_node Root element DOM node to synchronize, or NULL to unbind.
 * @return UI_ERROR_NONE on success, or DOM attribute allocation error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_bidi_bind_root_node(struct ui_dom_node *root_node);

/**
 * @brief Connects a `CFC_SIGNAL_TYPE_BOOL` RTL signal (such as
 * `cfc_i18n_get_rtl_signal`) directly to `ui_bidi_manager` and CSS logical
 * layout direction via a reactive `cfc_effect_t`.
 *
 * Caller owns `*out_effect` and destroys it via `cfc_effect_destroy`.
 *
 * @param rtl_signal Non-NULL `CFC_SIGNAL_TYPE_BOOL` signal handle.
 * @param out_effect Non-NULL output pointer receiving the active `cfc_effect_t
 * *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_bidi_connect_rtl_signal(cfc_signal_t *rtl_signal, cfc_effect_t **out_effect);

/**
 * @brief Normalizes a horizontal key code based on the current global
 * direction. In RTL mode, `UI_KEY_LEFT` becomes `UI_KEY_RIGHT`, and vice versa.
 *
 * @param key The input key code.
 * @param out_key Non-NULL pointer receiving the normalized key code.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_bidi_normalize_horizontal_key(
    enum ui_key_code key, enum ui_key_code *out_key);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_BIDI_MANAGER_H */
