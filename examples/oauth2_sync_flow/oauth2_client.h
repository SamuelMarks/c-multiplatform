/**
 * @file oauth2_client.h
 * @brief OAuth2 and REST client backed by c-abstract-http HttpClient transport
 * and cdd-c JSON codecs for Room synchronization.
 */

#ifndef OAUTH2_CLIENT_H
#define OAUTH2_CLIENT_H

/* clang-format off */
#include <stddef.h>
#include "c_abstract_http/http_types.h"
#include "oauth2_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Maximum users simulated or cached in client directory.
 */
#define OAUTH2_CLIENT_MAX_USERS 32

/**
 * @brief OAuth2 and REST client instance structure with embedded
 * `c-abstract-http` `HttpClient` transport.
 */
struct oauth2_client {
  char base_url[128];             /**< Base REST endpoint URL. */
  int simulate_network_failure;   /**< Non-zero simulates transport outage. */
  int simulate_unauthorized_once; /**< Non-zero emits HTTP 401 once. */
  int simulate_conflict_once;     /**< Non-zero emits HTTP 409 once. */
  int token_refresh_count;        /**< Number of OAuth2 refresh calls seen. */
  struct HttpClient http;         /**< c-abstract-http transport handle. */
  struct oauth2_user
      server_users[OAUTH2_CLIENT_MAX_USERS]; /**< Simulated server rows. */
  size_t server_user_count;                  /**< Active server row count. */
};

/**
 * @brief Initializes an OAuth2 REST client instance and its `HttpClient`
 * transport.
 *
 * @param base_url The endpoint URL for the c-rest-framework server.
 * @param out_client Pointer to receive the allocated client.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_client_init(const char *base_url,
                                         struct oauth2_client **out_client);

/**
 * @brief Destroys an OAuth2 client instance and releases resources.
 *
 * @param client Pointer to client instance.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_client_destroy(struct oauth2_client *client);

/**
 * @brief Toggles network failure simulation for testing error percolation.
 *
 * @param client Pointer to client instance.
 * @param enable 1 to simulate network failure, 0 for normal operation.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_client_set_network_failure(struct oauth2_client *client, int enable);

/**
 * @brief Arms a one-shot HTTP 401 response on the next REST sync request to
 * exercise `cfc_room_sync_t` OAuth2 401 auto-refresh.
 *
 * @param client Pointer to client instance.
 * @param enable Non-zero to return HTTP 401 on the next non-token request.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error
oauth2_client_set_unauthorized_once(struct oauth2_client *client, int enable);

/**
 * @brief Arms a one-shot HTTP 409 Conflict response on the next REST mutation
 * to exercise `cfc_room_sync_t` conflict resolution policies.
 *
 * @param client Pointer to client instance.
 * @param enable Non-zero to return HTTP 409 on the next write request.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error
oauth2_client_set_conflict_once(struct oauth2_client *client, int enable);

/**
 * @brief Retrieves the underlying `c-abstract-http` `HttpClient` pointer for
 * `cfc_room_sync_t` integration.
 *
 * @param client Non-NULL client instance.
 * @param out_http Non-NULL output pointer receiving `&client->http`.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error
oauth2_client_get_http_client(struct oauth2_client *client,
                              struct HttpClient **out_http);

/**
 * @brief Sets or updates the base URL for the backend server.
 *
 * @param client Pointer to client instance.
 * @param new_url New base URL string.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_client_set_base_url(struct oauth2_client *client,
                                                 const char *new_url);

/**
 * @brief Retrieves the currently configured base URL of the backend server.
 *
 * @param client Pointer to client instance.
 * @param out_url Pointer to receive base URL string pointer.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_client_get_base_url(const struct oauth2_client *client,
                           const char **out_url);

/**
 * @brief Upserts a user record on the remote server (used by sync engine).
 *
 * @param client Pointer to client instance.
 * @param user User record to create or update.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_client_upsert_user(struct oauth2_client *client,
                                                const struct oauth2_user *user);

/**
 * @brief Authenticates via OAuth2 Resource Owner Password Credentials Grant.
 *
 * @param client Pointer to client instance.
 * @param username User credential.
 * @param password Password credential.
 * @param out_session Pointer to receive granted session token.
 * @return OAUTH2_APP_OK on success, OAUTH2_APP_ERROR_AUTH_FAILED on invalid
 * credentials.
 */
enum oauth2_app_error
oauth2_client_login_password(struct oauth2_client *client, const char *username,
                             const char *password,
                             struct oauth2_session *out_session);

/**
 * @brief Renews an expired access token using a refresh token.
 *
 * @param client Pointer to client instance.
 * @param refresh_token Current refresh token.
 * @param out_session Pointer to receive renewed session.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_client_refresh_token(struct oauth2_client *client,
                            const char *refresh_token,
                            struct oauth2_session *out_session);

/**
 * @brief Fetches current user profile from GET /api/v1/users/me.
 *
 * @param client Pointer to client instance.
 * @param session Active session credentials.
 * @param out_user Pointer to receive user profile.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_client_get_current_user(struct oauth2_client *client,
                               const struct oauth2_session *session,
                               struct oauth2_user *out_user);

/**
 * @brief Updates user bio on remote server via PUT /api/v1/users/me.
 *
 * @param client Pointer to client instance.
 * @param session Active session credentials.
 * @param about_me Updated description string.
 * @param out_user Pointer to receive updated user record.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_client_update_profile(
    struct oauth2_client *client, const struct oauth2_session *session,
    const char *about_me, struct oauth2_user *out_user);

/**
 * @brief Lists all users on server via GET /api/v1/users (Admin-only).
 *
 * @param client Pointer to client instance.
 * @param session Active session credentials.
 * @param out_users Pointer to receive array of user records.
 * @param out_count Pointer to receive count of returned users.
 * @return OAUTH2_APP_OK on success, OAUTH2_APP_ERROR_PERMISSION_DENIED if not
 * admin.
 */
enum oauth2_app_error
oauth2_client_list_all_users(struct oauth2_client *client,
                             const struct oauth2_session *session,
                             struct oauth2_user **out_users, size_t *out_count);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* OAUTH2_CLIENT_H */
