/**
 * @file ui_preferences.h
 * @brief Cross-platform typed preferences, reactive key observation, and
 * ChaCha20-HMAC-SHA256 encrypted secret storage backed by c-frontend-core
 * (cfc/preferences.h).
 */

#ifndef UI_PREFERENCES_H
#define UI_PREFERENCES_H

/* clang-format off */
#include <stddef.h>
#include "cfc/preferences.h"
#include "ui_arena.h"
#include "ui_error.h"
#include "ui_execution_context.h"
#include "ui_promise.h"
#include "ui_signal.h"
#include "ui_thread_pool.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle representing the preferences manager.
 */
struct ui_preferences;

/**
 * @enum ui_preferences_backend
 * @brief Persistence backend selection for ui_preferences.
 */
enum ui_preferences_backend {
  /** @brief Ephemeral in-memory key-value store. */
  UI_PREFS_BACKEND_MEMORY = 0,
  /** @brief Persistent SQLite `_cfc_preferences` table via `cfc_room_db_t`. */
  UI_PREFS_BACKEND_ROOM_SQLITE = 1,
  /** @brief Atomic temp-write-and-rename JSON file via `c-fs` + `cdd-c`. */
  UI_PREFS_BACKEND_CFS_JSON = 2,
  /** @brief Browser Web Storage (`localStorage` + custom vtable) for WASM. */
  UI_PREFS_BACKEND_WASM_STORAGE = 3
};

