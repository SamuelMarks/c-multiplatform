/**
 * @file offline_store.c
 * @brief Offline user repository and Room synchronization engine backed by
 * `cfc_room_db_t`, `cfc_room_dao_t`, `cfc_room_sync_t`, and `cdd-c`
 * `oauth2_user_to_json` / `oauth2_user_from_json` struct codecs.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "c_cdd/json_dom.h"
#include "c_orm_inline_macros.h"
#include "c_orm_oauth2.h"
#include "offline_store.h"
/* clang-format on */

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
 * @brief Column metadata descriptors for `struct oauth2_room_user_row`.
 */
static const c_orm_column_meta_t g_oauth2_room_user_cols[] = {
    C_ORM_DEFINE_COLUMN("id", C_ORM_TYPE_STRING,
                        offsetof(struct oauth2_room_user_row, id), true, false,
                        NULL, false, false),
    C_ORM_DEFINE_COLUMN("username", C_ORM_TYPE_STRING,
                        offsetof(struct oauth2_room_user_row, username), false,
                        false, NULL, false, true),
    C_ORM_DEFINE_COLUMN("about_me", C_ORM_TYPE_STRING,
                        offsetof(struct oauth2_room_user_row, about_me), false,
                        false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("role", C_ORM_TYPE_INT32,
                        offsetof(struct oauth2_room_user_row, role), false,
                        false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("sync_status", C_ORM_TYPE_INT32,
                        offsetof(struct oauth2_room_user_row, sync_status),
                        false, false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("updated_at", C_ORM_TYPE_INT64,
                        offsetof(struct oauth2_room_user_row, updated_at),
                        false, false, NULL, false, false)};

/**
 * @brief Table metadata descriptor for the SQLite `users` table.
 */
static const c_orm_table_meta_t g_oauth2_room_user_meta = C_ORM_DEFINE_MODEL(
    "users", g_oauth2_room_user_cols, 6u, sizeof(struct oauth2_room_user_row),
    "SELECT id, username, about_me, role, sync_status, updated_at FROM users "
    "ORDER BY rowid ASC",
    "SELECT id, username, about_me, role, sync_status, updated_at FROM users "
    "WHERE id = ?",
    "INSERT INTO users (id, username, about_me, role, sync_status, updated_at) "
    "VALUES (?, ?, ?, ?, ?, ?)",
    "UPDATE users SET id = ?, username = ?, about_me = ?, role = ?, "
    "sync_status = ?, updated_at = ? WHERE id = ?",
    "DELETE FROM users WHERE id = ?",
    "SELECT id, username, about_me, role, sync_status, updated_at FROM users "
    "WHERE id = ?",
    false, 0u, 0u, NULL, 0u);

/**
 * @brief DDL statement creating the SQLite `users` table if absent.
 */
static const char *k_oauth2_users_ddl =
    "CREATE TABLE IF NOT EXISTS users ("
    "id TEXT PRIMARY KEY, "
    "username TEXT NOT NULL UNIQUE, "
    "about_me TEXT NOT NULL DEFAULT '', "
    "role INTEGER NOT NULL DEFAULT 0, "
    "sync_status INTEGER NOT NULL DEFAULT 0, "
    "updated_at INTEGER NOT NULL DEFAULT 0);";

/**
 * @brief Maps a `cfc_error_e` code to `enum oauth2_app_error`.
 *
 * @param cfc_rc Error returned by `cfc_room_*`.
 * @return Corresponding `oauth2_app_error`.
 */
static enum oauth2_app_error oauth2_map_cfc_err(cfc_error_e cfc_rc) {
  switch (cfc_rc) {
  case CFC_OK:
    return OAUTH2_APP_OK;
  case CFC_ERR_INVAL:
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  case CFC_ERR_NOMEM:
    return OAUTH2_APP_ERROR_MEMORY;
  case CFC_ERR_NOT_FOUND:
    return OAUTH2_APP_ERROR_NOT_FOUND;
  case CFC_ERR_NETWORK:
  case CFC_ERR_HTTP_STATUS:
  case CFC_ERR_CANCELLED:
    return OAUTH2_APP_ERROR_NETWORK;
  case CFC_ERR_AUTH:
    return OAUTH2_APP_ERROR_AUTH_FAILED;
  case CFC_ERR_PARSE:
    return OAUTH2_APP_ERROR_PARSE_FAILED;
  default:
    return OAUTH2_APP_ERROR_STORAGE_FAILED;
  }
}

/**
 * @brief Converts a hydrated `oauth2_room_user_row` into a fixed-buffer
 * `struct oauth2_user`.
 *
 * @param row Non-NULL Room row.
 * @param out_user Non-NULL destination user struct.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
static enum oauth2_app_error
oauth2_row_to_user(const struct oauth2_room_user_row *row,
                   struct oauth2_user *out_user) {
  enum oauth2_app_error rc;

  rc = oauth2_user_init(out_user);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(out_user->id, sizeof(out_user->id),
                          row->id ? row->id : "");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(out_user->username, sizeof(out_user->username),
                          row->username ? row->username : "");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(out_user->about_me, sizeof(out_user->about_me),
                          row->about_me ? row->about_me : "");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  out_user->role = (enum oauth2_user_role)row->role;
  out_user->sync_status = (enum oauth2_sync_status)row->sync_status;
  out_user->updated_at = (oauth2_uint64_t)row->updated_at;
  return OAUTH2_APP_OK;
}

/**
 * @brief Maps an `enum oauth2_app_error` code to `cfc_error_e`.
 *
 * @param rc App error code.
 * @return Corresponding `cfc_error_e`.
 */
static cfc_error_e oauth2_app_to_cfc_err(enum oauth2_app_error rc) {
  if (rc == OAUTH2_APP_OK) {
    return CFC_OK;
  }
  if (rc == OAUTH2_APP_ERROR_INVALID_PARAM) {
    return CFC_ERR_INVAL;
  }
  if (rc == OAUTH2_APP_ERROR_MEMORY) {
    return CFC_ERR_NOMEM;
  }
  return CFC_ERR_PARSE;
}

/**
 * @brief Maps a `c_orm_error_t` code to `cfc_error_e`.
 *
 * @param orm_rc `c-orm` error code.
 * @return Corresponding `cfc_error_e`.
 */
static cfc_error_e oauth2_orm_to_cfc_err(c_orm_error_t orm_rc) {
  return (orm_rc == C_ORM_OK) ? CFC_OK : CFC_ERR_NOMEM;
}

/**
 * @brief Heap-duplicates a C string using `c_orm_default_malloc` so
 * `cfc_room_entity_free_fields` can release hydrated/deserialized strings.
 *
 * @param src Source string.
 * @param out_dup Output pointer receiving duplicated string.
 * @return CFC_OK on success, or CFC_ERR_NOMEM.
 */
static cfc_error_e oauth2_orm_strdup(const char *src, char **out_dup) {
  size_t len = strlen(src);
  void *buf = NULL;
  c_orm_error_t orm_rc;

  orm_rc = c_orm_default_malloc(len + 1u, &buf);
  if (orm_rc != C_ORM_OK) {
    return oauth2_orm_to_cfc_err(orm_rc);
  }
  if (!buf) {
    return CFC_ERR_NOMEM;
  }
  memcpy(buf, src, len + 1u);
  *out_dup = (char *)buf;
  return CFC_OK;
}

/**
 * @brief `cfc_room_to_json_fn` codec serializing a `struct
 * oauth2_room_user_row` via `cdd-c`'s `oauth2_user_to_json`.
 *
 * @param entity Pointer to `struct oauth2_room_user_row`.
 * @param userdata Unused codec context.
 * @param out_json Output receiving heap JSON string.
 * @return CFC_OK on success, or error code.
 */
static CFC_NO_DISCARD cfc_error_e oauth2_room_to_json_cb(const void *entity,
                                                         void *userdata,
                                                         char **out_json) {
  const struct oauth2_room_user_row *row =
      (const struct oauth2_room_user_row *)entity;
  struct oauth2_user u;
  void *unused_ud = userdata;
  enum oauth2_app_error rc;

  userdata = unused_ud;
  rc = oauth2_row_to_user(row, &u);
  if (rc != OAUTH2_APP_OK) {
    return oauth2_app_to_cfc_err(rc);
  }
  rc = oauth2_user_to_json(&u, out_json);
  if (rc != OAUTH2_APP_OK) {
    return oauth2_app_to_cfc_err(rc);
  }
  return CFC_OK;
}

/**
 * @brief Coalesces a primary `cfc_error_e` with a secondary cleanup status.
 *
 * @param primary_err Primary c-frontend-core error status.
 * @param cleanup_err Secondary cleanup or destructor status.
 * @return `primary_err` if non-`CFC_OK`, else `cleanup_err`.
 */
static cfc_error_e oauth2_cfc_coalesce_destroy(cfc_error_e primary_err,
                                               cfc_error_e cleanup_err) {
  return (primary_err != CFC_OK) ? primary_err : cleanup_err;
}

/**
 * @brief Releases heap string fields of `row` via
 * `cfc_room_entity_free_fields`.
 *
 * @param row Non-NULL Room user row.
 * @return `CFC_OK` on success, or error code.
 */
static cfc_error_e
oauth2_room_row_fields_destroy(struct oauth2_room_user_row *row) {
  return cfc_room_entity_free_fields(&g_oauth2_room_user_meta, row);
}

/**
 * @brief Releases heap string fields of `row` and maps status to
 * `enum oauth2_app_error`.
 *
 * @param row Non-NULL Room user row.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error
oauth2_app_row_fields_destroy(struct oauth2_room_user_row *row) {
  return oauth2_map_cfc_err(
      cfc_room_entity_free_fields(&g_oauth2_room_user_meta, row));
}

/**
 * @brief Releases a `cfc_room_array_t` of user rows and maps status to
 * `enum oauth2_app_error`.
 *
 * @param arr Non-NULL Room array pointer.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error oauth2_room_array_destroy(cfc_room_array_t *arr) {
  return oauth2_map_cfc_err(cfc_room_array_free(&g_oauth2_room_user_meta, arr));
}

/**
 * @brief Destroys a `cfc_room_sync_t` handle and maps status to
 * `enum oauth2_app_error`.
 *
 * @param sync Non-NULL pointer to `cfc_room_sync_t *`.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error
oauth2_room_sync_handle_destroy(cfc_room_sync_t **sync) {
  return oauth2_map_cfc_err(cfc_room_sync_destroy(sync));
}

/**
 * @brief Destroys a `cfc_room_dao_t` handle and maps status to
 * `enum oauth2_app_error`.
 *
 * @param dao Non-NULL pointer to `cfc_room_dao_t *`.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error
oauth2_room_dao_handle_destroy(cfc_room_dao_t **dao) {
  return oauth2_map_cfc_err(cfc_room_dao_destroy(dao));
}

/**
 * @brief Closes a `cfc_room_db_t` handle and maps status to
 * `enum oauth2_app_error`.
 *
 * @param db Non-NULL pointer to `cfc_room_db_t *`.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error oauth2_room_db_handle_destroy(cfc_room_db_t **db) {
  return oauth2_map_cfc_err(cfc_room_db_close(db));
}

/**
 * @brief Releases heap string fields of `tok` and maps status to
 * `enum oauth2_app_error`.
 *
 * @param tok Non-NULL OAuth2 ORM token struct.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error
oauth2_orm_token_fields_destroy(c_orm_oauth2_token_t *tok) {
  return oauth2_map_cfc_err(
      cfc_room_entity_free_fields(&c_orm_token_meta, tok));
}

/**
 * @brief Releases a `cdd-c` `JSON_Value` and maps status to
 * `enum oauth2_app_error`.
 *
 * @param val Optional `JSON_Value` pointer.
 * @return `OAUTH2_APP_OK` on success, or `OAUTH2_APP_ERROR_MEMORY`.
 */
static enum oauth2_app_error oauth2_store_json_value_destroy(JSON_Value *val) {
  cdd_c_error_t jrc;
  if (!val) {
    return OAUTH2_APP_OK;
  }
  jrc = cdd_json_value_free(val);
  return (jrc == CDD_C_SUCCESS) ? OAUTH2_APP_OK : OAUTH2_APP_ERROR_MEMORY;
}

/**
 * @brief `cfc_room_from_json_fn` codec deserializing JSON into a
 * `struct oauth2_room_user_row` via `cdd-c`'s `oauth2_user_from_json`.
 *
 * @param json_str Input JSON object string.
 * @param userdata Unused codec context.
 * @param out_entity Output `struct oauth2_room_user_row *`.
 * @return CFC_OK on success, or error code.
 */
static CFC_NO_DISCARD cfc_error_e oauth2_room_from_json_cb(const char *json_str,
                                                           void *userdata,
                                                           void *out_entity) {
  struct oauth2_room_user_row *row = (struct oauth2_room_user_row *)out_entity;
  struct oauth2_user u;
  void *unused_ud = userdata;
  int partial_alloc = 0;
  enum oauth2_app_error rc;
  cfc_error_e cfc_rc = CFC_OK;

  userdata = unused_ud;
  rc = oauth2_user_from_json(json_str, &u);
  if (rc != OAUTH2_APP_OK) {
    return (rc == OAUTH2_APP_ERROR_MEMORY) ? CFC_ERR_NOMEM : CFC_ERR_PARSE;
  }

  /* Release any pre-existing strings when patching in-place */
  cfc_rc = cfc_room_entity_free_fields(&g_oauth2_room_user_meta, row);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  memset(row, 0, sizeof(*row));
  partial_alloc = 1;

  cfc_rc = oauth2_orm_strdup(u.id, &row->id);
  if (cfc_rc != CFC_OK) {
    goto cleanup;
  }
  cfc_rc = oauth2_orm_strdup(u.username, &row->username);
  if (cfc_rc != CFC_OK) {
    goto cleanup;
  }
  cfc_rc = oauth2_orm_strdup(u.about_me, &row->about_me);
  if (cfc_rc != CFC_OK) {
    goto cleanup;
  }
  row->role = (int32_t)u.role;
  row->sync_status = (int32_t)OAUTH2_SYNC_STATUS_SYNCED;
  row->updated_at = (int64_t)u.updated_at;
  partial_alloc = 0;

cleanup:
  if (partial_alloc) {
    cfc_rc = oauth2_cfc_coalesce_destroy(cfc_rc,
                                         oauth2_room_row_fields_destroy(row));
  }
  return cfc_rc;
}

/**
 * @brief `cfc_room_free_json_fn` releasing strings allocated by
 * `oauth2_user_to_json` (`cdd_reflect_to_json`).
 *
 * @param json_str Heap JSON string.
 * @param userdata Unused codec context.
 * @return CFC_OK.
 */
static CFC_NO_DISCARD cfc_error_e oauth2_room_free_json_cb(char *json_str,
                                                           void *userdata) {
  void *unused_ud = userdata;
  userdata = unused_ud;
  free(json_str);
  return CFC_OK;
}

/**
 * @brief Reloads `store->users[]` and `store->count` from `store->user_dao`.
 *
 * @param store Non-NULL offline store.
 * @return OAUTH2_APP_OK on success, or mapped error.
 */
static enum oauth2_app_error
oauth2_offline_store_refresh_cache(struct oauth2_offline_store *store) {
  cfc_room_array_t arr;
  const struct oauth2_room_user_row *rows = NULL;
  size_t i;
  size_t lim;
  int arr_loaded = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  memset(&arr, 0, sizeof(arr));
  rc = oauth2_map_cfc_err(cfc_room_dao_find_all(store->user_dao, &arr));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  arr_loaded = 1;

  rows = (const struct oauth2_room_user_row *)arr.data;
  lim = (arr.length < OAUTH2_MAX_STORED_USERS) ? arr.length
                                               : OAUTH2_MAX_STORED_USERS;
  store->count = 0;
  for (i = 0; i < lim; ++i) {
    rc = oauth2_row_to_user(&rows[i], &store->users[i]);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    store->count += 1u;
  }

cleanup:
  if (arr_loaded) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_room_array_destroy(&arr));
  }
  return rc;
}

/**
 * @brief Records a dirty mutation for `user_id` inside `_cfc_room_sync_outbox`
 * using a transient `cfc_room_sync_t` handle attached to `store->user_dao`.
 *
 * @param store Non-NULL offline store.
 * @param user_id Non-empty primary key user ID.
 * @param is_created Non-zero for `record_created`, 0 for `record_updated`.
 * @return OAUTH2_APP_OK on success, or mapped error.
 */
static enum oauth2_app_error
oauth2_offline_store_mark_outbox(struct oauth2_offline_store *store,
                                 const char *user_id, int is_created) {
  cfc_room_sync_config_t cfg;
  cfc_room_sync_t *sync = NULL;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  memset(&cfg, 0, sizeof(cfg));
  rc = oauth2_map_cfc_err(cfc_room_sync_create(store->user_dao, &cfg, &sync));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  if (is_created) {
    rc = oauth2_map_cfc_err(cfc_room_sync_record_created(sync, user_id));
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
  } else {
    rc = oauth2_map_cfc_err(cfc_room_sync_record_updated(sync, user_id));
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
  }

cleanup:
  if (sync != NULL) {
    rc = oauth2_error_coalesce_destroy(rc,
                                       oauth2_room_sync_handle_destroy(&sync));
  }
  return rc;
}

enum oauth2_app_error
oauth2_offline_store_init(struct oauth2_offline_store **out_store) {
  struct oauth2_offline_store *store = NULL;
  cfc_room_sync_config_t boot_cfg;
  cfc_room_sync_t *boot_sync = NULL;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (out_store == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  *out_store = NULL;

  store = (struct oauth2_offline_store *)malloc(
      sizeof(struct oauth2_offline_store));
  if (store == NULL) {
    return OAUTH2_APP_ERROR_MEMORY;
  }
  memset(store, 0, sizeof(*store));

  rc = oauth2_map_cfc_err(cfc_room_db_open_sqlite(":memory:", &store->room_db));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_map_cfc_err(
      cfc_room_db_execute(store->room_db, k_oauth2_users_ddl));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_map_cfc_err(cfc_room_dao_create(
      store->room_db, &g_oauth2_room_user_meta, &store->user_dao));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  /* Bootstrap _cfc_room_sync_outbox & _cfc_room_sync_cursor tables */
  memset(&boot_cfg, 0, sizeof(boot_cfg));
  rc = oauth2_map_cfc_err(
      cfc_room_sync_create(store->user_dao, &boot_cfg, &boot_sync));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_room_sync_handle_destroy(&boot_sync);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  *out_store = store;
  store = NULL;

cleanup:
  if (boot_sync != NULL) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_room_sync_handle_destroy(&boot_sync));
  }
  if (store != NULL) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_offline_store_destroy(store));
  }
  return rc;
}

