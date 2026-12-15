/**
 * @file oauth2_types.c
 * @brief Core types, cdd-c reflection codecs, and utility implementations for
 * OAuth2 sync flow example.
 */

/* clang-format off */
#include "oauth2_types.h"
#include <stdlib.h>
#include "c_cdd/json_dom.h"
#include "c_cdd/reflect.h"
/* clang-format on */

/**
 * @brief Runtime reflection field descriptors for `struct oauth2_user`.
 */
static const struct cdd_field_info g_oauth2_user_fields[] = {
    {"id",
     "id",
     "char[64]",
     NULL,
     CDD_FIELD_KIND_STRING,
     offsetof(struct oauth2_user, id),
     sizeof(((struct oauth2_user *)0)->id),
     0,
     0,
     1,
     0,
     "id",
     0,
     0,
     0,
     64,
     0,
     0,
     NULL,
     NULL,
     0,
     CDD_FIELD_KIND_UNKNOWN,
     NULL,
     0,
     "Unique user identifier",
     NULL,
     NULL,
     NULL,
     0,
     0,
     0,
     0,
     0,
     0.0,
     0,
     0.0,
     0,
     0,
     0,
     0,
     0,
     0,
     0},
    {"username",
     "username",
     "char[64]",
     NULL,
     CDD_FIELD_KIND_STRING,
     offsetof(struct oauth2_user, username),
     sizeof(((struct oauth2_user *)0)->username),
     0,
     0,
     1,
     0,
     "username",
     0,
     0,
     0,
     64,
     0,
     0,
     NULL,
     NULL,
     0,
     CDD_FIELD_KIND_UNKNOWN,
     NULL,
     0,
     "Login username",
     NULL,
     NULL,
     NULL,
     0,
     0,
     0,
     0,
     0,
     0.0,
     0,
     0.0,
     0,
     0,
     0,
     0,
     0,
     0,
     0},
    {"about_me",
     "about_me",
     "char[512]",
     NULL,
     CDD_FIELD_KIND_STRING,
     offsetof(struct oauth2_user, about_me),
     sizeof(((struct oauth2_user *)0)->about_me),
     0,
     0,
     0,
     0,
     "about_me",
     0,
     0,
     0,
     512,
     0,
     0,
     NULL,
     NULL,
     0,
     CDD_FIELD_KIND_UNKNOWN,
     NULL,
     0,
     "Free-text profile bio",
     NULL,
     NULL,
     NULL,
     0,
     0,
     0,
     0,
     0,
     0.0,
     0,
     0.0,
     0,
     0,
     0,
     0,
     0,
     0,
     0},
    {"role",
     "role",
     "enum oauth2_user_role",
     NULL,
     CDD_FIELD_KIND_ENUM,
     offsetof(struct oauth2_user, role),
     sizeof(((struct oauth2_user *)0)->role),
     0,
     0,
     0,
     0,
     "role",
     0,
     0,
     0,
     0,
     0,
     0,
     NULL,
     NULL,
     0,
     CDD_FIELD_KIND_UNKNOWN,
     NULL,
     0,
     "Assigned security role",
     NULL,
     NULL,
     NULL,
     0,
     0,
     0,
     0,
     0,
     0.0,
     0,
     0.0,
     0,
     0,
     0,
     0,
     0,
     0,
     0},
    {"sync_status",
     "sync_status",
     "enum oauth2_sync_status",
     NULL,
     CDD_FIELD_KIND_ENUM,
     offsetof(struct oauth2_user, sync_status),
     sizeof(((struct oauth2_user *)0)->sync_status),
     0,
     0,
     0,
     0,
     "sync_status",
     0,
     0,
     0,
     0,
     0,
     0,
     NULL,
     NULL,
     0,
     CDD_FIELD_KIND_UNKNOWN,
     NULL,
     0,
     "Offline sync status",
     NULL,
     NULL,
     NULL,
     0,
     0,
     0,
     0,
     0,
     0.0,
     0,
     0.0,
     0,
     0,
     0,
     0,
     0,
     0,
     0},
    {"updated_at",
     "updated_at",
     "uint64_t",
     NULL,
     CDD_FIELD_KIND_INTEGER,
     offsetof(struct oauth2_user, updated_at),
     sizeof(((struct oauth2_user *)0)->updated_at),
     0,
     0,
     0,
     0,
     "updated_at",
     0,
     0,
     0,
     0,
     0,
     0,
     NULL,
     NULL,
     0,
     CDD_FIELD_KIND_UNKNOWN,
     NULL,
     0,
     "Last modified UTC epoch seconds",
     "int64",
     NULL,
     NULL,
     0,
     0,
     0,
     0,
     0,
     0.0,
     0,
     0.0,
     0,
     0,
     0,
     0,
     0,
     0,
     0}};

