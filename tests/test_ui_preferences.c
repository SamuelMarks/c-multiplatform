/**
 * @file test_ui_preferences.c
 * @brief Exhaustive greatest.h unit tests for ui_preferences backed by
 * cfc_preferences_t (MEMORY, CFS_JSON, ROOM_SQLITE, WASM_STORAGE, reactive
 * observe_key signals, ChaCha20-HMAC-SHA256 secrets, and binary promises).
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "greatest.h"
#include "cfc/room_db.h"
#include "../include/ui_preferences.h"
#include "../src/ui_internal_mem.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

struct mock_wasm_kv {
  char stored[1024];
  int has_val;
  int fail_set;
};

static CFC_NO_DISCARD cfc_error_e mock_wasm_get(void *ctx,
                                                const char *storage_key,
                                                char **out_str) {
  struct mock_wasm_kv *kv = (struct mock_wasm_kv *)ctx;
  const char *uk = storage_key;
  storage_key = uk;
  if (!kv->has_val) {
    *out_str = NULL;
    return CFC_ERR_NOT_FOUND;
  }
  *out_str = C_MULTIPLATFORM_STRDUP(kv->stored);
  return *out_str ? CFC_OK : CFC_ERR_NOMEM;
}

static CFC_NO_DISCARD cfc_error_e mock_wasm_set(void *ctx,
                                                const char *storage_key,
                                                const char *value_str) {
  struct mock_wasm_kv *kv = (struct mock_wasm_kv *)ctx;
  const char *uk = storage_key;
  storage_key = uk;
  if (kv->fail_set) {
    return CFC_ERR_IO;
  }
#if defined(_MSC_VER)
  strncpy_s(kv->stored, sizeof(kv->stored), value_str, _TRUNCATE);
#else
  strncpy(kv->stored, value_str, sizeof(kv->stored) - 1);
  kv->stored[sizeof(kv->stored) - 1] = '\0';
#endif
  kv->has_val = 1;
  return CFC_OK;
}

static CFC_NO_DISCARD cfc_error_e mock_wasm_remove(void *ctx,
                                                   const char *storage_key) {
  struct mock_wasm_kv *kv = (struct mock_wasm_kv *)ctx;
  const char *uk = storage_key;
  storage_key = uk;
  kv->stored[0] = '\0';
  kv->has_val = 0;
  return CFC_OK;
}

TEST test_preferences_scalars_secrets_observe_and_promise(void) {
  struct ui_thread_pool *pool = NULL;
  struct ui_execution_context *ctx = NULL;
  struct ui_preferences *prefs = NULL;
  struct ui_promise *promise = NULL;
  enum ui_promise_state pstate = UI_PROMISE_PENDING;
  ui_signal_t *obs_i32 = NULL;
  ui_signal_t *obs_bool = NULL;
  ui_signal_t *obs_bool2 = NULL;
  ui_signal_t *obs_str = NULL;
  ui_signal_t *obs_bad = NULL;
  union ui_signal_payload def_val;
  union ui_signal_payload cur_val;
  unsigned char master_key[32];
  char *str_out = NULL;
  char *secret_out = NULL;
  void *bin_out = NULL;
  size_t bin_len = 0;
  ui_int32 i32_out = 0;
  ui_int64 i64_out = 0;
  double f64_out = 0.0;
  ui_bool_t b_out = UI_FALSE;
  ui_bool_t exists = UI_FALSE;
  cfc_preferences_t *cfc = NULL;
  size_t i;

  for (i = 0; i < sizeof(master_key); ++i) {
    master_key[i] = (unsigned char)(0xA0u + i);
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_create(1, &pool));
  ASSERT_EQ(UI_ERROR_NONE, ui_execution_context_create(&ctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_create(pool, ctx, &prefs));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_get_cfc(NULL, &cfc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_get_cfc(prefs, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_cfc(prefs, &cfc));
  ASSERT(cfc != NULL);

  /* Exhaustive NULL / missing argument checks across all functions */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_flush(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_string(NULL, "k", "v"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_string(NULL, "k", &str_out));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_set_int32(NULL, "k", 1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_int32(NULL, "k", &i32_out));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_int32(prefs, "k", NULL));
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_preferences_get_int32(prefs, "missing", &i32_out));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_int64(NULL, "k", (ui_int64)1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_int64(NULL, "k", &i64_out));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_int64(prefs, "k", NULL));
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_preferences_get_int64(prefs, "missing", &i64_out));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_float64(NULL, "k", 1.0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_float64(NULL, "k", &f64_out));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_bool(NULL, "k", UI_TRUE));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_bool(NULL, "k", &b_out));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_bool(prefs, "k", NULL));
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_preferences_get_bool(prefs, "missing", &b_out));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_binary(NULL, "k", "A", 1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_binary(NULL, "k", &bin_out, &bin_len));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_has_key(NULL, "k", &exists));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_has_key(prefs, "k", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_remove_key(NULL, "k"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_clear_all(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_encryption_key(NULL, master_key, 32));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_set_secret(NULL, "k", "sec"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_get_secret(NULL, "k", &secret_out));

  /* Native set_string & get_string succeed (no UI_ERROR_UNSUPPORTED!) */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_string(prefs, "theme", "material3-dark"));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_string(prefs, "theme", &str_out));
  ASSERT_STR_EQ("material3-dark", str_out);
  C_MULTIPLATFORM_FREE(str_out);
  str_out = NULL;

  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_preferences_get_string(prefs, "missing", &str_out));

  /* Typed int32, int64, float64, bool (TRUE & FALSE), binary */
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_int32(prefs, "zoom", 125));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_int32(prefs, "zoom", &i32_out));
  ASSERT_EQ(125, i32_out);

  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_int64(prefs, "epoch", (ui_int64)1700000000));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_int64(prefs, "epoch", &i64_out));
  ASSERT_EQ((ui_int64)1700000000, i64_out);

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_float64(prefs, "scale", 1.75));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_get_float64(prefs, "scale", &f64_out));
  ASSERT_IN_RANGE(1.75, f64_out, 0.0001);

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_bool(prefs, "rtl", UI_FALSE));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_bool(prefs, "rtl", &b_out));
  ASSERT_EQ(UI_FALSE, b_out);
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_bool(prefs, "rtl", UI_TRUE));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_bool(prefs, "rtl", &b_out));
  ASSERT_EQ(UI_TRUE, b_out);

  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_binary(prefs, "blob", "ABC\0DEF", 7));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_get_binary(prefs, "blob", &bin_out, &bin_len));
  ASSERT_EQ(7u, bin_len);
  ASSERT_EQ(0, memcmp(bin_out, "ABC\0DEF", 7));
  C_MULTIPLATFORM_FREE(bin_out);
  bin_out = NULL;

  /* Async binary save invalid args, OOM, set_binary error, and resolution */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_save_binary_async(NULL, "k", "H", 1, &promise));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_save_binary_async(prefs, NULL, "H", 1, &promise));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_save_binary_async(prefs, "k", NULL, 1, &promise));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_save_binary_async(prefs, "k", "H", 1, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_save_binary_async(prefs, "", "H", 1, &promise));
  ASSERT_EQ(NULL, promise);
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_preferences_save_binary_async(
                                        prefs, "async_blob", "H", 1, &promise));
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(NULL, promise);

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_save_binary_async(
                               prefs, "async_blob", "HELLO", 5, &promise));
  ASSERT_EQ(UI_ERROR_NONE, ui_promise_get_state(promise, &pstate));
  ASSERT_EQ(UI_PROMISE_FULFILLED, pstate);
  ASSERT_EQ(UI_ERROR_NONE, ui_promise_destroy(promise));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_get_binary(prefs, "async_blob", &bin_out, &bin_len));
  ASSERT_EQ(5u, bin_len);
  ASSERT_EQ(0, memcmp(bin_out, "HELLO", 5));
  C_MULTIPLATFORM_FREE(bin_out);

  /* Reactive observe_key signals + invalid/conflict cases */
  def_val.int_val = 100;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_observe_key(NULL, prefs, "zoom", def_val,
                                       UI_SIGNAL_TYPE_INT32, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_observe_key(NULL, NULL, "zoom", def_val,
                                       UI_SIGNAL_TYPE_INT32, &obs_bad));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_observe_key(NULL, prefs, "zoom", def_val,
                                       UI_SIGNAL_TYPE_FLOAT32, &obs_bad));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_observe_key(NULL, prefs, "zoom", def_val,
                                       UI_SIGNAL_TYPE_INT32, &obs_i32));
  ASSERT_EQ(UI_ERROR_CONFLICT,
            ui_preferences_observe_key(NULL, prefs, "zoom", def_val,
                                       UI_SIGNAL_TYPE_BOOL, &obs_bad));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(obs_i32, &cur_val));
  ASSERT_EQ(125, cur_val.int_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_int32(prefs, "zoom", 150));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(obs_i32, &cur_val));
  ASSERT_EQ(150, cur_val.int_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_remove_key(prefs, "zoom"));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(obs_i32, &cur_val));
  ASSERT_EQ(100, cur_val.int_val);

  def_val.bool_val = UI_FALSE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_observe_key(NULL, prefs, "rtl", def_val,
                                       UI_SIGNAL_TYPE_BOOL, &obs_bool));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(obs_bool, &cur_val));
  ASSERT_EQ(UI_TRUE, cur_val.bool_val);

  def_val.bool_val = UI_TRUE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_observe_key(NULL, prefs, "unset_bool", def_val,
                                       UI_SIGNAL_TYPE_BOOL, &obs_bool2));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(obs_bool2, &cur_val));
  ASSERT_EQ(UI_TRUE, cur_val.bool_val);

  def_val.ptr_val = (void *)"light";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_observe_key(NULL, prefs, "theme", def_val,
                                       UI_SIGNAL_TYPE_POINTER, &obs_str));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(obs_str, &cur_val));
  ASSERT_STR_EQ("material3-dark", (const char *)cur_val.ptr_val);

  /* ChaCha20-HMAC-SHA256 encrypted secrets */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_encryption_key(prefs, master_key, 32));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_secret(prefs, "oauth_refresh",
                                      "rt_super_secret_token_2026"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_has_key(prefs, "oauth_refresh", &exists));
  ASSERT_EQ(UI_TRUE, exists);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_get_secret(prefs, "oauth_refresh", &secret_out));
  ASSERT_STR_EQ("rt_super_secret_token_2026", secret_out);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_secure_zero(secret_out, strlen(secret_out)));
  C_MULTIPLATFORM_FREE(secret_out);

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_clear_all(prefs));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_has_key(prefs, "oauth_refresh", &exists));
  ASSERT_EQ(UI_FALSE, exists);
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_flush(prefs));

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(obs_i32));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(obs_bool));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(obs_bool2));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(obs_str));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));
  ASSERT_EQ(UI_ERROR_NONE, ui_execution_context_destroy(ctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_thread_pool_destroy(pool));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_preferences_persistent_backends_and_oom(void) {
  const char *json_path = "test_ui_prefs_store.json";
  struct ui_preferences *prefs = NULL;
  cfc_room_db_t *room_db = NULL;
  cfc_wasm_storage_vtable_t wasm_vt;
  struct mock_wasm_kv wasm_kv;
  unsigned char master_key[32];
  char *val = NULL;
  ui_int32 num = 0;
  ui_error_t rc;
  int step;

  memset(master_key, 0x42, sizeof(master_key));
  remove(json_path);

  /* 1. CFS_JSON persistent backend round-trip */
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_open_with_backend(
                               NULL, NULL, UI_PREFS_BACKEND_CFS_JSON, json_path,
                               NULL, UI_TRUE, NULL, &prefs));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_encryption_key(prefs, master_key, 32));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_string(prefs, "locale", "fr-FR"));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_secret(prefs, "api_key", "sk_live_999"));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));

  prefs = NULL;
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_open_with_backend(
                               NULL, NULL, UI_PREFS_BACKEND_CFS_JSON, json_path,
                               NULL, UI_TRUE, NULL, &prefs));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_encryption_key(prefs, master_key, 32));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_string(prefs, "locale", &val));
  ASSERT_STR_EQ("fr-FR", val);
  C_MULTIPLATFORM_FREE(val);
  val = NULL;
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_secret(prefs, "api_key", &val));
  ASSERT_STR_EQ("sk_live_999", val);
  C_MULTIPLATFORM_FREE(val);
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));
  remove(json_path);

  /* 2. ROOM_SQLITE backend round-trip */
  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(CFC_OK, cfc_room_db_open_sqlite(":memory:", &room_db));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_open_with_backend(
                               NULL, NULL, UI_PREFS_BACKEND_ROOM_SQLITE, NULL,
                               room_db, UI_TRUE, NULL, &prefs));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_set_int32(prefs, "runs", 42));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_open_with_backend(
                               NULL, NULL, UI_PREFS_BACKEND_ROOM_SQLITE, NULL,
                               room_db, UI_TRUE, NULL, &prefs));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_int32(prefs, "runs", &num));
  ASSERT_EQ(42, num);
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));
  ASSERT_EQ(CFC_OK, cfc_room_db_close(&room_db));

  /* 3. WASM_STORAGE vtable backend round-trip + dirty close IO error */
  memset(&wasm_kv, 0, sizeof(wasm_kv));
  memset(&wasm_vt, 0, sizeof(wasm_vt));
  wasm_vt.ctx = &wasm_kv;
  wasm_vt.get_item_fn = mock_wasm_get;
  wasm_vt.set_item_fn = mock_wasm_set;
  wasm_vt.remove_item_fn = mock_wasm_remove;

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_open_with_backend(
                               NULL, NULL, UI_PREFS_BACKEND_WASM_STORAGE,
                               "ui_ns", NULL, UI_TRUE, &wasm_vt, &prefs));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_string(prefs, "web_token", "wasm_ok"));
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));

  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_open_with_backend(
                               NULL, NULL, UI_PREFS_BACKEND_WASM_STORAGE,
                               "ui_ns", NULL, UI_FALSE, &wasm_vt, &prefs));
  val = NULL;
  ASSERT_EQ(UI_ERROR_NONE, ui_preferences_get_string(prefs, "web_token", &val));
  ASSERT_STR_EQ("wasm_ok", val);
  C_MULTIPLATFORM_FREE(val);

  ASSERT_EQ(UI_ERROR_NONE,
            ui_preferences_set_string(prefs, "dirty_key", "dirty_val"));
  wasm_kv.fail_set = 1;
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_preferences_destroy(prefs));
  wasm_kv.fail_set = 0;

  /* 4. Null checks & OOM sweep (including graph lazy-init OOM) */
  ASSERT_EQ(
      UI_ERROR_INVALID_ARGUMENT,
      ui_preferences_create(NULL, (struct ui_execution_context *)1, &prefs));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_create((struct ui_thread_pool *)1, NULL, &prefs));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_create((struct ui_thread_pool *)1,
                                  (struct ui_execution_context *)1, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_preferences_open_with_backend(
                                           NULL, NULL, UI_PREFS_BACKEND_MEMORY,
                                           NULL, NULL, UI_TRUE, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_open_with_backend(
                NULL, NULL, (enum ui_preferences_backend) - 1, NULL, NULL,
                UI_TRUE, NULL, &prefs));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_open_with_backend(
                NULL, NULL, (enum ui_preferences_backend)99, NULL, NULL,
                UI_TRUE, NULL, &prefs));
  /* Valid backend with missing required file_path exercises
   * cfc_preferences_open failure rollback */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_preferences_open_with_backend(NULL, NULL,
                                             UI_PREFS_BACKEND_CFS_JSON, NULL,
                                             NULL, UI_TRUE, NULL, &prefs));

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  for (step = 0; step <= 5; ++step) {
    prefs = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_preferences_open_with_backend(NULL, NULL, UI_PREFS_BACKEND_MEMORY,
                                          NULL, NULL, UI_TRUE, NULL, &prefs);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_preferences_destroy(prefs));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  PASS();
}

SUITE(ui_preferences_suite) {
  RUN_TEST(test_preferences_scalars_secrets_observe_and_promise);
  RUN_TEST(test_preferences_persistent_backends_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_preferences_suite);
  GREATEST_MAIN_END();
}
