/**
 * @file oauth2_client.c
 * @brief OAuth2 REST client with `c-abstract-http` transport and `cdd-c` JSON
 * serialization for `cfc_room_sync_t` integration.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "c_cdd/json_dom.h"
#include "oauth2_client.h"
/* clang-format on */

/**
 * @brief Maps an `enum oauth2_app_error` to `c_abstract_http_error_t`.
 *
 * @param rc App error code.
 * @return Corresponding HTTP transport error code.
 */
static c_abstract_http_error_t
oauth2_app_to_http_err(enum oauth2_app_error rc) {
  if (rc == OAUTH2_APP_OK) {
    return C_ABSTRACT_HTTP_SUCCESS;
  }
  if (rc == OAUTH2_APP_ERROR_INVALID_PARAM) {
    return C_ABSTRACT_HTTP_ERR_INVAL;
  }
  if (rc == OAUTH2_APP_ERROR_NETWORK) {
    return C_ABSTRACT_HTTP_ERR_IO;
  }
  return C_ABSTRACT_HTTP_ERR_NOMEM;
}

/**
 * @brief Maps a `c_abstract_http_error_t` to `enum oauth2_app_error`.
 *
 * @param hrc HTTP error code.
 * @return Corresponding OAuth2 app error code.
 */
static enum oauth2_app_error
oauth2_http_to_app_err(c_abstract_http_error_t hrc) {
  if (hrc == C_ABSTRACT_HTTP_SUCCESS) {
    return OAUTH2_APP_OK;
  }
  if (hrc == C_ABSTRACT_HTTP_ERR_INVAL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (hrc == C_ABSTRACT_HTTP_ERR_IO) {
    return OAUTH2_APP_ERROR_NETWORK;
  }
  return OAUTH2_APP_ERROR_MEMORY;
}

/**
 * @brief Coalesces a primary `c_abstract_http_error_t` with a secondary
 * destructor status.
 *
 * @param primary_err Primary HTTP transport error status.
 * @param cleanup_err Secondary cleanup or destructor status.
 * @return `primary_err` if non-`C_ABSTRACT_HTTP_SUCCESS`, else `cleanup_err`.
 */
static c_abstract_http_error_t
oauth2_http_error_coalesce_destroy(c_abstract_http_error_t primary_err,
                                   c_abstract_http_error_t cleanup_err) {
  return (primary_err != C_ABSTRACT_HTTP_SUCCESS) ? primary_err : cleanup_err;
}

/**
 * @brief Releases an `HttpClient` transport and maps its status to
 * `enum oauth2_app_error`.
 *
 * @param http Non-NULL HTTP client handle.
 * @return `OAUTH2_APP_OK` on success, or mapped error code.
 */
static enum oauth2_app_error
oauth2_http_client_destroy(struct HttpClient *http) {
  return oauth2_http_to_app_err(http_client_free(http));
}

/**
 * @brief Releases a `cdd-c` `JSON_Value` and maps its status to
 * `enum oauth2_app_error`.
 *
 * @param val Optional `JSON_Value` pointer.
 * @return `OAUTH2_APP_OK` on success, or `OAUTH2_APP_ERROR_MEMORY`.
 */
static enum oauth2_app_error oauth2_cdd_json_value_destroy(JSON_Value *val) {
  cdd_c_error_t jrc;
  if (!val) {
    return OAUTH2_APP_OK;
  }
  jrc = cdd_json_value_free(val);
  return (jrc == CDD_C_SUCCESS) ? OAUTH2_APP_OK : OAUTH2_APP_ERROR_MEMORY;
}

/**
 * @brief Allocates and populates a `struct HttpResponse` with a UTF-8 JSON
 * body.
 *
 * @param status_code HTTP status code.
 * @param body_str Optional NUL-terminated JSON payload (NULL for empty body).
 * @param out_res Non-NULL output pointer receiving allocated response.
 * @return C_ABSTRACT_HTTP_SUCCESS on success, or C_ABSTRACT_HTTP_ERR_NOMEM.
 */
static c_abstract_http_error_t
oauth2_build_http_response(int status_code, const char *body_str,
                           struct HttpResponse **out_res) {
  struct HttpResponse *res = NULL;
  char *copy = NULL;
  int res_inited = 0;
  c_abstract_http_error_t hrc = C_ABSTRACT_HTTP_SUCCESS;

  res = (struct HttpResponse *)calloc(1u, sizeof(struct HttpResponse));
  if (!res) {
    return C_ABSTRACT_HTTP_ERR_NOMEM;
  }
  hrc = http_response_init(res);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    goto cleanup;
  }
  res_inited = 1;
  res->status_code = status_code;

  if (body_str) {
    size_t len = strlen(body_str);
    copy = (char *)malloc(len + 1u);
    if (!copy) {
      hrc = C_ABSTRACT_HTTP_ERR_NOMEM;
      goto cleanup;
    }
    memcpy(copy, body_str, len + 1u);
    res->body = copy;
    copy = NULL;
    res->body_len = len;
  }

  *out_res = res;
  res = NULL;

cleanup:
  if (copy) {
    free(copy);
  }
  if (res) {
    if (res_inited) {
      hrc = oauth2_http_error_coalesce_destroy(hrc, http_response_free(res));
    }
    free(res);
  }
  return hrc;
}