/**
 * @brief Runtime reflection type descriptor for `struct oauth2_user`.
 */
static const struct cdd_type_info g_oauth2_user_type_info = {
    "oauth2_user",
    sizeof(struct oauth2_user),
    0,
    g_oauth2_user_fields,
    sizeof(g_oauth2_user_fields) / sizeof(g_oauth2_user_fields[0]),
    0};

/**
 * @brief Maps a non-success cdd-c error code to an oauth2_app_error.
 *
 * @param jrc cdd-c error code.
 * @return Mapped oauth2_app_error.
 */
static enum oauth2_app_error oauth2_map_cdd_err_destroy(cdd_c_error_t jrc) {
  if (jrc == CDD_C_ERROR_MEMORY) {
    return OAUTH2_APP_ERROR_MEMORY;
  }
  if (jrc == CDD_C_ERROR_IO) {
    return OAUTH2_APP_ERROR_STORAGE_FAILED;
  }
  return OAUTH2_APP_ERROR_PARSE_FAILED;
}

enum oauth2_app_error
oauth2_error_coalesce_destroy(enum oauth2_app_error primary_err,
                              enum oauth2_app_error cleanup_err) {
  return (primary_err != OAUTH2_APP_OK) ? primary_err : cleanup_err;
}

enum oauth2_app_error oauth2_safe_strcpy(char *dest, size_t dest_sz,
                                         const char *src) {
  if (dest == NULL || src == NULL || dest_sz == 0) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

#if defined(_MSC_VER)
  if (strcpy_s(dest, dest_sz, src) != 0) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
#else
  strncpy(dest, src, dest_sz - 1);
  dest[dest_sz - 1] = '\0';
#endif

  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_user_init(struct oauth2_user *user) {
  if (user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  memset(user, 0, sizeof(struct oauth2_user));
  user->role = OAUTH2_ROLE_USER;
  user->sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  user->updated_at = 0;

  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_session_init(struct oauth2_session *session) {
  if (session == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  memset(session, 0, sizeof(struct oauth2_session));
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_user_get_type_info(const struct cdd_type_info **out_ti) {
  if (out_ti == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  *out_ti = &g_oauth2_user_type_info;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_user_to_json(const struct oauth2_user *user,
                                          char **out_json) {
  cdd_c_error_t jrc;
  if (user == NULL || out_json == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  jrc = cdd_reflect_to_json(user, &g_oauth2_user_type_info, out_json);
  if (jrc != CDD_C_SUCCESS) {
    return oauth2_map_cdd_err_destroy(jrc);
  }
  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_user_from_json(const char *json_str,
                                            struct oauth2_user *out_user) {
  void *heap_obj = NULL;
  enum oauth2_app_error rc;
  cdd_c_error_t jrc;

  if (json_str == NULL || out_user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  rc = oauth2_user_init(out_user);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  jrc = cdd_reflect_from_json(json_str, &g_oauth2_user_type_info, &heap_obj);
  if (jrc != CDD_C_SUCCESS) {
    return oauth2_map_cdd_err_destroy(jrc);
  }
  memcpy(out_user, heap_obj, sizeof(struct oauth2_user));
  free(heap_obj);
  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_user_to_json_object(const struct oauth2_user *user,
                                                 void *jobj) {
  cdd_c_error_t jrc;
  if (user == NULL || jobj == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  jrc = cdd_reflect_to_json_object(user, &g_oauth2_user_type_info, jobj);
  if (jrc != CDD_C_SUCCESS) {
    return oauth2_map_cdd_err_destroy(jrc);
  }
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_user_from_json_object(const void *jobj, struct oauth2_user *out_user) {
  enum oauth2_app_error rc;
  cdd_c_error_t jrc;

  if (jobj == NULL || out_user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  rc = oauth2_user_init(out_user);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  jrc = cdd_reflect_from_json_object(jobj, &g_oauth2_user_type_info, out_user);
  if (jrc != CDD_C_SUCCESS) {
    return oauth2_map_cdd_err_destroy(jrc);
  }
  return OAUTH2_APP_OK;
}
