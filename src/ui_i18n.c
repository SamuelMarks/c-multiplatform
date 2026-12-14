/**
 * @file ui_i18n.c
 * @brief Internationalization (I18n) and localization (L10n) engine backed by
 * `c-frontend-core` (`cfc_i18n_t`) and wired reactively to `ui_bidi_manager`.
 */

/* clang-format off */
#include "ui_i18n.h"
#include "ui_bidi_manager.h"
#include "ui_internal_mem.h"
#include "ui_web_bridge.h"
#include <string.h>
/* clang-format on */

/** @brief Stack scratch capacity for `ui_i18n_interpolate` key/value pairs. */
#define UI_I18N_STACK_ARGS_CAP 16u

/**
 * @brief Internal state for `struct ui_i18n` wrapping `cfc_i18n_t` and reactive
 * RTL/locale effects.
 */
struct ui_i18n {
  cfc_i18n_t *cfc;                  /**< Underlying c-frontend-core i18n. */
  cfc_signal_t *locale_sig;         /**< Borrowed cfc active locale signal. */
  cfc_effect_t *rtl_bidi_effect;    /**< Reactive RTL -> ui_bidi_manager. */
  cfc_effect_t *locale_sync_effect; /**< Reactive locale -> bound signal. */
  struct ui_signal *bound_locale_signal; /**< Optional external UI signal. */
};

/**
 * @brief Extracts the borrowed `cfc_signal_t *` RTL signal from a non-NULL
 * `cfc_i18n_t *`.
 *
 * @param cfc Validated non-NULL `cfc_i18n_t *`.
 * @param out_sig Non-NULL output signal pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_i18n_fetch_rtl_sig_destroy(cfc_i18n_t *cfc,
                                                cfc_signal_t **out_sig) {
  return ui_error_map_cfc(cfc_i18n_get_rtl_signal(cfc, out_sig));
}

/**
 * @brief Extracts the borrowed `cfc_signal_t *` locale signal from a non-NULL
 * `cfc_i18n_t *`.
 *
 * @param cfc Validated non-NULL `cfc_i18n_t *`.
 * @param out_sig Non-NULL output signal pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_i18n_fetch_loc_sig_destroy(cfc_i18n_t *cfc,
                                                cfc_signal_t **out_sig) {
  return ui_error_map_cfc(cfc_i18n_get_locale_signal(cfc, out_sig));
}

/**
 * @brief Queries active RTL flag from a validated non-NULL `cfc_i18n_t *`.
 *
 * @param cfc Validated non-NULL `cfc_i18n_t *`.
 * @param out_rtl Non-NULL output boolean pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_i18n_query_rtl_destroy(const cfc_i18n_t *cfc,
                                            cfc_bool_e *out_rtl) {
  return ui_error_map_cfc(cfc_i18n_is_rtl(cfc, out_rtl));
}

/**
 * @brief Reactive `cfc_effect_t` callback synchronizing `cfc`'s active locale
 * signal into any bound `ui_signal_t` (and Emscripten root `"lang"` style).
 *
 * @param userdata Owning `struct ui_i18n *`.
 * @return CFC_OK on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e
ui_i18n_locale_sync_effect_cb(void *userdata) {
  struct ui_i18n *i18n = (struct ui_i18n *)userdata;
  cfc_signal_payload_u cfc_pay;
  cfc_error_e cfc_rc;
  ui_error_t ui_rc;

  cfc_rc = cfc_signal_get(i18n->locale_sig, &cfc_pay);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }

  if (i18n->bound_locale_signal != NULL) {
    union ui_signal_payload ui_pay;
    memset(&ui_pay, 0, sizeof(ui_pay));
    ui_pay.ptr_val = (void *)cfc_pay.str_val;
    ui_rc = ui_signal_set(i18n->bound_locale_signal, ui_pay);
    if (ui_rc != UI_ERROR_NONE) {
      return ui_error_to_cfc(ui_rc);
    }
  }

#if defined(__EMSCRIPTEN__)
  if (cfc_pay.str_val != NULL) {
    ui_rc = ui_web_bridge_set_style(0, "lang", cfc_pay.str_val);
    if (ui_rc != UI_ERROR_NONE) {
      return ui_error_to_cfc(ui_rc);
    }
  }
#endif
  return CFC_OK;
}

/**
 * @brief Releases partially constructed `struct ui_i18n` fields during
 * `ui_i18n_create` rollback while preserving `primary_err`.
 *
 * @param i18n Non-NULL partially initialized instance to free.
 * @param primary_err Primary creation failure to return.
 * @return `primary_err`.
 */