/**
 * @brief Serializes `client->server_users` into a JSON array string via
 * `cdd-c` (`oauth2_user_to_json_object` + `cdd_json_serialize_to_string`).
 *
 * @param client Non-NULL client instance.
 * @param out_json Non-NULL output receiving heap JSON array string.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
static enum oauth2_app_error
oauth2_serialize_server_users(const struct oauth2_client *client,
                              char **out_json) {
  JSON_Value *root_val = NULL;
  JSON_Value *u_val = NULL;
  size_t i;
  cdd_c_error_t jrc;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  jrc = cdd_json_value_init_array(&root_val);
  if (jrc != CDD_C_SUCCESS) {
    return OAUTH2_APP_ERROR_MEMORY;
  }

  for (i = 0; i < client->server_user_count; ++i) {
    u_val = NULL;
    jrc = cdd_json_value_init_object(&u_val);
    if (jrc != CDD_C_SUCCESS) {
      rc = OAUTH2_APP_ERROR_MEMORY;
      goto cleanup;
    }
    rc =
        oauth2_user_to_json_object(&client->server_users[i], u_val->object_val);
    if (rc != OAUTH2_APP_OK) {
      goto cleanup;
    }
    jrc = cdd_json_array_append_value(root_val->array_val, u_val);
    if (jrc != CDD_C_SUCCESS) {
      rc = OAUTH2_APP_ERROR_MEMORY;
      goto cleanup;
    }
    u_val = NULL;
  }

  jrc = cdd_json_serialize_to_string(root_val, out_json);
  if (jrc != CDD_C_SUCCESS) {
    rc = OAUTH2_APP_ERROR_MEMORY;
    goto cleanup;
  }

cleanup:
  if (u_val) {
    rc =
        oauth2_error_coalesce_destroy(rc, oauth2_cdd_json_value_destroy(u_val));
  }
  if (root_val) {
    rc = oauth2_error_coalesce_destroy(rc,
                                       oauth2_cdd_json_value_destroy(root_val));
  }
  return rc;
}

/**
 * @brief Parses an incoming JSON user body, distinguishing OOM from malformed
 * JSON.
 *
 * @param body_copy NUL-terminated request body string.
 * @param out_bad_json Non-NULL output flag set to 1 on malformed JSON.
 * @param out_user Non-NULL destination user structure.
 * @return `C_ABSTRACT_HTTP_SUCCESS` on parsed or malformed JSON, or
 * `C_ABSTRACT_HTTP_ERR_NOMEM` on allocation failure.
 */
static c_abstract_http_error_t
oauth2_parse_incoming_user(const char *body_copy, int *out_bad_json,
                           struct oauth2_user *out_user) {
  enum oauth2_app_error rc;

  *out_bad_json = 0;
  rc = oauth2_user_from_json(body_copy, out_user);
  if (rc != OAUTH2_APP_OK) {
    if (rc == OAUTH2_APP_ERROR_MEMORY) {
      return oauth2_app_to_http_err(rc);
    }
    *out_bad_json = 1;
    return C_ABSTRACT_HTTP_SUCCESS;
  }
  return C_ABSTRACT_HTTP_SUCCESS;
}