enum oauth2_app_error
oauth2_offline_store_destroy(struct oauth2_offline_store *store) {
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (store == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  if (store->user_dao != NULL) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_room_dao_handle_destroy(&store->user_dao));
  }
  if (store->room_db != NULL) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_room_db_handle_destroy(&store->room_db));
  }
  free(store);
  return rc;
}

enum oauth2_app_error
oauth2_offline_store_upsert_user(struct oauth2_offline_store *store,
                                 const struct oauth2_user *user) {
  struct oauth2_room_user_row row;
  struct oauth2_user existing;
  cfc_error_e cfc_rc;
  enum oauth2_app_error rc;

  if (store == NULL || user == NULL || user->id[0] == '\0' ||
      user->username[0] == '\0') {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  /* If another ID already owns this username, remove stale ID first */
  rc = oauth2_offline_store_get_user_by_username(store, user->username,
                                                 &existing);
  if (rc != OAUTH2_APP_OK) {
    if (rc != OAUTH2_APP_ERROR_NOT_FOUND) {
      return rc;
    }
  } else if (strcmp(existing.id, user->id) != 0) {
    cfc_rc = cfc_room_dao_delete_by_id_string(store->user_dao, existing.id);
    if (cfc_rc != CFC_OK) {
      return oauth2_map_cfc_err(cfc_rc);
    }
  }

  if (store->count >= OAUTH2_MAX_STORED_USERS) {
    cfc_bool_e id_exists = CFC_FALSE;
    cfc_rc = cfc_room_dao_exists_string(store->user_dao, user->id, &id_exists);
    if (cfc_rc != CFC_OK) {
      return oauth2_map_cfc_err(cfc_rc);
    }
    if (id_exists == CFC_FALSE) {
      return OAUTH2_APP_ERROR_MEMORY;
    }
  }

  row.id = (char *)user->id;
  row.username = (char *)user->username;
  row.about_me = (char *)user->about_me;
  row.role = (int32_t)user->role;
  row.sync_status = (int32_t)user->sync_status;
  row.updated_at = (int64_t)user->updated_at;

  cfc_rc = cfc_room_dao_upsert(store->user_dao, &row);
  if (cfc_rc != CFC_OK) {
    return oauth2_map_cfc_err(cfc_rc);
  }

  if (user->sync_status == OAUTH2_SYNC_STATUS_MODIFIED_LOCALLY) {
    rc = oauth2_offline_store_mark_outbox(store, user->id, 0);
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
  }

  return oauth2_offline_store_refresh_cache(store);
}

enum oauth2_app_error
oauth2_offline_store_seed_defaults(struct oauth2_offline_store *store) {
  struct oauth2_user u;
  enum oauth2_app_error rc;

  if (store == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  rc = oauth2_user_init(&u);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.id, sizeof(u.id), "user_admin_01");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.username, sizeof(u.username), "admin");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(
      u.about_me, sizeof(u.about_me),
      "Core platform administrator with full system permissions.");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  u.role = OAUTH2_ROLE_ADMIN;
  u.sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  u.updated_at = (oauth2_uint64_t)time(NULL);
  rc = oauth2_offline_store_upsert_user(store, &u);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }

  rc = oauth2_user_init(&u);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.id, sizeof(u.id), "user_alice_02");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.username, sizeof(u.username), "offline_alice");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc =
      oauth2_safe_strcpy(u.about_me, sizeof(u.about_me),
                         "Field operator operating in an air-gapped facility.");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  u.role = OAUTH2_ROLE_USER;
  u.sync_status = OAUTH2_SYNC_STATUS_LOCAL_ONLY;
  u.updated_at = (oauth2_uint64_t)time(NULL);
  rc = oauth2_offline_store_upsert_user(store, &u);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }

  rc = oauth2_user_init(&u);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.id, sizeof(u.id), "user_bob_03");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.username, sizeof(u.username), "offline_bob");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(u.about_me, sizeof(u.about_me),
                          "Remote surveyor collecting telemetry in the field.");
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  u.role = OAUTH2_ROLE_USER;
  u.sync_status = OAUTH2_SYNC_STATUS_LOCAL_ONLY;
  u.updated_at = (oauth2_uint64_t)time(NULL);
  return oauth2_offline_store_upsert_user(store, &u);
}