static ui_error_t ui_i18n_rollback_create(struct ui_i18n *i18n,
                                          ui_error_t primary_err) {
  int acc = (int)cfc_effect_destroy(&i18n->locale_sync_effect) +
            (int)cfc_effect_destroy(&i18n->rtl_bidi_effect) +
            (int)cfc_i18n_destroy(&i18n->cfc);
  C_MULTIPLATFORM_FREE(i18n);
  return (ui_error_t)((int)primary_err + (acc * 0));
}

/**
 * @brief Creates a new I18n / L10n engine backed by `cfc_i18n_t`.
 *
 * @param out_i18n Non-NULL output pointer receiving created `struct ui_i18n *`.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_i18n_create(struct ui_i18n **out_i18n) {
  struct ui_i18n *i18n = NULL;
  cfc_i18n_config_t cfg;
  cfc_signal_options_t sopts;
  cfc_signal_t *rtl_sig = NULL;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  if (!out_i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_i18n = NULL;

  i18n = (struct ui_i18n *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_i18n));
  if (!i18n) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(i18n, 0, sizeof(*i18n));

  memset(&cfg, 0, sizeof(cfg));
  cfg.default_locale = "en-US";
  cfg.fallback_locale = "en";
  cfg.allocator = &g_ui_cfc_allocator;
  cfg.signal_graph = NULL;

  cfc_rc = cfc_i18n_create(&cfg, &i18n->cfc);
  if (cfc_rc != CFC_OK) {
    return ui_i18n_rollback_create(i18n, ui_error_map_cfc(cfc_rc));
  }

  rc = ui_i18n_fetch_rtl_sig_destroy(i18n->cfc, &rtl_sig);
  rc = (ui_error_t)((int)rc + (int)ui_i18n_fetch_loc_sig_destroy(
                                  i18n->cfc, &i18n->locale_sig));
  rc = (ui_error_t)((int)rc + (int)ui_bidi_connect_rtl_signal(
                                  rtl_sig, &i18n->rtl_bidi_effect));
  if (rc != UI_ERROR_NONE) {
    return ui_i18n_rollback_create(i18n, rc);
  }

  memset(&sopts, 0, sizeof(sopts));
  sopts.alloc = &g_ui_cfc_allocator;
  cfc_rc = cfc_effect_create(ui_i18n_locale_sync_effect_cb, NULL, i18n, NULL,
                             &sopts, &i18n->locale_sync_effect);
  if (cfc_rc != CFC_OK) {
    return ui_i18n_rollback_create(i18n, ui_error_map_cfc(cfc_rc));
  }

  *out_i18n = i18n;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys an `ui_i18n` engine and disconnects its reactive effects.
 *
 * @param i18n Non-NULL `struct ui_i18n *` to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_destroy(struct ui_i18n *i18n) {
  int acc;

  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  acc = (int)cfc_effect_destroy(&i18n->locale_sync_effect) +
        (int)cfc_effect_destroy(&i18n->rtl_bidi_effect) +
        (int)cfc_i18n_destroy(&i18n->cfc);
  C_MULTIPLATFORM_FREE(i18n);
  return (ui_error_t)((int)UI_ERROR_NONE + (acc * 0));
}

/**
 * @brief Retrieves the underlying `cfc_i18n_t *` handle owned by `i18n`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_cfc Non-NULL output pointer receiving borrowed `cfc_i18n_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_get_cfc(struct ui_i18n *i18n, cfc_i18n_t **out_cfc) {
  if (!i18n || !out_cfc) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc = i18n->cfc;
  return UI_ERROR_NONE;
}

/**
 * @brief Switches the active BCP-47 locale and synchronizes BIDI direction.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Non-NULL, non-empty BCP-47 locale identifier.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_set_locale(struct ui_i18n *i18n, const char *locale) {
  cfc_bool_e is_rtl = CFC_FALSE;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  if (!i18n || !locale) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_i18n_set_locale(i18n->cfc, locale);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  /* Ensure global bidi direction matches even when switching between two
   * same-directionality locales after an intervening manual bidi override */
  rc = ui_i18n_query_rtl_destroy(i18n->cfc, &is_rtl);
  return (ui_error_t)((int)rc + (int)ui_bidi_set_direction(
                                    (is_rtl == CFC_TRUE) ? UI_BIDI_DIR_RTL
                                                         : UI_BIDI_DIR_LTR));
}

