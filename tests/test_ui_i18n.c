/**
 * @file test_ui_i18n.c
 * @brief Unit tests for `ui_i18n` backed by `cfc_i18n_t` (`cdd-c` flat/nested
 * JSON catalogs, locale fallback chains, reactive `rtl_signal` ->
 * `ui_bidi_manager` -> CSS logical layout direction, CLDR 6-category
 * pluralization, locale-aware number/currency/64-bit-UTC-date formatters,
 * `{{key}}` interpolation, and OOM coverage).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "ui_bidi_manager.h"
#include "ui_css_logical.h"
#include "ui_dom_node.h"
#include "ui_error.h"
#include "ui_i18n.h"
#include "ui_signal.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
#endif

static int g_fail_bound_loc_dest = 0;

static ui_error_t bound_loc_dest_fn(union ui_signal_payload payload) {
  if (payload.ptr_val == (void *)1) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_fail_bound_loc_dest) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  return UI_ERROR_NONE;
}

TEST test_i18n_invalid_args_and_oom(void) {
  struct ui_i18n *i18n = NULL;
  const char *loc = NULL;
  cfc_i18n_t *cfc_ptr = NULL;
  cfc_signal_t *rtl_sig = NULL;
  ui_bool_t is_rtl = UI_FALSE;
  char buf[64];
  cfc_i18n_plural_forms_t forms;

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_create(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_destroy(NULL));

#ifdef UI_TEST_MOCK_ALLOC
  {
    int step;
    for (step = 0; step < 32; ++step) {
      ui_error_t rc;
      i18n = NULL;
      g_malloc_fail_countdown = step;
      rc = ui_i18n_create(&i18n);
      g_malloc_fail_countdown = -1;
      if (rc == UI_ERROR_NONE) {
        ASSERT(i18n != NULL);
        ASSERT_EQ(UI_ERROR_NONE, ui_i18n_destroy(i18n));
        break;
      }
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
      ASSERT(i18n == NULL);
    }
  }
#endif

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_create(&i18n));
  ASSERT(i18n != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_cfc(NULL, &cfc_ptr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_cfc(i18n, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_set_locale(NULL, "en-US"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_set_locale(i18n, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_set_locale(i18n, ""));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_locale(NULL, &loc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_locale(i18n, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_set_fallback_locale(NULL, "en"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_fallback_locale(NULL, &loc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_fallback_locale(i18n, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_is_rtl(NULL, &is_rtl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_is_rtl(i18n, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_is_rtl_locale(NULL, &is_rtl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_is_rtl_locale("ar", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_rtl_signal(NULL, &rtl_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_rtl_signal(i18n, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_bind_locale_signal(NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_bind_locale_signal(i18n, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_set(NULL, "en", "k", "v"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_load_catalog_json(NULL, "en", "{}"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_load_catalog_file(NULL, "en", "missing.json"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get(NULL, "k", &loc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_i18n_get_or_key(NULL, "k", &loc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_tr_interpolate(NULL, "k", NULL, 0, buf, sizeof(buf)));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_number(NULL, 1.0, 1, buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_number(i18n, 1.0, 1, NULL, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_number(i18n, 1.0, 1, buf, 0));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_currency(NULL, 1.0, "USD", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_currency(i18n, 1.0, NULL, buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_currency(i18n, 1.0, "USD", NULL, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_currency(i18n, 1.0, "USD", buf, 0));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date_utc(NULL, 0, "%Y", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date_utc(i18n, 0, "%Y", NULL, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date_utc(i18n, 0, "%Y", buf, 0));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date(NULL, 1000.0, "%Y", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date(i18n, 1000.0, NULL, buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date(i18n, 1000.0, "%Y", NULL, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date(i18n, 1000.0, "%Y", buf, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date(i18n, 1.0e25, "%Y", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_format_date(i18n, -1.0e25, "%Y", buf, sizeof(buf)));
  {
    volatile double zero_num = 0.0;
    volatile double zero_den = 0.0;
    double nan_d = zero_num;
    nan_d = nan_d / zero_den;
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
              ui_i18n_format_date(i18n, nan_d, "%Y", buf, sizeof(buf)));
  }

  memset(&forms, 0, sizeof(forms));
  forms.other = "items";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize_cldr(NULL, 1, &forms, &loc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize_cldr(i18n, 1, NULL, &loc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize_cldr(i18n, 1, &forms, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize(NULL, 1, "z", "o", "m", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize(i18n, 1, NULL, "o", "m", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize(i18n, 1, "z", NULL, "m", buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize(i18n, 1, "z", "o", NULL, buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize(i18n, 1, "z", "o", "m", NULL, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_pluralize(i18n, 1, "z", "o", "m", buf, 0));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_interpolate(NULL, "tpl", NULL, NULL, 0, buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_interpolate(i18n, NULL, NULL, NULL, 0, buf, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_interpolate(i18n, "tpl", NULL, NULL, 0, NULL, sizeof(buf)));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_interpolate(i18n, "tpl", NULL, NULL, 0, buf, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_interpolate(i18n, "tpl", NULL, NULL, 1, buf, sizeof(buf)));
  {
    const char *one_key[1] = {"k"};
    ASSERT_EQ(
        UI_ERROR_INVALID_ARGUMENT,
        ui_i18n_interpolate(i18n, "tpl", one_key, NULL, 1, buf, sizeof(buf)));
  }
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_interpolate(i18n, "NoArgs", NULL, NULL, 0,
                                               buf, sizeof(buf)));
  ASSERT_STR_EQ("NoArgs", buf);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_destroy(i18n));
  PASS();
}

TEST test_i18n_reactive_rtl_bidi_and_css_logical(void) {
  struct ui_i18n *i18n = NULL;
  cfc_i18n_t *cfc = NULL;
  cfc_signal_t *rtl_sig = NULL;
  ui_signal_t *loc_ui_sig = NULL;
  union ui_signal_payload pay;
  struct ui_dom_node *root = NULL;
  const char *loc = NULL;
  const char *attr = NULL;
  ui_bool_t is_rtl = UI_FALSE;
  enum ui_bidi_direction bidi_dir = UI_BIDI_DIR_LTR;
  enum ui_css_direction css_dir = UI_CSS_DIRECTION_LTR;
  enum ui_css_physical_edge phys_edge = UI_CSS_PHYSICAL_EDGE_TOP;

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_bind_root_node(root));

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_create(&i18n));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get_cfc(i18n, &cfc));
  ASSERT(cfc != NULL);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get_rtl_signal(i18n, &rtl_sig));
  ASSERT(rtl_sig != NULL);

  memset(&pay, 0, sizeof(pay));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, pay, UI_SIGNAL_TYPE_POINTER, NULL,
                             bound_loc_dest_fn, UI_SIGNAL_MODE_SINGLE_THREADED,
                             &loc_ui_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_i18n_bind_locale_signal(NULL, loc_ui_sig));
  /* Failing ui_signal_set during bind_locale_signal leaves signal unbound */
  g_fail_bound_loc_dest = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_i18n_bind_locale_signal(i18n, loc_ui_sig));
  g_fail_bound_loc_dest = 0;
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_bind_locale_signal(i18n, loc_ui_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(loc_ui_sig, &pay));
  ASSERT_STR_EQ("en-US", (const char *)pay.ptr_val);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_is_rtl(i18n, &is_rtl));
  ASSERT_EQ(UI_FALSE, is_rtl);

  /* Bound signal error percolation inside locale_sync_effect_cb */
  g_fail_bound_loc_dest = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_i18n_set_locale(i18n, "es-ES"));
  g_fail_bound_loc_dest = 0;

  /* Switch to RTL locales and verify reactive ui_bidi_manager + CSS logical */
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "ar-SA"));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get_locale(i18n, &loc));
  ASSERT_STR_EQ("ar-SA", loc);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_is_rtl(i18n, &is_rtl));
  ASSERT_EQ(UI_TRUE, is_rtl);
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&bidi_dir));
  ASSERT_EQ(UI_BIDI_DIR_RTL, bidi_dir);
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_css_direction(&css_dir));
  ASSERT_EQ(UI_CSS_DIRECTION_RTL, css_dir);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_css_logical_to_physical_edge(UI_CSS_LOGICAL_EDGE_INLINE_START,
                                            UI_CSS_WRITING_MODE_HORIZONTAL_TB,
                                            css_dir, &phys_edge));
  ASSERT_EQ(UI_CSS_PHYSICAL_EDGE_RIGHT, phys_edge);
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_get_attribute(root, "dir", &attr));
  ASSERT_STR_EQ("rtl", attr);
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_get_attribute(root, "direction", &attr));
  ASSERT_STR_EQ("rtl", attr);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(loc_ui_sig, &pay));
  ASSERT_STR_EQ("ar-SA", (const char *)pay.ptr_val);

  /* Direct mutation on underlying cfc_i18n_t ALSO drives ui_bidi_manager and
   * bound ui_signal_t purely via reactive cfc_effect_t! */
  ASSERT_EQ(CFC_OK, cfc_i18n_set_locale(cfc, "de-DE"));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&bidi_dir));
  ASSERT_EQ(UI_BIDI_DIR_LTR, bidi_dir);
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_get_attribute(root, "dir", &attr));
  ASSERT_STR_EQ("ltr", attr);
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(loc_ui_sig, &pay));
  ASSERT_STR_EQ("de-DE", (const char *)pay.ptr_val);

  /* Test other RTL languages and BCP-47 script overrides */
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "fa-IR"));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&bidi_dir));
  ASSERT_EQ(UI_BIDI_DIR_RTL, bidi_dir);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "ur-PK"));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&bidi_dir));
  ASSERT_EQ(UI_BIDI_DIR_RTL, bidi_dir);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "he-IL"));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&bidi_dir));
  ASSERT_EQ(UI_BIDI_DIR_RTL, bidi_dir);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_is_rtl_locale("az-Arab", &is_rtl));
  ASSERT_EQ(UI_TRUE, is_rtl);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_is_rtl_locale("ku-Latn", &is_rtl));
  ASSERT_EQ(UI_FALSE, is_rtl);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "en-US"));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_bind_root_node(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(root));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(loc_ui_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_destroy(i18n));
  PASS();
}