/**
 * @brief `c-abstract-http` transport callback serving `/oauth/token` and
 * `/api/v1/users` REST endpoints for `cfc_room_sync_t`.
 *
 * @param transport Pointer to `struct oauth2_client`.
 * @param req Incoming HTTP request.
 * @param out_res Output HTTP response pointer.
 * @return `C_ABSTRACT_HTTP_SUCCESS` on HTTP response, or network/memory error.
 */
static c_abstract_http_error_t
oauth2_client_http_send(struct HttpTransportContext *transport,
                        const struct HttpRequest *req,
                        struct HttpResponse **out_res) {
  struct oauth2_client *client = (struct oauth2_client *)transport;
  const char *body_text = NULL;
  char *json_out = NULL;
  char *body_copy = NULL;
  c_abstract_http_error_t hrc = C_ABSTRACT_HTTP_SUCCESS;

  if (!client || !req || !req->url || !out_res) {
    return C_ABSTRACT_HTTP_ERR_INVAL;
  }
  if (client->simulate_network_failure) {
    return C_ABSTRACT_HTTP_ERR_IO;
  }

  body_text = (const char *)req->body;

  /* 1. OAuth2 Token Refresh Endpoint: POST .../oauth/token */
  if (strstr(req->url, "/oauth/token") != NULL) {
    client->token_refresh_count += 1;
    if (body_text &&
        (strstr(body_text, "refresh_token_admin_live_abc") != NULL ||
         strstr(body_text, "refresh_token_charlie_live_abc") != NULL)) {
      return oauth2_build_http_response(
          200,
          "{\"access_token\":\"renewed_token_admin_live_123\","
          "\"refresh_token\":\"refresh_token_admin_live_abc\","
          "\"token_type\":\"Bearer\",\"expires_in\":3600}",
          out_res);
    }
    return oauth2_build_http_response(401, "{\"error\":\"invalid_grant\"}",
                                      out_res);
  }

  /* 2. Simulated one-shot HTTP 401 triggering cfc_room_sync OAuth2 refresh */
  if (client->simulate_unauthorized_once) {
    client->simulate_unauthorized_once = 0;
    return oauth2_build_http_response(401, "{\"error\":\"token_expired\"}",
                                      out_res);
  }

  /* 3. Simulated one-shot HTTP 409 Conflict returning server entity JSON */
  if (client->simulate_conflict_once &&
      (req->method == HTTP_POST || req->method == HTTP_PUT ||
       req->method == HTTP_PATCH)) {
    size_t idx = 0;
    const char *slash = strrchr(req->url, '/');
    client->simulate_conflict_once = 0;
    if (slash && slash[1] != '\0') {
      size_t k;
      for (k = 0; k < client->server_user_count; ++k) {
        if (strcmp(client->server_users[k].id, slash + 1) == 0) {
          idx = k;
          break;
        }
      }
    }
    hrc = oauth2_app_to_http_err(
        oauth2_user_to_json(&client->server_users[idx], &json_out));
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      goto cleanup;
    }
    hrc = oauth2_build_http_response(409, json_out, out_res);
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      goto cleanup;
    }
    goto cleanup;
  }

  /* 4. POST / PUT / PATCH /api/v1/users[/:id] */
  if (req->method == HTTP_POST || req->method == HTTP_PUT ||
      req->method == HTTP_PATCH) {
    struct oauth2_user incoming;
    int bad_json = 0;

    if (!body_text || req->body_len == 0) {
      return oauth2_build_http_response(400, "{\"error\":\"empty_body\"}",
                                        out_res);
    }
    body_copy = (char *)malloc(req->body_len + 1u);
    if (!body_copy) {
      hrc = C_ABSTRACT_HTTP_ERR_NOMEM;
      goto cleanup;
    }
    memcpy(body_copy, body_text, req->body_len);
    body_copy[req->body_len] = '\0';

    hrc = oauth2_parse_incoming_user(body_copy, &bad_json, &incoming);
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      goto cleanup;
    }
    if (bad_json) {
      hrc = oauth2_build_http_response(400, "{\"error\":\"invalid_json\"}",
                                       out_res);
      if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
        goto cleanup;
      }
      goto cleanup;
    }

    incoming.sync_status = OAUTH2_SYNC_STATUS_SYNCED;
    hrc = oauth2_app_to_http_err(oauth2_client_upsert_user(client, &incoming));
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      goto cleanup;
    }

    hrc = oauth2_app_to_http_err(oauth2_user_to_json(&incoming, &json_out));
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      goto cleanup;
    }
    hrc = oauth2_build_http_response((req->method == HTTP_POST) ? 201 : 200,
                                     json_out, out_res);
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      goto cleanup;
    }
    goto cleanup;
  }

  /* 5. DELETE /api/v1/users/:id */
  if (req->method == HTTP_DELETE) {
    const char *slash = strrchr(req->url, '/');
    if (slash && slash[1] != '\0') {
      size_t i;
      for (i = 0; i < client->server_user_count; ++i) {
        if (strcmp(client->server_users[i].id, slash + 1) == 0) {
          size_t j;
          for (j = i + 1u; j < client->server_user_count; ++j) {
            client->server_users[j - 1u] = client->server_users[j];
          }
          client->server_user_count -= 1u;
          break;
        }
      }
    }
    return oauth2_build_http_response(204, NULL, out_res);
  }

  /* 6. GET /api/v1/users[?since=...] */
  hrc =
      oauth2_app_to_http_err(oauth2_serialize_server_users(client, &json_out));
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    goto cleanup;
  }
  hrc = oauth2_build_http_response(200, json_out, out_res);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    goto cleanup;
  }