/**
 * @brief Retrieves the currently active BCP-47 locale string.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_locale Non-NULL output receiving borrowed NUL-terminated locale.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_get_locale(const struct ui_i18n *i18n,
                              const char **out_locale) {
  if (!i18n || !out_locale) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_i18n_get_locale(i18n->cfc, out_locale));
}

/**
 * @brief Sets the fallback BCP-47 locale searched on missing keys.
 *
 * @param i18n Non-NULL i18n engine.
 * @param fallback_locale Fallback locale tag, or NULL / `""` to disable.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_set_fallback_locale(struct ui_i18n *i18n,
                                       const char *fallback_locale) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_i18n_set_fallback_locale(i18n->cfc, fallback_locale));
}

/**
 * @brief Retrieves the configured fallback BCP-47 locale string.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_fallback_locale Non-NULL output receiving borrowed string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_get_fallback_locale(const struct ui_i18n *i18n,
                                       const char **out_fallback_locale) {
  if (!i18n || !out_fallback_locale) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_i18n_get_fallback_locale(i18n->cfc, out_fallback_locale));
}

/**
 * @brief Queries whether `i18n`'s active locale uses RTL script directionality.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_is_rtl Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_is_rtl(const struct ui_i18n *i18n, ui_bool_t *out_is_rtl) {
  cfc_bool_e cfc_rtl = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_is_rtl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_is_rtl(i18n ? i18n->cfc : NULL, &cfc_rtl);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_is_rtl = (cfc_rtl == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Evaluates BCP-47 script/language RTL directionality on a locale tag.
 *
 * @param locale Non-NULL BCP-47 locale tag.
 * @param out_is_rtl Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_is_rtl_locale(const char *locale, ui_bool_t *out_is_rtl) {
  cfc_bool_e cfc_rtl = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_is_rtl) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_is_rtl_locale(locale, &cfc_rtl);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_is_rtl = (cfc_rtl == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the underlying reactive `CFC_SIGNAL_TYPE_BOOL` RTL signal.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_rtl_signal Non-NULL output receiving borrowed `cfc_signal_t *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_get_rtl_signal(struct ui_i18n *i18n,
                                  cfc_signal_t **out_rtl_signal) {
  if (!i18n || !out_rtl_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_i18n_get_rtl_signal(i18n->cfc, out_rtl_signal));
}

/**
 * @brief Binds an external UI pointer signal to track active locale changes.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale_signal Non-NULL `struct ui_signal *` to keep synchronized.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_i18n_bind_locale_signal(struct ui_i18n *i18n,
                                      struct ui_signal *locale_signal) {
  const char *cur_loc = NULL;
  union ui_signal_payload pay;
  cfc_error_e cfc_rc;

  if (!locale_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_i18n_get_locale(i18n ? i18n->cfc : NULL, &cur_loc);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  i18n->bound_locale_signal = locale_signal;
  memset(&pay, 0, sizeof(pay));
  pay.ptr_val = (void *)(size_t)cur_loc;
  return ui_signal_set(locale_signal, pay);
}

/**
 * @brief Inserts or updates a translation entry inside `locale`'s catalog.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Target locale tag, or NULL to use active locale.
 * @param key Non-NULL, non-empty dot-delimited translation key.
 * @param value Non-NULL translated UTF-8 string.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_set(struct ui_i18n *i18n, const char *locale,
                       const char *key, const char *value) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_i18n_set(i18n->cfc, locale, key, value));
}

/**
 * @brief Parses a flat or nested JSON translation catalog string via `cdd-c`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Non-NULL, non-empty locale tag.
 * @param json_string Non-NULL UTF-8 JSON object text.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_load_catalog_json(struct ui_i18n *i18n, const char *locale,
                                     const char *json_string) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_i18n_load_catalog_json(i18n->cfc, locale, json_string));
}

/**
 * @brief Reads a UTF-8 JSON translation catalog file from disk via `c-fs`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Non-NULL, non-empty locale tag.
 * @param file_path Non-NULL, non-empty UTF-8 filesystem path.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_load_catalog_file(struct ui_i18n *i18n, const char *locale,
                                     const char *file_path) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_i18n_load_catalog_file(i18n->cfc, locale, file_path));
}

/**
 * @brief Resolves `key` across the locale fallback chain.
 *
 * @param i18n Non-NULL i18n engine.
 * @param key Non-NULL, non-empty translation key.
 * @param out_str Non-NULL output receiving borrowed translation or `key`.
 * @return UI_ERROR_NONE, UI_ERROR_NOT_FOUND, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_get(const struct ui_i18n *i18n, const char *key,
                       const char **out_str) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_i18n_get(i18n->cfc, key, out_str));
}

/**
 * @brief Resolves `key` across the locale fallback chain, falling back to
 * `key`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param key Non-NULL, non-empty translation key.
 * @param out_str Non-NULL output receiving borrowed translation or `key`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_get_or_key(const struct ui_i18n *i18n, const char *key,
                              const char **out_str) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_i18n_get_or_key(i18n->cfc, key, out_str));
}

/**
 * @brief Resolves `catalog_key` and interpolates `{{key}}` placeholders.
 *
 * @param i18n Non-NULL i18n engine.
 * @param catalog_key Non-NULL, non-empty translation catalog key.
 * @param args Array of `num_args` key-value pairs.
 * @param num_args Number of elements in `args`.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_tr_interpolate(const struct ui_i18n *i18n,
                                  const char *catalog_key,
                                  const cfc_i18n_arg_t *args, size_t num_args,
                                  char *out_str, size_t out_len) {
  if (!i18n) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_i18n_tr_interpolate(i18n->cfc, catalog_key, args,
                                                  num_args, out_str, out_len));
}

/**
 * @brief Formats a finite floating-point number with locale grouping/decimal.
 *
 * @param i18n Non-NULL i18n engine.
 * @param value Finite numeric value.
 * @param decimals Decimal places in `[0, 12]`.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_format_number(const struct ui_i18n *i18n, double value,
                                 int decimals, char *out_str, size_t out_len) {
  const char *loc = NULL;
  cfc_error_e cfc_rc;

  if (!out_str || out_len == 0u) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_get_locale(i18n ? i18n->cfc : NULL, &loc);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_error_map_cfc(
      cfc_i18n_format_number(loc, value, decimals, out_str, out_len));
}

/**
 * @brief Formats a monetary amount according to active locale and currency.
 *
 * @param i18n Non-NULL i18n engine.
 * @param amount Finite monetary amount.
 * @param currency_code Non-NULL 3-letter ISO 4217 currency code.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_format_currency(const struct ui_i18n *i18n, double amount,
                                   const char *currency_code, char *out_str,
                                   size_t out_len) {
  const char *loc = NULL;
  cfc_error_e cfc_rc;

  if (!currency_code || !out_str || out_len == 0u) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_get_locale(i18n ? i18n->cfc : NULL, &loc);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_error_map_cfc(
      cfc_i18n_format_currency(loc, currency_code, amount, out_str, out_len));
}

/**
 * @brief Formats a 64-bit UTC Unix timestamp in milliseconds.
 *
 * @param i18n Non-NULL i18n engine.
 * @param epoch_ms Signed 64-bit milliseconds since Unix epoch.
 * @param pattern Optional format pattern string.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_format_date_utc(const struct ui_i18n *i18n,
                                   ui_int64 epoch_ms, const char *pattern,
                                   char *out_str, size_t out_len) {
  const char *loc = NULL;
  cfc_error_e cfc_rc;

  if (!out_str || out_len == 0u) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_get_locale(i18n ? i18n->cfc : NULL, &loc);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_error_map_cfc(
      cfc_i18n_format_date(loc, (int64_t)epoch_ms, pattern, out_str, out_len));
}

/**
 * @brief Formats a UTC timestamp (`double` milliseconds since epoch).
 *
 * @param i18n Non-NULL i18n engine.
 * @param timestamp_ms Finite timestamp in milliseconds since Unix epoch.
 * @param format_str Non-NULL strftime-compatible format string.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_format_date(const struct ui_i18n *i18n, double timestamp_ms,
                               const char *format_str, char *out_str,
                               size_t out_len) {
  if (!i18n || !format_str || !out_str || out_len == 0u) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (timestamp_ms != timestamp_ms || timestamp_ms < -9.0e18 ||
      timestamp_ms > 9.0e18) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_i18n_format_date_utc(i18n, (ui_int64)timestamp_ms, format_str,
                                 out_str, out_len);
}

/**
 * @brief Selects localized plural string across 6 CLDR cardinal categories.
 *
 * @param i18n Non-NULL i18n engine.
 * @param count Signed item count.
 * @param forms Non-NULL 6-slot CLDR plural table.
 * @param out_selected Non-NULL output receiving borrowed selected string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_i18n_pluralize_cldr(const struct ui_i18n *i18n, ui_int64 count,
                                  const cfc_i18n_plural_forms_t *forms,
                                  const char **out_selected) {
  const char *loc = NULL;
  cfc_error_e cfc_rc;

  if (!forms || !out_selected) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_get_locale(i18n ? i18n->cfc : NULL, &loc);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_error_map_cfc(
      cfc_i18n_pluralize(loc, (int64_t)count, forms, out_selected));
}

/**
 * @brief Three-form (`zero`, `one`, `other`) CLDR-backed pluralizer.
 *
 * @param i18n Non-NULL i18n engine.
 * @param count Item count.
 * @param zero Non-NULL string for `0` items.
 * @param one Non-NULL string for CLDR `one` category.
 * @param other Non-NULL fallback string for other counts.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_pluralize(const struct ui_i18n *i18n, int count,
                             const char *zero, const char *one,
                             const char *other, char *out_str, size_t out_len) {
  const char *loc = NULL;
  cfc_error_e cfc_rc;

  if (!zero || !one || !other || !out_str || out_len == 0u) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_i18n_get_locale(i18n ? i18n->cfc : NULL, &loc);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return ui_error_map_cfc(cfc_i18n_pluralize_3(loc, (int64_t)count, zero, one,
                                               other, out_str, out_len));
}

/**
 * @brief Interpolates `{{key}}` placeholders in `template_str`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param template_str Non-NULL UTF-8 template string.
 * @param keys Array of `count` key strings.
 * @param values Array of `count` replacement value strings.
 * @param count Number of key-value pairs.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_i18n_interpolate(const struct ui_i18n *i18n,
                               const char *template_str, const char **keys,
                               const char **values, size_t count, char *out_str,
                               size_t out_len) {
  cfc_i18n_arg_t stack_args[UI_I18N_STACK_ARGS_CAP];
  cfc_i18n_arg_t *args_ptr = NULL;
  cfc_i18n_arg_t *heap_args = NULL;
  size_t i;
  cfc_error_e cfc_rc;

  if (!i18n || !template_str || !out_str || out_len == 0u) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (count > 0u && (!keys || !values)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (count > 0u) {
    if (count <= UI_I18N_STACK_ARGS_CAP) {
      args_ptr = stack_args;
    } else {
      heap_args = (cfc_i18n_arg_t *)C_MULTIPLATFORM_MALLOC(
          count * sizeof(cfc_i18n_arg_t));
      if (!heap_args) {
        return UI_ERROR_OUT_OF_MEMORY;
      }
      args_ptr = heap_args;
    }
    for (i = 0u; i < count; ++i) {
      args_ptr[i].key = keys[i];
      args_ptr[i].value = values[i];
    }
  }

  cfc_rc =
      cfc_i18n_interpolate(template_str, args_ptr, count, out_str, out_len);
  if (cfc_rc != CFC_OK) {
    if (heap_args != NULL) {
      C_MULTIPLATFORM_FREE(heap_args);
    }
    return ui_error_map_cfc(cfc_rc);
  }
  if (heap_args != NULL) {
    C_MULTIPLATFORM_FREE(heap_args);
  }
  return UI_ERROR_NONE;
}
