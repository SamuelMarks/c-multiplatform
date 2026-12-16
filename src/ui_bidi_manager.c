/**
 * @file ui_bidi_manager.c
 * @brief Global bidirectional text, DOM/CSS logical layout direction, and
 * reactive `cfc_i18n_get_rtl_signal` direction management.
 */

/* clang-format off */
#include "ui_bidi_manager.h"
#include "ui_web_bridge.h"
#include <string.h>
/* clang-format on */

/** @brief Global direction state for BIDI manager. */
static enum ui_bidi_direction g_ui_bidi_dir = UI_BIDI_DIR_LTR;

/** @brief Optional root DOM node synchronized with CSS logical direction. */
static struct ui_dom_node *g_ui_bidi_root_node = NULL;

/**
 * @brief Synchronizes `"dir"` and CSS `"direction"` attributes onto `node`.
 *
 * @param node Non-NULL element DOM node.
 * @param dir Active bidirectional direction.
 * @return UI_ERROR_NONE on success, or DOM attribute error.
 */
static ui_error_t ui_bidi_apply_dom_direction(struct ui_dom_node *node,
                                              enum ui_bidi_direction dir) {
  const char *dir_str = (dir == UI_BIDI_DIR_RTL) ? "rtl" : "ltr";
  ui_error_t rc;

  rc = ui_dom_node_set_attribute(node, "dir", dir_str);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_attribute(node, "direction", dir_str);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Reactive `cfc_effect_t` callback updating `ui_bidi_set_direction`
 * whenever a connected `rtl_signal` (`CFC_SIGNAL_TYPE_BOOL`) changes.
 *
 * @param userdata Subscribed `cfc_signal_t *` RTL signal handle.
 * @return CFC_OK on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e ui_bidi_rtl_signal_effect_cb(void *userdata) {
  cfc_signal_t *rtl_sig = (cfc_signal_t *)userdata;
  cfc_signal_payload_u pay;
  enum ui_bidi_direction dir;
  cfc_error_e cfc_rc;
  ui_error_t ui_rc;

  cfc_rc = cfc_signal_get(rtl_sig, &pay);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  dir = (pay.bool_val == CFC_TRUE) ? UI_BIDI_DIR_RTL : UI_BIDI_DIR_LTR;
  ui_rc = ui_bidi_set_direction(dir);
  if (ui_rc != UI_ERROR_NONE) {
    return ui_error_to_cfc(ui_rc);
  }
  return CFC_OK;
}

/**
 * @brief Best-effort rollback helper restoring `prev_dir` attributes onto
 * `node` when direction synchronization fails midway.
 *
 * @param node Non-NULL element DOM node.
 * @param prev_dir Previous bidirectional direction to restore.
 * @return UI_ERROR_NONE on success, or DOM attribute error.
 */
static ui_error_t ui_bidi_restore_dom_destroy(struct ui_dom_node *node,
                                              enum ui_bidi_direction prev_dir) {
  return ui_bidi_apply_dom_direction(node, prev_dir);
}

/*
 * @brief Sets the global bidirectional text and CSS logical layout direction.
 *
 * @param direction Active direction (`UI_BIDI_DIR_LTR` or `UI_BIDI_DIR_RTL`).
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_bidi_set_direction(enum ui_bidi_direction direction) {
  enum ui_bidi_direction prev_dir = g_ui_bidi_dir;
  ui_error_t rc = UI_ERROR_NONE;

  if (direction != UI_BIDI_DIR_LTR && direction != UI_BIDI_DIR_RTL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  g_ui_bidi_dir = direction;
  if (g_ui_bidi_root_node != NULL) {
    rc = ui_bidi_apply_dom_direction(g_ui_bidi_root_node, direction);
    if (rc != UI_ERROR_NONE) {
      g_ui_bidi_dir = prev_dir;
      return ui_error_coalesce_destroy(
          rc, ui_bidi_restore_dom_destroy(g_ui_bidi_root_node, prev_dir));
    }
  }
#if defined(__EMSCRIPTEN__)
  rc = ui_web_bridge_set_style(0, "dir",
                               direction == UI_BIDI_DIR_RTL ? "rtl" : "ltr");
  if (rc != UI_ERROR_NONE) {
    g_ui_bidi_dir = prev_dir;
    if (g_ui_bidi_root_node != NULL) {
      rc = ui_error_coalesce_destroy(
          rc, ui_bidi_restore_dom_destroy(g_ui_bidi_root_node, prev_dir));
    }
    return rc;
  }
#endif
  return UI_ERROR_NONE;
}

/*
 * @brief Gets the current global bidirectional text direction.
 *
 * @param out_dir Non-NULL output pointer receiving current direction.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_bidi_get_direction(enum ui_bidi_direction *out_dir) {
  if (!out_dir) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_dir = g_ui_bidi_dir;
  return UI_ERROR_NONE;
}

/*
 * @brief Maps active global bidirectional direction to CSS logical direction.
 *
 * @param out_css_dir Non-NULL output pointer receiving CSS direction.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_bidi_get_css_direction(enum ui_css_direction *out_css_dir) {
  if (!out_css_dir) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_css_dir = (g_ui_bidi_dir == UI_BIDI_DIR_RTL) ? UI_CSS_DIRECTION_RTL
                                                    : UI_CSS_DIRECTION_LTR;
  return UI_ERROR_NONE;
}

/*
 * @brief Binds or unbinds the root DOM element synchronized with BIDI state.
 *
 * @param root_node Root DOM element to synchronize, or NULL to unbind.
 * @return UI_ERROR_NONE on success, or DOM attribute error.
 */
ui_error_t ui_bidi_bind_root_node(struct ui_dom_node *root_node) {
  struct ui_dom_node *prev_root = g_ui_bidi_root_node;
  ui_error_t rc = UI_ERROR_NONE;

  g_ui_bidi_root_node = root_node;
  if (root_node != NULL) {
    rc = ui_bidi_apply_dom_direction(root_node, g_ui_bidi_dir);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }
  return UI_ERROR_NONE;

cleanup:
  g_ui_bidi_root_node = prev_root;
  return rc;
}

/*
 * @brief Connects a boolean RTL `cfc_signal_t` reactively to `ui_bidi_manager`.
 *
 * @param rtl_signal Non-NULL `CFC_SIGNAL_TYPE_BOOL` signal handle.
 * @param out_effect Non-NULL output pointer receiving created `cfc_effect_t *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_bidi_connect_rtl_signal(cfc_signal_t *rtl_signal,
                                      cfc_effect_t **out_effect) {
  cfc_signal_type_e stype = CFC_SIGNAL_TYPE_POINTER;
  cfc_signal_options_t sopts;
  cfc_error_e cfc_rc;

  if (!out_effect) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_effect = NULL;

  cfc_rc = cfc_signal_get_type(rtl_signal, &stype);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  if (stype != CFC_SIGNAL_TYPE_BOOL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  memset(&sopts, 0, sizeof(sopts));
  sopts.alloc = &g_ui_cfc_allocator;
  return ui_error_map_cfc(cfc_effect_create(ui_bidi_rtl_signal_effect_cb, NULL,
                                            rtl_signal, NULL, &sopts,
                                            out_effect));
}

/*
 * @brief Normalizes horizontal arrow keys in RTL layout mode.
 *
 * @param key Input key code.
 * @param out_key Non-NULL output pointer receiving normalized key code.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_bidi_normalize_horizontal_key(enum ui_key_code key,
                                            enum ui_key_code *out_key) {
  if (!out_key) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (g_ui_bidi_dir == UI_BIDI_DIR_RTL) {
    if (key == UI_KEY_LEFT) {
      *out_key = UI_KEY_RIGHT;
      return UI_ERROR_NONE;
    }
    if (key == UI_KEY_RIGHT) {
      *out_key = UI_KEY_LEFT;
      return UI_ERROR_NONE;
    }
  }
  *out_key = key;
  return UI_ERROR_NONE;
}