cleanup:
  if (body_copy) {
    free(body_copy);
  }
  if (json_out) {
    free(json_out);
  }
  return hrc;
}

enum oauth2_app_error oauth2_client_init(const char *base_url,
                                         struct oauth2_client **out_client) {
  struct oauth2_client *cli = NULL;
  int http_inited = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (out_client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  *out_client = NULL;

  cli = (struct oauth2_client *)malloc(sizeof(struct oauth2_client));
  if (cli == NULL) {
    return OAUTH2_APP_ERROR_MEMORY;
  }

  memset(cli, 0, sizeof(struct oauth2_client));
  rc = oauth2_http_to_app_err(http_client_init(&cli->http));
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  http_inited = 1;
  cli->http.transport = (struct HttpTransportContext *)cli;
  cli->http.send = oauth2_client_http_send;

  rc = oauth2_safe_strcpy(cli->base_url, sizeof(cli->base_url),
                          (base_url != NULL) ? base_url
                                             : "http://127.0.0.1:8080");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_user_init(&cli->server_users[0]);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_safe_strcpy(cli->server_users[0].id,
                          sizeof(cli->server_users[0].id), "srv_user_admin");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc =
      oauth2_safe_strcpy(cli->server_users[0].username,
                         sizeof(cli->server_users[0].username), "online_admin");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_safe_strcpy(
      cli->server_users[0].about_me, sizeof(cli->server_users[0].about_me),
      "Online production administrator for c-rest-framework cluster.");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  cli->server_users[0].role = OAUTH2_ROLE_ADMIN;
  cli->server_users[0].sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  cli->server_users[0].updated_at = (oauth2_uint64_t)time(NULL);

  rc = oauth2_user_init(&cli->server_users[1]);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_safe_strcpy(cli->server_users[1].id,
                          sizeof(cli->server_users[1].id), "srv_user_charlie");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_safe_strcpy(cli->server_users[1].username,
                          sizeof(cli->server_users[1].username),
                          "online_charlie");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_safe_strcpy(cli->server_users[1].about_me,
                          sizeof(cli->server_users[1].about_me),
                          "Cloud platform engineer maintaining microservices.");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  cli->server_users[1].role = OAUTH2_ROLE_USER;
  cli->server_users[1].sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  cli->server_users[1].updated_at = (oauth2_uint64_t)time(NULL);

  cli->server_user_count = 2;
  *out_client = cli;
  cli = NULL;

cleanup:
  if (cli != NULL) {
    if (http_inited) {
      rc = oauth2_error_coalesce_destroy(
          rc, oauth2_http_client_destroy(&cli->http));
    }
    free(cli);
  }
  return rc;
}

enum oauth2_app_error oauth2_client_destroy(struct oauth2_client *client) {
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  if (client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  rc = oauth2_error_coalesce_destroy(rc,
                                     oauth2_http_client_destroy(&client->http));
  free(client);
  return rc;
}

enum oauth2_app_error
oauth2_client_set_network_failure(struct oauth2_client *client, int enable) {
  if (client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  client->simulate_network_failure = enable;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_client_set_unauthorized_once(struct oauth2_client *client, int enable) {
  if (client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  client->simulate_unauthorized_once = enable;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_client_set_conflict_once(struct oauth2_client *client, int enable) {
  if (client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  client->simulate_conflict_once = enable;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_client_get_http_client(struct oauth2_client *client,
                              struct HttpClient **out_http) {
  if (client == NULL || out_http == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  *out_http = &client->http;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_client_set_base_url(struct oauth2_client *client,
                                                 const char *new_url) {
  if (client == NULL || new_url == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  return oauth2_safe_strcpy(client->base_url, sizeof(client->base_url),
                            new_url);
}

enum oauth2_app_error
oauth2_client_get_base_url(const struct oauth2_client *client,
                           const char **out_url) {
  if (client == NULL || out_url == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  *out_url = client->base_url;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_client_upsert_user(struct oauth2_client *client,
                          const struct oauth2_user *user) {
  size_t i;
  enum oauth2_app_error rc;

  if (client == NULL || user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (client->simulate_network_failure) {
    return OAUTH2_APP_ERROR_NETWORK;
  }

  for (i = 0; i < client->server_user_count; ++i) {
    if (strcmp(client->server_users[i].id, user->id) == 0) {
      rc = oauth2_safe_strcpy(client->server_users[i].username,
                              sizeof(client->server_users[i].username),
                              user->username);
      if (rc != OAUTH2_APP_OK) {
        return rc;
      }
      rc = oauth2_safe_strcpy(client->server_users[i].about_me,
                              sizeof(client->server_users[i].about_me),
                              user->about_me);
      if (rc != OAUTH2_APP_OK) {
        return rc;
      }
      client->server_users[i].role = user->role;
      client->server_users[i].sync_status = OAUTH2_SYNC_STATUS_SYNCED;
      client->server_users[i].updated_at = (user->updated_at > 0)
                                               ? user->updated_at
                                               : (oauth2_uint64_t)time(NULL);
      return OAUTH2_APP_OK;
    }
  }

  if (client->server_user_count >= OAUTH2_CLIENT_MAX_USERS) {
    return OAUTH2_APP_ERROR_MEMORY;
  }

  i = client->server_user_count;
  rc = oauth2_user_init(&client->server_users[i]);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(client->server_users[i].id,
                          sizeof(client->server_users[i].id), user->id);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(client->server_users[i].username,
                          sizeof(client->server_users[i].username),
                          user->username);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_safe_strcpy(client->server_users[i].about_me,
                          sizeof(client->server_users[i].about_me),
                          user->about_me);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  client->server_users[i].role = user->role;
  client->server_users[i].sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  client->server_users[i].updated_at =
      (user->updated_at > 0) ? user->updated_at : (oauth2_uint64_t)time(NULL);
  client->server_user_count++;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error
oauth2_client_login_password(struct oauth2_client *client, const char *username,
                             const char *password,
                             struct oauth2_session *out_session) {
  enum oauth2_app_error rc;

  if (client == NULL || username == NULL || password == NULL ||
      out_session == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (client->simulate_network_failure) {
    return OAUTH2_APP_ERROR_NETWORK;
  }

  rc = oauth2_session_init(out_session);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }

  if (strcmp(username, "online_admin") == 0 &&
      strcmp(password, "password") == 0) {
    rc = oauth2_safe_strcpy(out_session->access_token,
                            sizeof(out_session->access_token),
                            "bearer_token_admin_live_xyz");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    rc = oauth2_safe_strcpy(out_session->refresh_token,
                            sizeof(out_session->refresh_token),
                            "refresh_token_admin_live_abc");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    rc = oauth2_safe_strcpy(out_session->token_type,
                            sizeof(out_session->token_type), "Bearer");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    rc = oauth2_safe_strcpy(out_session->user_id, sizeof(out_session->user_id),
                            "srv_user_admin");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    out_session->expires_in = 3600;
    return OAUTH2_APP_OK;
  }
  if (strcmp(username, "online_charlie") == 0 &&
      strcmp(password, "password") == 0) {
    rc = oauth2_safe_strcpy(out_session->access_token,
                            sizeof(out_session->access_token),
                            "bearer_token_charlie_live_xyz");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    rc = oauth2_safe_strcpy(out_session->refresh_token,
                            sizeof(out_session->refresh_token),
                            "refresh_token_charlie_live_abc");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    rc = oauth2_safe_strcpy(out_session->token_type,
                            sizeof(out_session->token_type), "Bearer");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    rc = oauth2_safe_strcpy(out_session->user_id, sizeof(out_session->user_id),
                            "srv_user_charlie");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    out_session->expires_in = 3600;
    return OAUTH2_APP_OK;
  }

  return OAUTH2_APP_ERROR_AUTH_FAILED;
}

enum oauth2_app_error
oauth2_client_refresh_token(struct oauth2_client *client,
                            const char *refresh_token,
                            struct oauth2_session *out_session) {
  enum oauth2_app_error rc;

  if (client == NULL || refresh_token == NULL || out_session == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (client->simulate_network_failure) {
    return OAUTH2_APP_ERROR_NETWORK;
  }

  if (strcmp(refresh_token, "refresh_token_admin_live_abc") == 0) {
    rc = oauth2_safe_strcpy(out_session->access_token,
                            sizeof(out_session->access_token),
                            "renewed_token_admin_live_123");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    out_session->expires_in = 3600;
    return OAUTH2_APP_OK;
  }
  if (strcmp(refresh_token, "refresh_token_charlie_live_abc") == 0) {
    rc = oauth2_safe_strcpy(out_session->access_token,
                            sizeof(out_session->access_token),
                            "renewed_token_charlie_live_123");
    if (rc != OAUTH2_APP_OK) {
      return rc;
    }
    out_session->expires_in = 3600;
    return OAUTH2_APP_OK;
  }

  return OAUTH2_APP_ERROR_AUTH_FAILED;
}

enum oauth2_app_error
oauth2_client_get_current_user(struct oauth2_client *client,
                               const struct oauth2_session *session,
                               struct oauth2_user *out_user) {
  size_t i;

  if (client == NULL || session == NULL || out_user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (client->simulate_network_failure) {
    return OAUTH2_APP_ERROR_NETWORK;
  }

  for (i = 0; i < client->server_user_count; ++i) {
    if (strcmp(client->server_users[i].id, session->user_id) == 0) {
      *out_user = client->server_users[i];
      return OAUTH2_APP_OK;
    }
  }

  return OAUTH2_APP_ERROR_NOT_FOUND;
}

enum oauth2_app_error oauth2_client_update_profile(
    struct oauth2_client *client, const struct oauth2_session *session,
    const char *about_me, struct oauth2_user *out_user) {
  size_t i;
  enum oauth2_app_error rc;

  if (client == NULL || session == NULL || about_me == NULL ||
      out_user == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (client->simulate_network_failure) {
    return OAUTH2_APP_ERROR_NETWORK;
  }

  for (i = 0; i < client->server_user_count; ++i) {
    if (strcmp(client->server_users[i].id, session->user_id) == 0) {
      rc = oauth2_safe_strcpy(client->server_users[i].about_me,
                              sizeof(client->server_users[i].about_me),
                              about_me);
      if (rc != OAUTH2_APP_OK) {
        return rc;
      }
      client->server_users[i].updated_at = (oauth2_uint64_t)time(NULL);
      *out_user = client->server_users[i];
      return OAUTH2_APP_OK;
    }
  }

  return OAUTH2_APP_ERROR_NOT_FOUND;
}

enum oauth2_app_error oauth2_client_list_all_users(
    struct oauth2_client *client, const struct oauth2_session *session,
    struct oauth2_user **out_users, size_t *out_count) {
  struct oauth2_user me;
  enum oauth2_app_error rc;

  if (client == NULL || session == NULL || out_users == NULL ||
      out_count == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  if (client->simulate_network_failure) {
    return OAUTH2_APP_ERROR_NETWORK;
  }

  rc = oauth2_client_get_current_user(client, session, &me);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  if (me.role != OAUTH2_ROLE_ADMIN) {
    return OAUTH2_APP_ERROR_PERMISSION_DENIED;
  }

  *out_users = client->server_users;
  *out_count = client->server_user_count;
  return OAUTH2_APP_OK;
}