TEST test_i18n_cdd_json_catalogs_and_fallback_chains(void) {
  struct ui_i18n *i18n = NULL;
  const char *str = NULL;
  const char *fb = NULL;
  char buf[128];
  cfc_i18n_arg_t args[2];
  FILE *fp = NULL;
  const char *tmp_file = "test_ui_i18n_catalog_tmp.json";

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_create(&i18n));

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get_fallback_locale(i18n, &fb));
  ASSERT_STR_EQ("en", fb);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_fallback_locale(i18n, "en-US"));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get_fallback_locale(i18n, &fb));
  ASSERT_STR_EQ("en-US", fb);

  /* Load nested + flat JSON catalogs via cdd-c */
  ASSERT_EQ(UI_ERROR_PARSE_FAILED,
            ui_i18n_load_catalog_json(i18n, "en", "{malformed"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_load_catalog_json(
                i18n, "en",
                "{\"app\": {\"title\": \"Global App\", \"greet\": \"Hello "
                "{{user}}!\"}, \"common.cancel\": \"Cancel\"}"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_load_catalog_json(
                i18n, "fr",
                "{\"app\": {\"title\": \"Application\", \"greet\": \"Bonjour "
                "{{user}} !\"}}"));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set(i18n, "fr-CA", "app.region", "Quebec"));

  /* Disk catalog file loading via c-fs + cdd-c */
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_i18n_load_catalog_file(i18n, "de", "nonexistent_i18n_cat.json"));
#if defined(_MSC_VER)
  if (fopen_s(&fp, tmp_file, "wb") != 0) {
    fp = NULL;
  }
