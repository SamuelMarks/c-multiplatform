/**
 * @file ui_preferences.c
 * @brief Cross-platform typed preferences, reactive key observation, and
 * ChaCha20-HMAC-SHA256 encrypted secrets backed by c-frontend-core
 * (cfc/preferences.h).
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_preferences.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_preferences
 * @brief Thin adapter wrapping cfc_preferences_t along with optional UI thread
 * pool and execution context references.
 */
struct ui_preferences {
  cfc_preferences_t *cfc;      /**< Underlying c-frontend-core datastore. */
  struct ui_thread_pool *pool; /**< Optional thread pool reference. */
  struct ui_execution_context *ctx; /**< Optional execution context. */
};

/**
 * @brief Opens a preferences & encrypted secret datastore with an explicit
 * persistence backend.
 *
 * @param pool Optional thread pool.
 * @param ctx Optional execution context.
 * @param backend Selected persistence backend.
 * @param file_path Target JSON/SQLite file path or WASM namespace key.
 * @param room_db Optional borrowed `cfc_room_db_t *` for `ROOM_SQLITE`.
 * @param auto_flush Non-zero (`UI_TRUE`) to auto-flush on every mutation.
 * @param wasm_vtable Optional custom storage bridge for `WASM_STORAGE`.
 * @param out_prefs Non-NULL output pointer receiving opened handle.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
ui_error_t ui_preferences_open_with_backend(
    struct ui_thread_pool *pool, struct ui_execution_context *ctx,
    enum ui_preferences_backend backend, const char *file_path,
    struct cfc_room_db *room_db, ui_bool_t auto_flush,
    const cfc_wasm_storage_vtable_t *wasm_vtable,
    struct ui_preferences **out_prefs) {
  cfc_signal_graph_t *graph = NULL;
  cfc_preferences_config_t cfg;
  struct ui_preferences *prefs = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_prefs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_prefs = NULL;

  if ((int)backend < (int)UI_PREFS_BACKEND_MEMORY ||
      (int)backend > (int)UI_PREFS_BACKEND_WASM_STORAGE) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  prefs = (struct ui_preferences *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_preferences));
  if (!prefs) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(prefs, 0, sizeof(*prefs));
  prefs->pool = pool;
  prefs->ctx = ctx;

  memset(&cfg, 0, sizeof(cfg));
  cfg.backend = (cfc_preferences_backend_e)backend;
  cfg.file_path = file_path;
  cfg.room_db = room_db;
  cfg.auto_flush = (auto_flush != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  cfg.allocator = &g_ui_cfc_allocator;
  cfg.signal_graph = graph;
  cfg.wasm_vtable = wasm_vtable;

  rc = ui_error_map_cfc(cfc_preferences_open(&cfg, &prefs->cfc));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_prefs = prefs;
  prefs = NULL;

cleanup:
  if (prefs != NULL) {
    C_MULTIPLATFORM_FREE(prefs);
  }
  return rc;
}

/**
 * @brief Creates a new preferences manager backed by `cfc_preferences_t`.
 *
 * @param pool Non-NULL thread pool for background operations.
 * @param ctx Non-NULL execution context for resolving promises.
 * @param out_prefs Non-NULL output pointer receiving created handle.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_create(struct ui_thread_pool *pool,
                                 struct ui_execution_context *ctx,
                                 struct ui_preferences **out_prefs) {
  enum ui_preferences_backend default_backend;

  if (!pool || !ctx || !out_prefs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(__EMSCRIPTEN__)
  default_backend = UI_PREFS_BACKEND_WASM_STORAGE;
#else
  default_backend = UI_PREFS_BACKEND_MEMORY;
#endif

  return ui_preferences_open_with_backend(pool, ctx, default_backend, NULL,
                                          NULL, UI_TRUE, NULL, out_prefs);
}

/**
 * @brief Explicitly flushes all in-memory preferences and secrets to storage.
 *
 * @param prefs Non-NULL preferences manager.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_flush(struct ui_preferences *prefs) {
  return ui_error_map_cfc(cfc_preferences_flush(prefs ? prefs->cfc : NULL));
}

/**
 * @brief Flushes unpersisted changes, destroys owned signals, scrubs secrets,
 * and frees `prefs`.
 *
 * @param prefs Preferences manager to destroy.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_destroy(struct ui_preferences *prefs) {
  cfc_error_e cfc_rc;

  if (!prefs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_preferences_close(&prefs->cfc);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(prefs);
    return ui_error_map_cfc(cfc_rc);
  }
  C_MULTIPLATFORM_FREE(prefs);
  return UI_ERROR_NONE;
}

/**
 * @brief Sets a string value for `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty key string.
 * @param value Non-NULL UTF-8 string value.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_string(struct ui_preferences *prefs,
                                     const char *key, const char *value) {
  return ui_error_map_cfc(
      cfc_preferences_set_string(prefs ? prefs->cfc : NULL, key, value));
}

/**
 * @brief Gets a heap-allocated string value for `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty key string.
 * @param out_value Non-NULL output receiving allocated string copy.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_get_string(struct ui_preferences *prefs,
                                     const char *key, char **out_value) {
  return ui_error_map_cfc(
      cfc_preferences_get_string(prefs ? prefs->cfc : NULL, key, out_value));
}

/**
 * @brief Stores a signed 32-bit integer preference under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Signed 32-bit integer value.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_int32(struct ui_preferences *prefs,
                                    const char *key, ui_int32 value) {
  return ui_error_map_cfc(cfc_preferences_set_int32(prefs ? prefs->cfc : NULL,
                                                    key, (int32_t)value));
}

/**
 * @brief Reads a signed 32-bit integer preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_get_int32(const struct ui_preferences *prefs,
                                    const char *key, ui_int32 *out_value) {
  int32_t val = 0;
  cfc_error_e cfc_rc;

  if (!out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_preferences_get_int32(prefs ? prefs->cfc : NULL, key, &val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_value = (ui_int32)val;
  return UI_ERROR_NONE;
}

/**
 * @brief Stores a signed 64-bit integer preference under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Signed 64-bit integer value.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_int64(struct ui_preferences *prefs,
                                    const char *key, ui_int64 value) {
  return ui_error_map_cfc(cfc_preferences_set_int64(prefs ? prefs->cfc : NULL,
                                                    key, (int64_t)value));
}

/**
 * @brief Reads a signed 64-bit integer preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_get_int64(const struct ui_preferences *prefs,
                                    const char *key, ui_int64 *out_value) {
  int64_t val = 0;
  cfc_error_e cfc_rc;

  if (!out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_preferences_get_int64(prefs ? prefs->cfc : NULL, key, &val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_value = (ui_int64)val;
  return UI_ERROR_NONE;
}

/**
 * @brief Stores a double-precision float preference under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Double value.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_float64(struct ui_preferences *prefs,
                                      const char *key, double value) {
  return ui_error_map_cfc(
      cfc_preferences_set_float64(prefs ? prefs->cfc : NULL, key, value));
}

/**
 * @brief Reads a double-precision float preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_get_float64(const struct ui_preferences *prefs,
                                      const char *key, double *out_value) {
  return ui_error_map_cfc(
      cfc_preferences_get_float64(prefs ? prefs->cfc : NULL, key, out_value));
}

/**
 * @brief Stores a boolean preference (`UI_TRUE` / `UI_FALSE`) under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Boolean value.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_bool(struct ui_preferences *prefs,
                                   const char *key, ui_bool_t value) {
  return ui_error_map_cfc(
      cfc_preferences_set_bool(prefs ? prefs->cfc : NULL, key,
                               (value != UI_FALSE) ? CFC_TRUE : CFC_FALSE));
}

/**
 * @brief Reads a boolean preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_get_bool(const struct ui_preferences *prefs,
                                   const char *key, ui_bool_t *out_value) {
  cfc_bool_e val = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_preferences_get_bool(prefs ? prefs->cfc : NULL, key, &val);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_value = (val != CFC_FALSE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Stores a binary byte buffer under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param data Pointer to `length` bytes (may be NULL when `length == 0`).
 * @param length Number of bytes.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_binary(struct ui_preferences *prefs,
                                     const char *key, const void *data,
                                     size_t length) {
  return ui_error_map_cfc(
      cfc_preferences_set_binary(prefs ? prefs->cfc : NULL, key, data, length));
}

/**
 * @brief Reads a heap-allocated copy of a binary blob stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_data Non-NULL output receiving allocated byte buffer (or NULL).
 * @param out_length Non-NULL output receiving byte length.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_get_binary(const struct ui_preferences *prefs,
                                     const char *key, void **out_data,
                                     size_t *out_length) {
  return ui_error_map_cfc(cfc_preferences_get_binary(
      prefs ? prefs->cfc : NULL, key, out_data, out_length));
}

/**
 * @brief Checks whether `key` exists in `prefs`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_exists Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_preferences_has_key(const struct ui_preferences *prefs,
                                  const char *key, ui_bool_t *out_exists) {
  cfc_bool_e exists = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_exists) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_preferences_has_key(prefs ? prefs->cfc : NULL, key, &exists);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_exists = (exists != CFC_FALSE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Removes `key` from `prefs`, resetting any active `observe_key` signal.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t ui_preferences_remove_key(struct ui_preferences *prefs,
                                     const char *key) {
  return ui_error_map_cfc(
      cfc_preferences_remove_key(prefs ? prefs->cfc : NULL, key));
}

/**
 * @brief Removes every entry from `prefs`, resetting all `observe_key` signals.
 *
 * @param prefs Non-NULL preferences manager.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_clear_all(struct ui_preferences *prefs) {
  return ui_error_map_cfc(cfc_preferences_clear_all(prefs ? prefs->cfc : NULL));
}

/**
 * @brief Creates a `ui_signal_t *` wrapper observing live mutations to `key`.
 *
 * @param arena Optional arena owning the returned `ui_signal_t` wrapper.
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key to observe.
 * @param default_value Fallback value emitted when `key` is absent/removed.
 * @param type Observed UI signal type (`INT32`, `BOOL`, or `POINTER` string).
 * @param out_signal Non-NULL output receiving wrapped `ui_signal_t *`.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_observe_key(struct ui_arena *arena,
                                      struct ui_preferences *prefs,
                                      const char *key,
                                      union ui_signal_payload default_value,
                                      enum ui_signal_type type,
                                      ui_signal_t **out_signal) {
  cfc_signal_payload_u cfc_def;
  cfc_signal_type_e cfc_type;
  cfc_signal_t *cfc_sig = NULL;
  cfc_error_e cfc_rc;

  if (!out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = NULL;

  memset(&cfc_def, 0, sizeof(cfc_def));
  if (type == UI_SIGNAL_TYPE_INT32) {
    cfc_type = CFC_SIGNAL_TYPE_INT32;
    cfc_def.i32_val = (int32_t)default_value.int_val;
  } else if (type == UI_SIGNAL_TYPE_BOOL) {
    cfc_type = CFC_SIGNAL_TYPE_BOOL;
    cfc_def.bool_val =
        (default_value.bool_val != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  } else if (type == UI_SIGNAL_TYPE_POINTER) {
    cfc_type = CFC_SIGNAL_TYPE_STRING;
    cfc_def.str_val = (char *)default_value.ptr_val;
  } else {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_preferences_observe_key(prefs ? prefs->cfc : NULL, key, cfc_def,
                                       cfc_type, &cfc_sig);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  return ui_signal_wrap_borrowed_cfc(arena, cfc_sig, type, out_signal);
}

/**
 * @brief Configures an explicit 32-byte master encryption key for secrets.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key 32-byte key buffer (or NULL when `key_len == 0` to clear).
 * @param key_len Must be 32 (or 0 when `key == NULL`).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_preferences_set_encryption_key(struct ui_preferences *prefs,
                                             const unsigned char *key,
                                             size_t key_len) {
  return ui_error_map_cfc(cfc_preferences_set_encryption_key(
      prefs ? prefs->cfc : NULL, key, key_len));
}

/**
 * @brief Encrypts `plaintext` using ChaCha20-HMAC-SHA256 and stores under
 * `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty secret key.
 * @param plaintext Non-NULL NUL-terminated secret string.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_set_secret(struct ui_preferences *prefs,
                                     const char *key, const char *plaintext) {
  return ui_error_map_cfc(
      cfc_preferences_set_secret(prefs ? prefs->cfc : NULL, key, plaintext));
}

/**
 * @brief Authenticates and decrypts a secret stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty secret key.
 * @param out_plaintext Non-NULL output receiving decrypted heap string.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, UI_ERROR_CRYPTO, or
 * error code.
 */
