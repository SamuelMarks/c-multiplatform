/**
 * @file offline_store_sync.c
 * @brief Room bidirectional synchronization coordinator (`cfc_room_sync_t`),
 * SSE/WebSocket real-time event handlers, and `cdd-c` JSON snapshot persistence
 * for the OAuth2 offline store.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "c_cdd/json_dom.h"
#include "offline_store_internal.h"
/* clang-format on */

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