#else
  fp = fopen(tmp_file, "wb");
#endif
  ASSERT(fp != NULL);
  fputs("{\"app\": {\"title\": \"Anwendung\"}}", fp);
  fclose(fp);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_load_catalog_file(i18n, "de", tmp_file));
  remove(tmp_file);

  /* Fallback chain: fr-CA -> fr -> en-US -> en */
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "fr-CA"));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get(i18n, "app.region", &str));
  ASSERT_STR_EQ("Quebec", str);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get(i18n, "app.title", &str));
  ASSERT_STR_EQ("Application", str);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get(i18n, "common.cancel", &str));
  ASSERT_STR_EQ("Cancel", str);

  /* Missing key behavior */
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_i18n_get(i18n, "missing.key", &str));
  ASSERT_STR_EQ("missing.key", str);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get_or_key(i18n, "missing.key", &str));
  ASSERT_STR_EQ("missing.key", str);

  /* Combined catalog lookup + template interpolation */
  args[0].key = "user";
  args[0].value = "Amelie";
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_tr_interpolate(i18n, "app.greet", args, 1u,
                                                  buf, sizeof(buf)));
  ASSERT_STR_EQ("Bonjour Amelie !", buf);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "de-DE"));
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_get(i18n, "app.title", &str));
  ASSERT_STR_EQ("Anwendung", str);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_destroy(i18n));
  PASS();
}

