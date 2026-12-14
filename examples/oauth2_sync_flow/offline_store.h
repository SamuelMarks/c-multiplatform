/**
 * @file offline_store.h
 * @brief Offline user repository and Room synchronization coordinator backed by
 * `cfc_room_db_t`, `cfc_room_dao_t`, `cfc_room_sync_t`, and `cdd-c` JSON
 * reflection codecs.
 */

#ifndef OFFLINE_STORE_H
#define OFFLINE_STORE_H

/* clang-format off */
#include <stddef.h>
#include "cfc/room_dao.h"
#include "cfc/room_db.h"
#include "cfc/room_sync.h"
#include "oauth2_client.h"
#include "oauth2_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Maximum number of user accounts cached in the offline store snapshot.
 */
#define OAUTH2_MAX_STORED_USERS 64

/**
 * @brief Offline user store backed by SQLite `cfc_room_db_t`, `cfc_room_dao_t`,
 * and `cfc_room_sync_t`.
 */
struct oauth2_offline_store {
  cfc_room_db_t *room_db;   /**< Managed SQLite Room database handle. */
  cfc_room_dao_t *user_dao; /**< Metadata-driven `users` Room DAO handle. */
  struct oauth2_user
      users[OAUTH2_MAX_STORED_USERS]; /**< Hydrated contiguous user snapshot. */
  size_t count;                       /**< Number of hydrated users. */
};

/**
 * @brief Initializes a new SQLite Room-backed offline store instance.
 *
 * @param out_store Pointer to receive the allocated store pointer.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_init(struct oauth2_offline_store **out_store);

/**
 * @brief Closes the Room database/DAO and frees all memory associated with the
 * offline store.
 *
 * @param store Pointer to offline store.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_destroy(struct oauth2_offline_store *store);

/**
 * @brief Seeds the store with standard offline test accounts (admin,
 * offline_alice, offline_bob).
 *
 * @param store Pointer to offline store.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_seed_defaults(struct oauth2_offline_store *store);

/**
 * @brief Adds or updates a user in the Room DAO and outbox.
 *
 * @param store Pointer to offline store.
 * @param user Pointer to user details to add or update.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_upsert_user(struct oauth2_offline_store *store,
                                 const struct oauth2_user *user);

/**
 * @brief Finds a user by ID via `cfc_room_dao_find_by_id_string`.
 *
 * @param store Pointer to offline store.
 * @param user_id Identifier of the user.
 * @param out_user Pointer to receive the found user record.
 * @return OAUTH2_APP_OK on success, OAUTH2_APP_ERROR_NOT_FOUND if not found.
 */
enum oauth2_app_error
oauth2_offline_store_get_user_by_id(const struct oauth2_offline_store *store,
                                    const char *user_id,
                                    struct oauth2_user *out_user);

/**
 * @brief Finds a user by username via `cfc_room_dao_find_one_by_string`.
 *
 * @param store Pointer to offline store.
 * @param username Username to search.
 * @param out_user Pointer to receive the found user record.
 * @return OAUTH2_APP_OK on success, OAUTH2_APP_ERROR_NOT_FOUND if not found.
 */
enum oauth2_app_error oauth2_offline_store_get_user_by_username(
    const struct oauth2_offline_store *store, const char *username,
    struct oauth2_user *out_user);

/**
 * @brief Returns the hydrated contiguous array of all users in the store.
 *
 * @param store Pointer to offline store.
 * @param out_users Pointer to receive array pointer.
 * @param out_count Pointer to receive count of returned users.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_list_users(const struct oauth2_offline_store *store,
                                struct oauth2_user **out_users,
                                size_t *out_count);

/**
 * @brief Updates the free-text "About Me" bio for a specified user in SQLite
 * via `cfc_room_dao_update` and records an offline outbox mutation.
 *
 * @param store Pointer to offline store.
 * @param user_id Identifier of user to update.
 * @param new_about_me New description text.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_update_about_me(struct oauth2_offline_store *store,
                                     const char *user_id,
                                     const char *new_about_me);

/**
 * @brief Runs a bidirectional offline-first Room sync cycle (`cfc_room_sync_t`)
 * against `client`'s `c-abstract-http` transport with `cdd-c`
 * `oauth2_user_to_json` / `oauth2_user_from_json` codecs, OAuth2 401
 * auto-refresh, configurable conflict policy, and optional
 * `CmpProgressBinding` progress/cancellation.
 *
 * @param store Non-NULL offline store.
 * @param client Non-NULL OAuth2 REST client.
 * @param session Optional mutable OAuth2 session (updated if 401 refresh
 * rotates access_token).
 * @param conflict_policy Conflict resolution strategy (`SERVER_WINS`,
 * `CLIENT_WINS`, `LAST_WRITE_WINS`, etc.).
 * @param progress_binding Optional `CmpProgressBinding` for progress and
 * cooperative cancellation.
 * @param out_synced_count Optional output receiving number of dirty rows
 * pushed.
 * @return OAUTH2_APP_OK on success, or mapped sync/network/auth error.
 */
enum oauth2_app_error oauth2_offline_store_sync_with_client(
    struct oauth2_offline_store *store, struct oauth2_client *client,
    struct oauth2_session *session, cfc_room_conflict_policy_e conflict_policy,
    struct CmpProgressBinding *progress_binding, size_t *out_synced_count);

/**
 * @brief Applies an incoming real-time SSE event (`http_sse.h`) onto `store`
 * via `cfc_room_sync_handle_sse_event`.
 *
 * @param store Non-NULL offline store.
 * @param client Optional OAuth2 client for `"action":"pull"` events.
 * @param ev Non-NULL SSE event descriptor.
 * @return OAUTH2_APP_OK on success, or mapped error code.
 */
enum oauth2_app_error oauth2_offline_store_handle_sse_event(
    struct oauth2_offline_store *store, struct oauth2_client *client,
    const struct c_abstract_http_sse_event *ev);

/**
 * @brief Applies an incoming real-time WebSocket frame (`http_ws.h`) onto
 * `store` via `cfc_room_sync_handle_ws_event`.
 *
 * @param store Non-NULL offline store.
 * @param client Optional OAuth2 client for `"action":"pull"` events.
 * @param ev Non-NULL WebSocket frame event descriptor.
 * @return OAUTH2_APP_OK on success, or mapped error code.
 */
enum oauth2_app_error
oauth2_offline_store_handle_ws_event(struct oauth2_offline_store *store,
                                     struct oauth2_client *client,
                                     const struct c_abstract_http_ws_event *ev);

/**
 * @brief Persists the offline store contents to a JSON file using `cdd-c`.
 *
 * @param store Pointer to offline store.
 * @param file_path Destination filesystem path.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_save_to_file(const struct oauth2_offline_store *store,
                                  const char *file_path);

/**
 * @brief Loads the offline store contents from a JSON file into Room DAO.
 *
 * @param store Pointer to offline store.
 * @param file_path Source filesystem path.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_offline_store_load_from_file(struct oauth2_offline_store *store,
                                    const char *file_path);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* OFFLINE_STORE_H */
