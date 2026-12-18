/**
 * @file offline_store_internal.h
 * @brief Internal Room entity row metadata and shared DAO/sync helpers for the
 * OAuth2 offline store.
 */

#ifndef OFFLINE_STORE_INTERNAL_H
#define OFFLINE_STORE_INTERNAL_H

/* clang-format off */
#include "c_orm_inline_macros.h"
#include "c_orm_oauth2.h"
#include "offline_store.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @struct oauth2_room_user_row
 * @brief `c-orm` entity row mapping SQLite `users` columns to pointer/scalar C
 * fields for `cfc_room_dao_t` and `cfc_room_sync_t`.
 */
struct oauth2_room_user_row {
  char *id;            /**< Primary key user ID string. */
  char *username;      /**< Unique login username string. */
  char *about_me;      /**< Profile bio string. */
  int32_t role;        /**< `enum oauth2_user_role` integer value. */
  int32_t sync_status; /**< `enum oauth2_sync_status` integer value. */
  int64_t updated_at;  /**< Last modified UTC epoch seconds. */
};

/**
 * @brief Table metadata descriptor for the SQLite `users` table.
 */
extern const c_orm_table_meta_t g_oauth2_room_user_meta;

/**
 * @brief Maps a `cfc_error_e` code to `enum oauth2_app_error`.
 *
 * @param cfc_rc Error returned by `cfc_room_*`.
 * @return Corresponding `oauth2_app_error`.
 */
enum oauth2_app_error oauth2_map_cfc_err(cfc_error_e cfc_rc);

/**
 * @brief Maps a `c_orm_error_t` code to `cfc_error_e`.
 *
 * @param orm_rc `c-orm` error code.
 * @return Corresponding `cfc_error_e`.
 */
cfc_error_e oauth2_orm_to_cfc_err(c_orm_error_t orm_rc);

/**
 * @brief Heap-duplicates a C string using `c_orm_default_malloc` so
 * `cfc_room_entity_free_fields` can release hydrated/deserialized strings.
 *
 * @param src Source string.
 * @param out_dup Output pointer receiving duplicated string.
 * @return CFC_OK on success, or CFC_ERR_NOMEM.
 */
cfc_error_e oauth2_orm_strdup(const char *src, char **out_dup);

/**
 * @brief Converts a hydrated `oauth2_room_user_row` into a fixed-buffer
 * `struct oauth2_user`.
 *
 * @param row Non-NULL Room row.
 * @param out_user Non-NULL destination user struct.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_row_to_user(const struct oauth2_room_user_row *row,
                                         struct oauth2_user *out_user);

/**
 * @brief Destroys a `cfc_room_sync_t` handle and maps status to
 * `enum oauth2_app_error`.
 *
 * @param sync Non-NULL pointer to `cfc_room_sync_t *`.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
enum oauth2_app_error oauth2_room_sync_handle_destroy(cfc_room_sync_t **sync);

/**
 * @brief Reloads `store->users[]` and `store->count` from `store->user_dao`.
 *
 * @param store Non-NULL offline store.
 * @return OAUTH2_APP_OK on success, or mapped error.
 */
enum oauth2_app_error
oauth2_offline_store_refresh_cache(struct oauth2_offline_store *store);

/**
 * @brief Records a dirty mutation for `user_id` inside `_cfc_room_sync_outbox`
 * using a transient `cfc_room_sync_t` handle attached to `store->user_dao`.
 *
 * @param store Non-NULL offline store.
 * @param user_id Non-empty primary key user ID.
 * @param is_created Non-zero for `record_created`, 0 for `record_updated`.
 * @return OAUTH2_APP_OK on success, or mapped error.
 */
enum oauth2_app_error
oauth2_offline_store_mark_outbox(struct oauth2_offline_store *store,
                                 const char *user_id, int is_created);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* OFFLINE_STORE_INTERNAL_H */
