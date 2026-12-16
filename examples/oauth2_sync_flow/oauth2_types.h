/**
 * @file oauth2_types.h
 * @brief Core types, error enums, and definitions for OAuth2 sync flow example.
 */

#ifndef OAUTH2_TYPES_H
#define OAUTH2_TYPES_H

/* clang-format off */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ui_types.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Forward declaration of cdd-c runtime reflection type descriptor. */
struct cdd_type_info;

/** @brief 64-bit unsigned integer typedef for OAuth2 timestamps. */
typedef ui_uint64 oauth2_uint64_t;
/** @brief 64-bit signed integer typedef for OAuth2 offsets. */
typedef ui_int64 oauth2_int64_t;

#if defined(_MSC_VER)
/** @brief Signed 64-bit printf format specifier. */
#define OAUTH2_FMT_I64 "%I64d"
/** @brief Unsigned 64-bit printf format specifier. */
#define OAUTH2_FMT_U64 "%I64u"
#elif defined(__LP64__) || defined(_LP64)
/** @brief Signed 64-bit printf format specifier. */
#define OAUTH2_FMT_I64 "%ld"
/** @brief Unsigned 64-bit printf format specifier. */
#define OAUTH2_FMT_U64 "%lu"
#else
/** @brief Signed 64-bit printf format specifier. */
#define OAUTH2_FMT_I64 "%lld"
/** @brief Unsigned 64-bit printf format specifier. */
#define OAUTH2_FMT_U64 "%llu"
#endif

/**
 * @brief Error codes returned by all OAuth2 sync application operations.
 */
enum oauth2_app_error {
  OAUTH2_APP_OK = 0, /**< Operation completed successfully. */
  OAUTH2_APP_ERROR_INVALID_PARAM =
      1,                        /**< Null pointer or out of bounds argument. */
  OAUTH2_APP_ERROR_MEMORY = 2,  /**< Memory allocation failed. */
  OAUTH2_APP_ERROR_NETWORK = 3, /**< Network connection failure. */
  OAUTH2_APP_ERROR_AUTH_FAILED =
      4, /**< Invalid username, password, or token. */
  OAUTH2_APP_ERROR_NOT_FOUND =
      5, /**< Requested entity or user was not found. */
  OAUTH2_APP_ERROR_PERMISSION_DENIED = 6, /**< User lacks required role. */
  OAUTH2_APP_ERROR_STORAGE_FAILED = 7,    /**< Local cache read/write failed. */
  OAUTH2_APP_ERROR_PARSE_FAILED = 8 /**< JSON or payload format is invalid. */
};

/**
 * @brief Typedef for oauth2_app_error.
 */
typedef enum oauth2_app_error oauth2_app_error_t;

/**
 * @brief Typedef for oauth2_app_error with identical name for convenience.
 */
typedef enum oauth2_app_error oauth2_app_error;

/**
 * @brief Operating mode for data retrieval and profile persistence.
 */
enum oauth2_app_mode {
  OAUTH2_MODE_ONLINE = 0, /**< Live HTTP/REST connection to c-rest-framework. */
  OAUTH2_MODE_OFFLINE = 1 /**< Air-gapped local cache and offline users. */
};

/**
 * @brief Synchronization status for user profile records.
 */
enum oauth2_sync_status {
  OAUTH2_SYNC_STATUS_SYNCED = 0,           /**< In sync with remote backend. */
  OAUTH2_SYNC_STATUS_MODIFIED_LOCALLY = 1, /**< Edited offline, pending sync. */
  OAUTH2_SYNC_STATUS_LOCAL_ONLY = 2        /**< Offline-only account. */
};

/**
 * @brief Security role assigned to a user account.
 */
enum oauth2_user_role {
  OAUTH2_ROLE_USER = 0, /**< Standard user role. */
  OAUTH2_ROLE_ADMIN =
      1 /**< Administrator role with directory viewing privileges. */
};

/**
 * @brief User record representation.
 */
struct oauth2_user {
  char id[64];                         /**< Unique user identifier. */
  char username[64];                   /**< Login username. */
  char about_me[512];                  /**< Free-text profile bio. */
  enum oauth2_user_role role;          /**< Assigned security role. */
  enum oauth2_sync_status sync_status; /**< Offline sync status. */
  oauth2_uint64_t updated_at;          /**< Last modified UTC epoch seconds. */
};

/**
 * @brief Active OAuth2 session credentials.
 */
struct oauth2_session {
  char access_token[256];  /**< OAuth2 bearer access token. */
  char refresh_token[256]; /**< OAuth2 refresh token. */
  char token_type[32];     /**< Token scheme (e.g. "Bearer"). */
  char user_id[64];        /**< Authenticated user identifier. */
  long expires_in;         /**< Access token TTL in seconds. */
};

/**
 * @brief Coalesces a primary `enum oauth2_app_error` with a secondary cleanup
 * or destructor status, preserving `primary_err` when non-zero and otherwise
 * returning `cleanup_err`.
 *
 * @param primary_err Primary application error status.
 * @param cleanup_err Secondary cleanup or destructor error status.
 * @return `primary_err` if non-`OAUTH2_APP_OK`, else `cleanup_err`.
 */
enum oauth2_app_error
oauth2_error_coalesce_destroy(enum oauth2_app_error primary_err,
                              enum oauth2_app_error cleanup_err);

/**
 * @brief Safely copies a null-terminated string into a destination buffer.
 *
 * @param dest Destination buffer.
 * @param dest_sz Size in bytes of destination buffer.
 * @param src Source null-terminated string.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error oauth2_safe_strcpy(char *dest, size_t dest_sz,
                                         const char *src);

/**
 * @brief Initializes a user structure to default empty values.
 *
 * @param user Pointer to user structure.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error oauth2_user_init(struct oauth2_user *user);

/**
 * @brief Initializes an OAuth2 session structure to default empty values.
 *
 * @param session Pointer to session structure.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error oauth2_session_init(struct oauth2_session *session);

/**
 * @brief Retrieves the cdd-c runtime reflection descriptor for oauth2_user.
 *
 * @param out_ti Non-NULL pointer receiving the reflection type descriptor.
 * @return OAUTH2_APP_OK on success, or OAUTH2_APP_ERROR_INVALID_PARAM.
 */
enum oauth2_app_error
oauth2_user_get_type_info(const struct cdd_type_info **out_ti);

/**
 * @brief Serializes an oauth2_user struct to a heap-allocated JSON string via
 * cdd-c reflection.
 *
 * @param user Non-NULL user struct to serialize.
 * @param out_json Non-NULL pointer receiving the heap-allocated JSON string.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_user_to_json(const struct oauth2_user *user,
                                          char **out_json);

/**
 * @brief Deserializes an oauth2_user struct from a JSON string via cdd-c
 * reflection.
 *
 * @param json_str Non-NULL JSON object string.
 * @param out_user Non-NULL pointer receiving the populated user struct.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_user_from_json(const char *json_str,
                                            struct oauth2_user *out_user);

/**
 * @brief Populates an existing cdd-c JSON_Object from an oauth2_user struct.
 *
 * @param user Non-NULL user struct to serialize.
 * @param jobj Non-NULL target JSON_Object pointer.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error oauth2_user_to_json_object(const struct oauth2_user *user,
                                                 void *jobj);

/**
 * @brief Populates an oauth2_user struct from a cdd-c JSON_Object.
 *
 * @param jobj Non-NULL source JSON_Object pointer.
 * @param out_user Non-NULL destination user struct.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
enum oauth2_app_error
oauth2_user_from_json_object(const void *jobj, struct oauth2_user *out_user);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* OAUTH2_TYPES_H */
