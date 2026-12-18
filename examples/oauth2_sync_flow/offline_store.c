/**
 * @file offline_store.c
 * @brief Offline user repository and Room DAO CRUD operations backed by
 * `cfc_room_db_t` and `cfc_room_dao_t`.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "offline_store_internal.h"
/* clang-format on */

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

const c_orm_table_meta_t g_oauth2_room_user_meta = C_ORM_DEFINE_MODEL(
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

enum oauth2_app_error oauth2_map_cfc_err(cfc_error_e cfc_rc) {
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

cfc_error_e oauth2_orm_to_cfc_err(c_orm_error_t orm_rc) {
  return (orm_rc == C_ORM_OK) ? CFC_OK : CFC_ERR_NOMEM;
}

cfc_error_e oauth2_orm_strdup(const char *src, char **out_dup) {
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

enum oauth2_app_error oauth2_row_to_user(const struct oauth2_room_user_row *row,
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

enum oauth2_app_error oauth2_room_sync_handle_destroy(cfc_room_sync_t **sync) {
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

enum oauth2_app_error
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

enum oauth2_app_error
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