ui_error_t ui_preferences_get_secret(const struct ui_preferences *prefs,
                                     const char *key, char **out_plaintext) {
  return ui_error_map_cfc(cfc_preferences_get_secret(prefs ? prefs->cfc : NULL,
                                                     key, out_plaintext));
}

/**
 * @brief Scrubs `len` bytes at `buf` with zeroes using a volatile write
 * barrier.
 *
 * @param buf Buffer to scrub (may be NULL only when `len == 0`).
 * @param len Number of bytes to scrub.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_preferences_secure_zero(void *buf, size_t len) {
  return ui_error_map_cfc(cfc_secure_zero(buf, len));
}

/**
 * @brief Resolves a newly allocated pending promise with a `NULL` result.
 *
 * @param promise Non-NULL freshly created `struct ui_promise *`.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_prefs_resolve_promise_destroy(struct ui_promise *promise) {
  return ui_promise_resolve(promise, NULL);
}

/**
 * @brief Saves binary data to storage and resolves `*out_promise`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty key to save under.
 * @param data Non-NULL binary data buffer.
 * @param length Byte length of `data`.
 * @param out_promise Non-NULL output pointer receiving settled promise.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_preferences_save_binary_async(struct ui_preferences *prefs,
                                            const char *key, const void *data,
                                            size_t length,
                                            struct ui_promise **out_promise) {
  struct ui_promise *promise = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!prefs || !key || !data || !out_promise) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_promise = NULL;

  rc = ui_promise_create(&promise);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_error_map_cfc(
      cfc_preferences_set_binary(prefs->cfc, key, data, length));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  ui_prefs_resolve_promise_destroy(promise);

  *out_promise = promise;
  promise = NULL;

cleanup:
  if (promise != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_promise_destroy(promise));
  }
  return rc;
}

/**
 * @brief Retrieves the underlying `cfc_preferences_t *` handle.
 *
 * @param prefs Non-NULL preferences manager.
 * @param out_cfc_prefs Non-NULL output pointer receiving borrowed handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_preferences_get_cfc(const struct ui_preferences *prefs,
                                  cfc_preferences_t **out_cfc_prefs) {
  if (!prefs || !out_cfc_prefs) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_prefs = prefs->cfc;
  return UI_ERROR_NONE;
}
