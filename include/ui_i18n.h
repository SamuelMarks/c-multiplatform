/**
 * @file ui_i18n.h
 * @brief Internationalization and localization engine backed by
 * `c-frontend-core` (`cfc/i18n.h`): `cdd-c` flat & nested JSON translation
 * catalogs, locale fallback chains, BCP-47 RTL detection wired reactively to
 * `ui_bidi_manager` and CSS logical layout direction, CLDR 6-category
 * pluralization, locale-aware number/currency/64-bit-UTC-date formatters, and
 * `{{key}}` template interpolation.
 */

#ifndef UI_I18N_H
#define UI_I18N_H

/* clang-format off */
#include "cfc/i18n.h"
#include "ui_error.h"
#include "ui_signal.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque internationalization and localization engine handle.
 */
struct ui_i18n;

/**
 * @brief Creates a new I18n / L10n engine backed by `cfc_i18n_t` (defaulting to
 * `"en-US"` with `"en"` fallback) and connects `cfc_i18n_get_rtl_signal`
 * reactively to `ui_bidi_manager`.
 *
 * @param out_i18n Non-NULL pointer receiving the created `struct ui_i18n *`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_create(struct ui_i18n **out_i18n);

/**
 * @brief Destroys an `ui_i18n` engine and disconnects its reactive effects.
 *
 * @param i18n Non-NULL `struct ui_i18n *` to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_destroy(struct ui_i18n *i18n);

/**
 * @brief Retrieves the underlying `cfc_i18n_t *` handle owned by `i18n`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_cfc Non-NULL output pointer receiving borrowed `cfc_i18n_t *`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_get_cfc(struct ui_i18n *i18n,
                                                         cfc_i18n_t **out_cfc);

/**
 * @brief Switches the active BCP-47 locale (e.g., `"en-US"`, `"ar-SA"`,
 * `"he-IL"`, `"az-Arab"`, `"sr-Latn"`), reactively updating `ui_bidi_manager`,
 * CSS logical layout direction, and any bound locale `ui_signal_t`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Non-NULL, non-empty BCP-47 locale identifier.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_set_locale(struct ui_i18n *i18n, const char *locale);

/**
 * @brief Retrieves the currently active BCP-47 locale string.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_locale Non-NULL output receiving borrowed NUL-terminated locale.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_get_locale(const struct ui_i18n *i18n, const char **out_locale);

/**
 * @brief Sets the fallback BCP-47 locale searched when a translation key is
 * absent from the active locale and its primary language subtag.
 *
 * @param i18n Non-NULL i18n engine.
 * @param fallback_locale Fallback locale tag, or NULL / `""` to disable
 * fallback lookup.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_set_fallback_locale(struct ui_i18n *i18n, const char *fallback_locale);

/**
 * @brief Retrieves the configured fallback BCP-47 locale string (`""` if
 * disabled).
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_fallback_locale Non-NULL output receiving borrowed string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_get_fallback_locale(
    const struct ui_i18n *i18n, const char **out_fallback_locale);

/**
 * @brief Queries whether `i18n`'s currently active locale uses Right-To-Left
 * (RTL) script directionality.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_is_rtl Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_is_rtl(const struct ui_i18n *i18n, ui_bool_t *out_is_rtl);

/**
 * @brief Evaluates BCP-47 script/language RTL directionality on an arbitrary
 * locale tag without mutating an `ui_i18n` instance.
 *
 * @param locale Non-NULL BCP-47 locale tag.
 * @param out_is_rtl Non-NULL output receiving `UI_TRUE` for RTL or `UI_FALSE`
 * for LTR.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_is_rtl_locale(const char *locale, ui_bool_t *out_is_rtl);

/**
 * @brief Retrieves the underlying reactive `CFC_SIGNAL_TYPE_BOOL` RTL signal
 * owned by `i18n`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param out_rtl_signal Non-NULL output receiving borrowed `cfc_signal_t *`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_get_rtl_signal(struct ui_i18n *i18n, cfc_signal_t **out_rtl_signal);

/**
 * @brief Binds an external `UI_SIGNAL_TYPE_POINTER` (`const char *`) signal to
 * receive reactive updates whenever `i18n`'s active locale changes, and
 * immediately synchronizes `locale_signal` to the current locale.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale_signal Non-NULL `struct ui_signal *` to keep synchronized.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_bind_locale_signal(
    struct ui_i18n *i18n, struct ui_signal *locale_signal);

/**
 * @brief Inserts or updates a translation entry inside `locale`'s catalog.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Target locale tag, or NULL to use `i18n`'s active locale.
 * @param key Non-NULL, non-empty dot-delimited translation key.
 * @param value Non-NULL translated UTF-8 string.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_set(struct ui_i18n *i18n,
                                                     const char *locale,
                                                     const char *key,
                                                     const char *value);

/**
 * @brief Parses a flat or nested JSON translation catalog string via `cdd-c`
 * (`c_cdd/json_dom.h`) and merges all entries into `locale`'s catalog.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Non-NULL, non-empty locale tag for this catalog.
 * @param json_string Non-NULL UTF-8 JSON object text.
 * @return UI_ERROR_NONE on success, UI_ERROR_PARSE_FAILED on invalid JSON, or
 * mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_load_catalog_json(
    struct ui_i18n *i18n, const char *locale, const char *json_string);

/**
 * @brief Reads a UTF-8 JSON translation catalog file from disk via `c-fs` and
 * merges its entries into `locale`'s catalog.
 *
 * @param i18n Non-NULL i18n engine.
 * @param locale Non-NULL, non-empty locale tag for this catalog.
 * @param file_path Non-NULL, non-empty UTF-8 filesystem path.
 * @return UI_ERROR_NONE on success, or mapped error code (`UI_ERROR_NOT_FOUND`,
 * `UI_ERROR_IO_FAILED`, `UI_ERROR_PARSE_FAILED`, `UI_ERROR_OUT_OF_MEMORY`).
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_load_catalog_file(
    struct ui_i18n *i18n, const char *locale, const char *file_path);

/**
 * @brief Resolves `key` across the locale fallback chain (`active` -> `active`
 * primary language -> `fallback` -> `fallback` primary language). Sets
 * `*out_str = key` and returns `UI_ERROR_NOT_FOUND` if absent.
 *
 * @param i18n Non-NULL i18n engine.
 * @param key Non-NULL, non-empty translation key.
 * @param out_str Non-NULL output receiving borrowed UTF-8 translation or `key`.
 * @return UI_ERROR_NONE, UI_ERROR_NOT_FOUND, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_get(const struct ui_i18n *i18n,
                                                     const char *key,
                                                     const char **out_str);

/**
 * @brief Resolves `key` across the locale fallback chain, returning
 * `UI_ERROR_NONE` with `*out_str = key` when no catalog defines `key`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param key Non-NULL, non-empty translation key.
 * @param out_str Non-NULL output receiving borrowed UTF-8 translation or `key`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_get_or_key(
    const struct ui_i18n *i18n, const char *key, const char **out_str);

/**
 * @brief Resolves `catalog_key` across `i18n`'s fallback chain and interpolates
 * `{{key}}` placeholders from `args` into `out_str` in one step.
 *
 * @param i18n Non-NULL i18n engine.
 * @param catalog_key Non-NULL, non-empty translation catalog key.
 * @param args Array of `num_args` key-value pairs (may be NULL when `num_args
 * == 0`).
 * @param num_args Number of elements in `args`.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_tr_interpolate(
    const struct ui_i18n *i18n, const char *catalog_key,
    const cfc_i18n_arg_t *args, size_t num_args, char *out_str, size_t out_len);

/**
 * @brief Formats a finite floating-point number with locale-appropriate
 * thousands grouping and decimal separators (`1,234.5` in `en-US`, `1.234,5` in
 * `de-DE`, `1 234,5` in `fr-FR`).
 *
 * @param i18n Non-NULL i18n engine.
 * @param value Finite numeric value.
 * @param decimals Decimal places in `[0, 12]`.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_OVERFLOW.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_format_number(const struct ui_i18n *i18n, double value, int decimals,
                      char *out_str, size_t out_len);

/**
 * @brief Formats a monetary amount according to the active locale and ISO 4217
 * currency code (`$9.99` in `en-US`, `9,99 €` in `de-DE`, `¥1,500` for `JPY`).
 *
 * @param i18n Non-NULL i18n engine.
 * @param amount Finite monetary amount.
 * @param currency_code Non-NULL 3-letter ISO 4217 currency code (e.g. `"USD"`).
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_OVERFLOW.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_format_currency(
    const struct ui_i18n *i18n, double amount, const char *currency_code,
    char *out_str, size_t out_len);

/**
 * @brief Formats a 64-bit UTC Unix timestamp in milliseconds using portable
 * Year-2038-proof civil calendar arithmetic (`%Y`, `%m`, `%d`, `%H`, `%I`,
 * `%p`, `%M`, `%S`, `%L`, `%%`, or NULL/`""` for locale default date format).
 *
 * @param i18n Non-NULL i18n engine.
 * @param epoch_ms Signed 64-bit milliseconds since `1970-01-01T00:00:00Z`.
 * @param pattern Optional format pattern string (NULL/`""` uses locale
 * default).
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT,
 * UI_ERROR_PARSE_FAILED, or UI_ERROR_OVERFLOW.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_format_date_utc(const struct ui_i18n *i18n, ui_int64 epoch_ms,
                        const char *pattern, char *out_str, size_t out_len);

/**
 * @brief Formats a UTC timestamp (`double` milliseconds since epoch) using a
 * non-NULL `format_str` pattern according to the active locale.
 *
 * @param i18n Non-NULL i18n engine.
 * @param timestamp_ms Finite timestamp in milliseconds since Unix epoch.
 * @param format_str Non-NULL strftime-compatible format string (pass `""` to
 * select the active locale's default date pattern).
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_i18n_format_date(const struct ui_i18n *i18n, double timestamp_ms,
                    const char *format_str, char *out_str, size_t out_len);

/**
 * @brief Selects the localized plural string across all 6 CLDR cardinal
 * categories (`zero`, `one`, `two`, `few`, `many`, `other`) for `i18n`'s active
 * locale and `count`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param count Signed item count.
 * @param forms Non-NULL 6-slot CLDR plural table (`forms->other` must be
 * non-NULL).
 * @param out_selected Non-NULL output receiving borrowed selected string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_pluralize_cldr(
    const struct ui_i18n *i18n, ui_int64 count,
    const cfc_i18n_plural_forms_t *forms, const char **out_selected);

/**
 * @brief Three-form (`zero`, `one`, `other`) CLDR-backed pluralizer writing the
 * selected string into `out_str`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param count Item count.
 * @param zero Non-NULL string for `0` items.
 * @param one Non-NULL string for CLDR `one` category.
 * @param other Non-NULL fallback string for other counts.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT, or
 * UI_ERROR_OVERFLOW.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_pluralize(
    const struct ui_i18n *i18n, int count, const char *zero, const char *one,
    const char *other, char *out_str, size_t out_len);

/**
 * @brief Interpolates `{{key}}` placeholders in `template_str` using parallel
 * `keys` and `values` arrays via `cfc_i18n_interpolate`.
 *
 * @param i18n Non-NULL i18n engine.
 * @param template_str Non-NULL UTF-8 template string.
 * @param keys Array of `count` key strings (may be NULL when `count == 0`).
 * @param values Array of `count` replacement value strings (may be NULL when
 * `count == 0`).
 * @param count Number of key-value pairs.
 * @param out_str Non-NULL destination character buffer.
 * @param out_len Capacity of `out_str` in bytes (including NUL).
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT,
 * UI_ERROR_PARSE_FAILED, UI_ERROR_OVERFLOW, or UI_ERROR_OUT_OF_MEMORY.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_i18n_interpolate(
    const struct ui_i18n *i18n, const char *template_str, const char **keys,
    const char **values, size_t count, char *out_str, size_t out_len);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_I18N_H */