TEST test_i18n_formatters_pluralization_and_interpolation(void) {
  struct ui_i18n *i18n = NULL;
  char buf[128];
  const char *sel = NULL;
  cfc_i18n_plural_forms_t ar_forms;
  const char *keys[2] = {"name", "count"};
  const char *vals[2] = {"World", "10"};
  const char *many_keys[18];
  const char *many_vals[18];
  size_t k;

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_create(&i18n));

  /* Locale-aware number & currency formatting (en-US vs de-DE vs ja-JP) */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_number(i18n, 1234.56, 1, buf, sizeof(buf)));
  ASSERT_STR_EQ("1,234.6", buf);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_currency(i18n, 9.99, "USD", buf, sizeof(buf)));
  ASSERT_STR_EQ("$9.99", buf);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_currency(i18n, 42.5, "CHF", buf, sizeof(buf)));
  ASSERT_STR_EQ("CHF 42.50", buf);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "de-DE"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_number(i18n, 1234.56, 2, buf, sizeof(buf)));
  ASSERT_STR_EQ("1.234,56", buf);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_currency(i18n, 9.99, "EUR", buf, sizeof(buf)));
  ASSERT_STR_EQ("9,99 \xE2\x82\xAC", buf);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "ja-JP"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_currency(i18n, 1500.0, "JPY", buf, sizeof(buf)));
  ASSERT_STR_EQ("\xC2\xA5"
                "1,500",
                buf);

  /* 64-bit Year-2038-proof UTC date formatting (2050-06-15T14:30:45.123Z =
   * 2538916245123 ms) */
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "en-US"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_date_utc(i18n,
                                    ((ui_int64)2538916L * (ui_int64)1000000L) +
                                        (ui_int64)245123L,
                                    "%Y-%m-%d %H:%M:%S.%L", buf, sizeof(buf)));
  ASSERT_STR_EQ("2050-06-15 14:30:45.123", buf);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_format_date(i18n, 0.0, "%Y-%m-%d", buf, sizeof(buf)));
  ASSERT_STR_EQ("1970-01-01", buf);

  /* 3-form & 6-category CLDR pluralization */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_pluralize(i18n, 0, "No items", "One item", "Multiple items",
                              buf, sizeof(buf)));
  ASSERT_STR_EQ("No items", buf);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_pluralize(i18n, 1, "No items", "One item", "Multiple items",
                              buf, sizeof(buf)));
  ASSERT_STR_EQ("One item", buf);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_pluralize(i18n, 5, "No items", "One item", "Multiple items",
                              buf, sizeof(buf)));
  ASSERT_STR_EQ("Multiple items", buf);

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "ar-SA"));
  ar_forms.zero = "ar_zero";
  ar_forms.one = "ar_one";
  ar_forms.two = "ar_two";
  ar_forms.few = "ar_few";
  ar_forms.many = "ar_many";
  ar_forms.other = "ar_other";
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_pluralize_cldr(i18n, 0, &ar_forms, &sel));
  ASSERT_STR_EQ("ar_zero", sel);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_pluralize_cldr(i18n, 2, &ar_forms, &sel));
  ASSERT_STR_EQ("ar_two", sel);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_pluralize_cldr(i18n, 5, &ar_forms, &sel));
  ASSERT_STR_EQ("ar_few", sel);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_pluralize_cldr(i18n, 25, &ar_forms, &sel));
  ASSERT_STR_EQ("ar_many", sel);
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_pluralize_cldr(i18n, 100, &ar_forms, &sel));
  ASSERT_STR_EQ("ar_other", sel);

  /* Template interpolation (stack args, >16 heap args, OOM, parse & overflow)
   */
  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_set_locale(i18n, "en-US"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_interpolate(i18n,
                                "Hello {{name}}! You have {{count}} messages.",
                                keys, vals, 2u, buf, sizeof(buf)));
  ASSERT_STR_EQ("Hello World! You have 10 messages.", buf);

  /* Unknown placeholder preserved, single '{' literal, unclosed '{{' parse err
   */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_interpolate(i18n, "Literal { and {{unknown}}", keys, vals,
                                2u, buf, sizeof(buf)));
  ASSERT_STR_EQ("Literal { and {{unknown}}", buf);
  ASSERT_EQ(UI_ERROR_PARSE_FAILED,
            ui_i18n_interpolate(i18n, "Unclosed {{token", keys, vals, 2u, buf,
                                sizeof(buf)));
  ASSERT_EQ(UI_ERROR_OVERFLOW, ui_i18n_interpolate(i18n, "Hello {{name}}!",
                                                   keys, vals, 2u, buf, 6u));

  for (k = 0u; k < 18u; ++k) {
    many_keys[k] = (k == 17u) ? "target" : "unused";
    many_vals[k] = (k == 17u) ? "OK18" : "x";
  }
#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_i18n_interpolate(i18n, "Val={{target}}", many_keys, many_vals,
                                18u, buf, sizeof(buf)));
  g_malloc_fail_countdown = -1;
#endif
  ASSERT_EQ(UI_ERROR_NONE,
            ui_i18n_interpolate(i18n, "Val={{target}}", many_keys, many_vals,
                                18u, buf, sizeof(buf)));
  ASSERT_STR_EQ("Val=OK18", buf);
  ASSERT_EQ(UI_ERROR_OVERFLOW,
            ui_i18n_interpolate(i18n, "Val={{target}}", many_keys, many_vals,
                                18u, buf, 4u));

  ASSERT_EQ(UI_ERROR_NONE, ui_i18n_destroy(i18n));
  PASS();
}

SUITE(ui_i18n_suite) {
  RUN_TEST(test_i18n_invalid_args_and_oom);
  RUN_TEST(test_i18n_reactive_rtl_bidi_and_css_logical);
  RUN_TEST(test_i18n_cdd_json_catalogs_and_fallback_chains);
  RUN_TEST(test_i18n_formatters_pluralization_and_interpolation);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_i18n_suite);
  GREATEST_MAIN_END();
}