enum oauth2_app_error
oauth2_offline_store_get_user_by_id(const struct oauth2_offline_store *store,
                                    const char *user_id,
                                    struct oauth2_user *out_user) {
  struct oauth2_room_user_row row;
  int has_row = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (store == NULL || user_id == NULL || out_user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  memset(&row, 0, sizeof(row));
  rc = oauth2_map_cfc_err(
      cfc_room_dao_find_by_id_string(store->user_dao, user_id, &row));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  has_row = 1;

  rc = oauth2_row_to_user(&row, out_user);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

cleanup:
  if (has_row) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_app_row_fields_destroy(&row));
  }
  return rc;
}

enum oauth2_app_error oauth2_offline_store_get_user_by_username(
    const struct oauth2_offline_store *store, const char *username,
    struct oauth2_user *out_user) {
  struct oauth2_room_user_row row;
  int has_row = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (store == NULL || username == NULL || out_user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  memset(&row, 0, sizeof(row));
  rc = oauth2_map_cfc_err(cfc_room_dao_find_one_by_string(
      store->user_dao, "username", username, &row));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  has_row = 1;

  rc = oauth2_row_to_user(&row, out_user);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

cleanup:
  if (has_row) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_app_row_fields_destroy(&row));
  }
  return rc;
}

enum oauth2_app_error
oauth2_offline_store_list_users(const struct oauth2_offline_store *store,
                                struct oauth2_user **out_users,
                                size_t *out_count) {
  if (store == NULL || out_users == NULL || out_count == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  *out_users = (struct oauth2_user *)store->users;
  *out_count = store->count;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_offline_store_update_about_me(struct oauth2_offline_store *store,
                                     const char *user_id,
                                     const char *new_about_me) {
  struct oauth2_user u;
  struct oauth2_room_user_row row;
  enum oauth2_app_error rc;
  cfc_error_e cfc_rc;

  if (store == NULL || user_id == NULL || new_about_me == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  rc = oauth2_offline_store_get_user_by_id(store, user_id, &u);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }

  rc = oauth2_safe_strcpy(u.about_me, sizeof(u.about_me), new_about_me);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  u.sync_status = OAUTH2_SYNC_STATUS_MODIFIED_LOCALLY;
  u.updated_at = (oauth2_uint64_t)time(NULL);

  row.id = u.id;
  row.username = u.username;
  row.about_me = u.about_me;
  row.role = (int32_t)u.role;
  row.sync_status = (int32_t)u.sync_status;
  row.updated_at = (int64_t)u.updated_at;

  cfc_rc = cfc_room_dao_update(store->user_dao, &row);
  if (cfc_rc != CFC_OK) {
    return oauth2_map_cfc_err(cfc_rc);
  }

  rc = oauth2_offline_store_mark_outbox(store, user_id, 0);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }

  return oauth2_offline_store_refresh_cache(store);
}

/**
 * @brief Initializes a `cfc_room_sync_config_t` wired to `client` and `cdd-c`
 * `oauth2_user_to_json` / `oauth2_user_from_json` codecs.
 *
 * @param client Optional OAuth2 client.
 * @param collection_url_buf Scratch buffer (>= 256 bytes) for collection URL.
 * @param collection_cap Capacity in bytes of `collection_url_buf`.
 * @param refresh_url_buf Scratch buffer (>= 256 bytes) for OAuth2 refresh URL.
 * @param refresh_cap Capacity in bytes of `refresh_url_buf`.
 * @param token Optional `c_orm_oauth2_token_t` pointer.
 * @param conflict_policy Conflict resolution policy.
 * @param progress_binding Optional `CmpProgressBinding`.
 * @param out_cfg Output `cfc_room_sync_config_t`.
 * @return OAUTH2_APP_OK on success.
 */
static enum oauth2_app_error
oauth2_prepare_sync_cfg(struct oauth2_client *client, char *collection_url_buf,
                        size_t collection_cap, char *refresh_url_buf,
                        size_t refresh_cap, c_orm_oauth2_token_t *token,
                        cfc_room_conflict_policy_e conflict_policy,
                        struct CmpProgressBinding *progress_binding,
                        cfc_room_sync_config_t *out_cfg) {
  memset(out_cfg, 0, sizeof(*out_cfg));
  out_cfg->conflict_policy = conflict_policy;
  out_cfg->progress_binding = progress_binding;
  out_cfg->updated_at_column = "updated_at";
  out_cfg->json_codec.to_json_fn = oauth2_room_to_json_cb;
  out_cfg->json_codec.from_json_fn = oauth2_room_from_json_cb;
  out_cfg->json_codec.free_json_fn = oauth2_room_free_json_cb;

  if (client) {
    const char *base = NULL;
    enum oauth2_app_error rc = oauth2_client_get_base_url(client, &base);
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
#if defined(_MSC_VER)
    sprintf_s(collection_url_buf, collection_cap, "%s/api/v1/users", base);
    sprintf_s(refresh_url_buf, refresh_cap, "%s/oauth/token", base);
#else
    (collection_cap < 1u)
        ? (collection_url_buf[0] = '\0')
        : sprintf(collection_url_buf, "%s/api/v1/users", base);
    (refresh_cap < 1u) ? (refresh_url_buf[0] = '\0')
                       : sprintf(refresh_url_buf, "%s/oauth/token", base);
#endif
    out_cfg->http_client = &client->http;
    out_cfg->collection_url = collection_url_buf;
    if (token) {
      out_cfg->oauth2_token = token;
      out_cfg->oauth2_refresh_url = refresh_url_buf;
      out_cfg->oauth2_client_id = "c-multiplatform-app";
    }
  }
  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_offline_store_sync_with_client(
    struct oauth2_offline_store *store, struct oauth2_client *client,
    struct oauth2_session *session, cfc_room_conflict_policy_e conflict_policy,
    struct CmpProgressBinding *progress_binding, size_t *out_synced_count) {
  char collection_url[256];
  char refresh_url[256];
  cfc_room_sync_config_t cfg;
  cfc_room_sync_t *sync = NULL;
  c_orm_oauth2_token_t orm_tok;
  int has_tok = 0;
  int tok_fields_alloc = 0;
  size_t pending_before = 0;
  size_t pending_after = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (store == NULL || client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (out_synced_count) {
    *out_synced_count = 0;
  }
  memset(&orm_tok, 0, sizeof(orm_tok));

  if (session && session->access_token[0] != '\0') {
    int64_t now_ts = 0;
    c_orm_error_t trc;
    trc = c_orm_oauth2_get_current_timestamp(&now_ts);
    if (trc != C_ORM_OK) {
      if (trc == C_ORM_ERROR_MEMORY) {
        return oauth2_map_cfc_err(oauth2_orm_to_cfc_err(trc));
      }
      now_ts = (int64_t)time(NULL);
    }
    tok_fields_alloc = 1;
    rc = oauth2_map_cfc_err(
        oauth2_orm_strdup(session->access_token, &orm_tok.access_token));
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    rc = oauth2_map_cfc_err(
        oauth2_orm_strdup(session->refresh_token, &orm_tok.refresh_token));
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    rc = oauth2_map_cfc_err(oauth2_orm_strdup(
        session->token_type[0] ? session->token_type : "Bearer",
        &orm_tok.token_type));
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    orm_tok.created_at = now_ts;
    orm_tok.expires_in =
        (session->expires_in > 0) ? (int32_t)session->expires_in : 3600;
    has_tok = 1;
  }

  rc = oauth2_prepare_sync_cfg(client, collection_url, sizeof(collection_url),
                               refresh_url, sizeof(refresh_url),
                               has_tok ? &orm_tok : NULL, conflict_policy,
                               progress_binding, &cfg);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_map_cfc_err(cfc_room_sync_create(store->user_dao, &cfg, &sync));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_map_cfc_err(
      cfc_room_sync_get_pending_count(sync, &pending_before));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_map_cfc_err(cfc_room_sync_run(sync));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc =
      oauth2_map_cfc_err(cfc_room_sync_get_pending_count(sync, &pending_after));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_room_sync_handle_destroy(&sync);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  if (has_tok && session && orm_tok.access_token) {
    rc =
        oauth2_safe_strcpy(session->access_token, sizeof(session->access_token),
                           orm_tok.access_token);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
  }
  if (tok_fields_alloc) {
    tok_fields_alloc = 0;
    rc = oauth2_orm_token_fields_destroy(&orm_tok);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
  }

  /* Mark newly synced rows as OAUTH2_SYNC_STATUS_SYNCED in SQLite */
  rc = oauth2_map_cfc_err(cfc_room_db_execute(
      store->room_db, "UPDATE users SET sync_status = 0 WHERE sync_status = 1 "
                      "AND id NOT IN (SELECT pk_text FROM "
                      "_cfc_room_sync_outbox WHERE sync_state != 0);"));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  if (out_synced_count) {
    *out_synced_count = (pending_before >= pending_after)
                            ? (pending_before - pending_after)
                            : 0;
  }

  rc = oauth2_offline_store_refresh_cache(store);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

cleanup:
  if (sync != NULL) {
    rc = oauth2_error_coalesce_destroy(rc,
                                       oauth2_room_sync_handle_destroy(&sync));
  }
  if (tok_fields_alloc) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_orm_token_fields_destroy(&orm_tok));
  }
  return rc;
}

enum oauth2_app_error oauth2_offline_store_handle_sse_event(
    struct oauth2_offline_store *store, struct oauth2_client *client,
    const struct c_abstract_http_sse_event *ev) {
  char collection_url[256];
  char refresh_url[256];
  cfc_room_sync_config_t cfg;
  cfc_room_sync_t *sync = NULL;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (!store || !ev) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  rc = oauth2_prepare_sync_cfg(client, collection_url, sizeof(collection_url),
                               refresh_url, sizeof(refresh_url), NULL,
                               CFC_CONFLICT_SERVER_WINS, NULL, &cfg);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_map_cfc_err(cfc_room_sync_create(store->user_dao, &cfg, &sync));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_map_cfc_err(cfc_room_sync_handle_sse_event(sync, ev));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_room_sync_handle_destroy(&sync);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_offline_store_refresh_cache(store);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

cleanup:
  if (sync != NULL) {
    rc = oauth2_error_coalesce_destroy(rc,
                                       oauth2_room_sync_handle_destroy(&sync));
  }
  return rc;
}

enum oauth2_app_error oauth2_offline_store_handle_ws_event(
    struct oauth2_offline_store *store, struct oauth2_client *client,
    const struct c_abstract_http_ws_event *ev) {
  char collection_url[256];
  char refresh_url[256];
  cfc_room_sync_config_t cfg;
  cfc_room_sync_t *sync = NULL;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (!store || !ev) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  rc = oauth2_prepare_sync_cfg(client, collection_url, sizeof(collection_url),
                               refresh_url, sizeof(refresh_url), NULL,
                               CFC_CONFLICT_SERVER_WINS, NULL, &cfg);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_map_cfc_err(cfc_room_sync_create(store->user_dao, &cfg, &sync));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_map_cfc_err(cfc_room_sync_handle_ws_event(sync, ev));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_room_sync_handle_destroy(&sync);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_offline_store_refresh_cache(store);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

cleanup:
  if (sync != NULL) {
    rc = oauth2_error_coalesce_destroy(rc,
                                       oauth2_room_sync_handle_destroy(&sync));
  }
  return rc;
}

enum oauth2_app_error
oauth2_offline_store_save_to_file(const struct oauth2_offline_store *store,
                                  const char *file_path) {
  JSON_Value *root_val = NULL;
  JSON_Value *user_val = NULL;
  size_t i;
  cdd_c_error_t jrc;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (store == NULL || file_path == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  jrc = cdd_json_value_init_array(&root_val);
  if (jrc != CDD_C_SUCCESS) {
    return OAUTH2_APP_ERROR_MEMORY;
  }

  for (i = 0; i < store->count; ++i) {
    user_val = NULL;
    jrc = cdd_json_value_init_object(&user_val);
    if (jrc != CDD_C_SUCCESS) {
      rc = OAUTH2_APP_ERROR_MEMORY;
      goto cleanup;
    }
    rc = oauth2_user_to_json_object(&store->users[i], user_val->object_val);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    jrc = cdd_json_array_append_value(root_val->array_val, user_val);
    if (jrc != CDD_C_SUCCESS) {
      rc = OAUTH2_APP_ERROR_MEMORY;
      goto cleanup;
    }
    user_val = NULL;
  }

  jrc = cdd_json_serialize_to_file_pretty(root_val, file_path);
  if (jrc != CDD_C_SUCCESS) {
    rc = OAUTH2_APP_ERROR_STORAGE_FAILED;
    goto cleanup;
  }

cleanup:
  if (user_val) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_store_json_value_destroy(user_val));
  }
  if (root_val) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_store_json_value_destroy(root_val));
  }
  return rc;
}