/**
 * @brief Creates a new preferences manager backed by cfc_preferences_t
 * (defaulting to WASM localStorage on Emscripten and in-memory store natively).
 *
 * @param pool The thread pool to use for background operations.
 * @param ctx The execution context to use for resolving promises.
 * @param out_prefs Pointer to receive the new preferences handle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_create(
    struct ui_thread_pool *pool, struct ui_execution_context *ctx,
    struct ui_preferences **out_prefs);

/**
 * @brief Opens a preferences & encrypted secret datastore with an explicit
 * persistence backend (`CFS_JSON`, `ROOM_SQLITE`, `WASM_STORAGE`, or `MEMORY`).
 *
 * @param pool Optional thread pool (may be NULL for synchronous operations).
 * @param ctx Optional execution context (may be NULL for synchronous ops).
 * @param backend Selected persistence backend.
 * @param file_path Target JSON/SQLite file path or WASM namespace key.
 * @param room_db Optional borrowed `cfc_room_db_t *` for `ROOM_SQLITE`.
 * @param auto_flush Non-zero (`UI_TRUE`) to auto-flush on every mutation.
 * @param wasm_vtable Optional custom storage bridge for `WASM_STORAGE`.
 * @param out_prefs Non-NULL output pointer receiving opened handle.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_open_with_backend(
    struct ui_thread_pool *pool, struct ui_execution_context *ctx,
    enum ui_preferences_backend backend, const char *file_path,
    struct cfc_room_db *room_db, ui_bool_t auto_flush,
    const cfc_wasm_storage_vtable_t *wasm_vtable,
    struct ui_preferences **out_prefs);

/**
 * @brief Explicitly flushes all in-memory preferences and secrets to disk /
 * SQLite / Web Storage.
 *
 * @param prefs Non-NULL preferences manager.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_preferences_flush(struct ui_preferences *prefs);

/**
 * @brief Flushes unpersisted changes, destroys owned reactive signals, scrubs
 * secret ciphertexts, and frees the preferences manager.
 *
 * @param prefs The preferences manager to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_preferences_destroy(struct ui_preferences *prefs);

/**
 * @brief Sets a string value for a given key.
 *
 * @param prefs The preferences manager.
 * @param key Non-empty key to set.
 * @param value Non-NULL UTF-8 string value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_string(
    struct ui_preferences *prefs, const char *key, const char *value);

/**
 * @brief Gets a heap-allocated string value for a given key (caller frees
 * `*out_value` with `C_MULTIPLATFORM_FREE` / `free`).
 *
 * @param prefs The preferences manager.
 * @param key Non-empty key to get.
 * @param out_value Pointer to receive allocated string value.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_string(
    struct ui_preferences *prefs, const char *key, char **out_value);

/**
 * @brief Stores a signed 32-bit integer preference under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Signed 32-bit integer value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_int32(
    struct ui_preferences *prefs, const char *key, ui_int32 value);

/**
 * @brief Reads a signed 32-bit integer preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_int32(
    const struct ui_preferences *prefs, const char *key, ui_int32 *out_value);

/**
 * @brief Stores a signed 64-bit integer preference under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Signed 64-bit integer value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_int64(
    struct ui_preferences *prefs, const char *key, ui_int64 value);

/**
 * @brief Reads a signed 64-bit integer preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_int64(
    const struct ui_preferences *prefs, const char *key, ui_int64 *out_value);

/**
 * @brief Stores a double-precision float preference under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Double value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_float64(
    struct ui_preferences *prefs, const char *key, double value);

/**
 * @brief Reads a double-precision float preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_float64(
    const struct ui_preferences *prefs, const char *key, double *out_value);

/**
 * @brief Stores a boolean preference (`UI_TRUE` / `UI_FALSE`) under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param value Boolean value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_bool(
    struct ui_preferences *prefs, const char *key, ui_bool_t value);

/**
 * @brief Reads a boolean preference stored under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_value Non-NULL output pointer receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_bool(
    const struct ui_preferences *prefs, const char *key, ui_bool_t *out_value);

/**
 * @brief Stores a binary byte buffer under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param data Pointer to `length` bytes (may be NULL only when `length == 0`).
 * @param length Number of bytes.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_preferences_set_binary(struct ui_preferences *prefs, const char *key,
                          const void *data, size_t length);

/**
 * @brief Reads a heap-allocated copy of a binary blob stored under `key`
 * (caller frees `*out_data` when non-NULL).
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_data Non-NULL output receiving allocated byte buffer (or NULL).
 * @param out_length Non-NULL output receiving byte length.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_preferences_get_binary(const struct ui_preferences *prefs, const char *key,
                          void **out_data, size_t *out_length);

/**
 * @brief Checks whether `key` exists in `prefs`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @param out_exists Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_has_key(
    const struct ui_preferences *prefs, const char *key, ui_bool_t *out_exists);

/**
 * @brief Removes `key` from `prefs`, resetting any active `observe_key` signal
 * to its default payload.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent, or an error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_preferences_remove_key(struct ui_preferences *prefs, const char *key);

/**
 * @brief Removes every entry from `prefs`, resetting all `observe_key` signals.
 *
 * @param prefs Non-NULL preferences manager.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_preferences_clear_all(struct ui_preferences *prefs);

/**
 * @brief Creates a `ui_signal_t *` wrapper (allocated in `arena` or heap when
 * `arena == NULL`; destroy via `ui_signal_destroy` when heap-allocated)
 * observing live mutations to `key`.
 *
 * For string keys, pass `UI_SIGNAL_TYPE_POINTER` with `default_value.ptr_val`
 * pointing to a NUL-terminated fallback string (`const char *`).
 *
 * @param arena Optional arena owning the returned `ui_signal_t` wrapper.
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty preference key to observe.
 * @param default_value Fallback value emitted when `key` is absent/removed.
 * @param type Observed UI signal type (`INT32`, `BOOL`, or `POINTER` string).
 * @param out_signal Non-NULL output receiving wrapped `ui_signal_t *`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_observe_key(
    struct ui_arena *arena, struct ui_preferences *prefs, const char *key,
    union ui_signal_payload default_value, enum ui_signal_type type,
    ui_signal_t **out_signal);

/**
 * @brief Configures an explicit 32-byte (256-bit) master encryption key for
 * authenticated ChaCha20-HMAC-SHA256 secret storage.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key 32-byte key buffer (or NULL when `key_len == 0` to clear).
 * @param key_len Must be 32 (or 0 when `key == NULL`).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_encryption_key(
    struct ui_preferences *prefs, const unsigned char *key, size_t key_len);

/**
 * @brief Encrypts `plaintext` using authenticated ChaCha20-HMAC-SHA256
 * Encrypt-then-MAC and stores it under `key`.
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty secret key.
 * @param plaintext Non-NULL NUL-terminated secret string.
 * @return UI_ERROR_NONE on success, UI_ERROR_CRYPTO on encryption failure, or
 * an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_set_secret(
    struct ui_preferences *prefs, const char *key, const char *plaintext);

/**
 * @brief Authenticates and decrypts a secret stored under `key` into a newly
 * allocated NUL-terminated string `*out_plaintext` (caller should scrub via
 * `ui_preferences_secure_zero` before `C_MULTIPLATFORM_FREE`).
 *
 * @param prefs Non-NULL preferences manager.
 * @param key Non-empty secret key.
 * @param out_plaintext Non-NULL output receiving decrypted heap string.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if absent,
 * UI_ERROR_CRYPTO on MAC tampering, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_secret(
    const struct ui_preferences *prefs, const char *key, char **out_plaintext);

/**
 * @brief Scrubs `len` bytes at `buf` with zeroes using a compiler-barrier
 * volatile write.
 *
 * @param buf Buffer to scrub (may be NULL only when `len == 0`).
 * @param len Number of bytes to scrub.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_secure_zero(void *buf,
                                                                    size_t len);

/**
 * @brief Saves binary data to persistent storage and settles `*out_promise`
 * (resolving on success, rejecting on storage error).
 *
 * @param prefs The preferences manager.
 * @param key The key to save under.
 * @param data The binary data to save.
 * @param length The length of the binary data.
 * @param out_promise Pointer to receive the settled promise handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_save_binary_async(
    struct ui_preferences *prefs, const char *key, const void *data,
    size_t length, struct ui_promise **out_promise);

/**
 * @brief Retrieves the underlying `cfc_preferences_t *` handle.
 *
 * @param prefs Non-NULL preferences manager.
 * @param out_cfc_prefs Non-NULL output pointer receiving borrowed handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_preferences_get_cfc(
    const struct ui_preferences *prefs, cfc_preferences_t **out_cfc_prefs);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_PREFERENCES_H */