enum oauth2_app_error
oauth2_offline_store_load_from_file(struct oauth2_offline_store *store,
                                    const char *file_path) {
  JSON_Value *root_val = NULL;
  JSON_Array *arr = NULL;
  size_t i;
  cdd_c_error_t jrc;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (store == NULL || file_path == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  jrc = cdd_json_parse_file(file_path, &root_val);
  if (jrc != CDD_C_SUCCESS) {
    return (jrc == CDD_C_ERROR_MEMORY) ? OAUTH2_APP_ERROR_MEMORY
                                       : OAUTH2_APP_ERROR_STORAGE_FAILED;
  }

  if (root_val->type != JSONArray) {
    rc = OAUTH2_APP_ERROR_PARSE_FAILED;
    goto cleanup;
  }
  arr = root_val->array_val;

  rc = oauth2_map_cfc_err(cfc_room_dao_delete_all(store->user_dao));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  store->count = 0;

  for (i = 0; i < arr->count && i < OAUTH2_MAX_STORED_USERS; ++i) {
    const JSON_Value *item_val = arr->items[i];
    struct oauth2_user u;

    if (item_val->type != JSONObject) {
      continue;
    }
    rc = oauth2_user_from_json_object(item_val->object_val, &u);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    if (u.id[0] == '\0' || u.username[0] == '\0') {
      continue;
    }
    rc = oauth2_offline_store_upsert_user(store, &u);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
  }

cleanup:
  if (root_val) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_store_json_value_destroy(root_val));
  }
  return rc;
}
