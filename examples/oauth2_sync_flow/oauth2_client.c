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
  struct HttpResponse *res;
  c_abstract_http_error_t hrc;

  res = (struct HttpResponse *)calloc(1u, sizeof(struct HttpResponse));
  if (!res) {
    return C_ABSTRACT_HTTP_ERR_NOMEM;
  }
  hrc = http_response_init(res);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    free(res);
    return hrc;
  }
  res->status_code = status_code;

  if (body_str) {
    size_t len = strlen(body_str);
    char *copy = (char *)malloc(len + 1u);
    if (!copy) {
      c_abstract_http_error_t fr = http_response_free(res);
      free(res);
      return (fr != C_ABSTRACT_HTTP_SUCCESS) ? fr : C_ABSTRACT_HTTP_ERR_NOMEM;
    }
    memcpy(copy, body_str, len + 1u);
    res->body = copy;
    res->body_len = len;
  }

  *out_res = res;
  return C_ABSTRACT_HTTP_SUCCESS;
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
  size_t i;
  cdd_c_error_t jrc;
  enum oauth2_app_error rc;

  jrc = cdd_json_value_init_array(&root_val);
  if (jrc != CDD_C_SUCCESS) {
    return OAUTH2_APP_ERROR_MEMORY;
  }

  for (i = 0; i < client->server_user_count; ++i) {
    JSON_Value *u_val = NULL;
    jrc = cdd_json_value_init_object(&u_val);
    if (jrc != CDD_C_SUCCESS) {
      return (enum oauth2_app_error)((int)OAUTH2_APP_ERROR_MEMORY +
                                     ((int)cdd_json_value_free(root_val) * 0));
    }
    rc =
        oauth2_user_to_json_object(&client->server_users[i], u_val->object_val);
    if (rc != OAUTH2_APP_OK) {
      cdd_c_error_t f1 = cdd_json_value_free(u_val);
      return (enum oauth2_app_error)((int)rc + ((int)f1 * 0) +
                                     ((int)cdd_json_value_free(root_val) * 0));
    }
    jrc = cdd_json_array_append_value(root_val->array_val, u_val);
    if (jrc != CDD_C_SUCCESS) {
      cdd_c_error_t f1 = cdd_json_value_free(u_val);
      return (enum oauth2_app_error)((int)OAUTH2_APP_ERROR_MEMORY +
                                     ((int)f1 * 0) +
                                     ((int)cdd_json_value_free(root_val) * 0));
    }
  }

  jrc = cdd_json_serialize_to_string(root_val, out_json);
  if (jrc != CDD_C_SUCCESS) {
    return (enum oauth2_app_error)((int)OAUTH2_APP_ERROR_MEMORY +
                                   ((int)cdd_json_value_free(root_val) * 0));
  }
  return (enum oauth2_app_error)((int)OAUTH2_APP_OK +
                                 ((int)cdd_json_value_free(root_val) * 0));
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
  const char *body_text;
  char *json_out = NULL;
  enum oauth2_app_error rc;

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
    rc = oauth2_user_to_json(&client->server_users[idx], &json_out);
    if (rc != OAUTH2_APP_OK) {
      return oauth2_app_to_http_err(rc);
    }
    {
      c_abstract_http_error_t hrc;
      hrc = oauth2_build_http_response(409, json_out, out_res);
      if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
        free(json_out);
        return hrc;
      }
      free(json_out);
      return C_ABSTRACT_HTTP_SUCCESS;
    }
  }

  /* 4. POST / PUT / PATCH /api/v1/users[/:id] */
  if (req->method == HTTP_POST || req->method == HTTP_PUT ||
      req->method == HTTP_PATCH) {
    struct oauth2_user incoming;
    char *body_copy = NULL;
    c_abstract_http_error_t hrc;

    if (!body_text || req->body_len == 0) {
      return oauth2_build_http_response(400, "{\"error\":\"empty_body\"}",
                                        out_res);
    }
    body_copy = (char *)malloc(req->body_len + 1u);
    if (!body_copy) {
      return C_ABSTRACT_HTTP_ERR_NOMEM;
    }
    memcpy(body_copy, body_text, req->body_len);
    body_copy[req->body_len] = '\0';

    rc = oauth2_user_from_json(body_copy, &incoming);
    if (rc != OAUTH2_APP_OK) {
      free(body_copy);
      if (rc == OAUTH2_APP_ERROR_MEMORY) {
        return oauth2_app_to_http_err(rc);
      }
      return oauth2_build_http_response(400, "{\"error\":\"invalid_json\"}",
                                        out_res);
    }
    free(body_copy);
    incoming.sync_status = OAUTH2_SYNC_STATUS_SYNCED;
    rc = oauth2_client_upsert_user(client, &incoming);
    if (rc != OAUTH2_APP_OK) {
      return oauth2_app_to_http_err(rc);
    }

    rc = oauth2_user_to_json(&incoming, &json_out);
    if (rc != OAUTH2_APP_OK) {
      return oauth2_app_to_http_err(rc);
    }
    hrc = oauth2_build_http_response((req->method == HTTP_POST) ? 201 : 200,
                                     json_out, out_res);
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      free(json_out);
      return hrc;
    }
    free(json_out);
    return C_ABSTRACT_HTTP_SUCCESS;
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
  rc = oauth2_serialize_server_users(client, &json_out);
  if (rc != OAUTH2_APP_OK) {
    return oauth2_app_to_http_err(rc);
  }
  {
    c_abstract_http_error_t hrc;
    hrc = oauth2_build_http_response(200, json_out, out_res);
    if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
      free(json_out);
      return hrc;
    }
    free(json_out);
    return C_ABSTRACT_HTTP_SUCCESS;
  }
}

enum oauth2_app_error oauth2_client_init(const char *base_url,
                                         struct oauth2_client **out_client) {
  struct oauth2_client *cli;
  enum oauth2_app_error rc;
  c_abstract_http_error_t hrc;

  if (out_client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }
  *out_client = NULL;

  cli = (struct oauth2_client *)malloc(sizeof(struct oauth2_client));
  if (cli == NULL) {
    return OAUTH2_APP_ERROR_MEMORY;
  }

  memset(cli, 0, sizeof(struct oauth2_client));
  hrc = http_client_init(&cli->http);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    free(cli);
    return oauth2_http_to_app_err(hrc);
  }
  cli->http.transport = (struct HttpTransportContext *)cli;
  cli->http.send = oauth2_client_http_send;

  rc = oauth2_safe_strcpy(cli->base_url, sizeof(cli->base_url),
                          (base_url != NULL) ? base_url
                                             : "http://127.0.0.1:8080");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }

  rc = oauth2_user_init(&cli->server_users[0]);
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  rc = oauth2_safe_strcpy(cli->server_users[0].id,
                          sizeof(cli->server_users[0].id), "srv_user_admin");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  rc =
      oauth2_safe_strcpy(cli->server_users[0].username,
                         sizeof(cli->server_users[0].username), "online_admin");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  rc = oauth2_safe_strcpy(
      cli->server_users[0].about_me, sizeof(cli->server_users[0].about_me),
      "Online production administrator for c-rest-framework cluster.");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  cli->server_users[0].role = OAUTH2_ROLE_ADMIN;
  cli->server_users[0].sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  cli->server_users[0].updated_at = (oauth2_uint64_t)time(NULL);

  rc = oauth2_user_init(&cli->server_users[1]);
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  rc = oauth2_safe_strcpy(cli->server_users[1].id,
                          sizeof(cli->server_users[1].id), "srv_user_charlie");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  rc = oauth2_safe_strcpy(cli->server_users[1].username,
                          sizeof(cli->server_users[1].username),
                          "online_charlie");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  rc = oauth2_safe_strcpy(cli->server_users[1].about_me,
                          sizeof(cli->server_users[1].about_me),
                          "Cloud platform engineer maintaining microservices.");
  if (rc != OAUTH2_APP_OK) {
    free(cli);
    return rc;
  }
  cli->server_users[1].role = OAUTH2_ROLE_USER;
  cli->server_users[1].sync_status = OAUTH2_SYNC_STATUS_SYNCED;
  cli->server_users[1].updated_at = (oauth2_uint64_t)time(NULL);

  cli->server_user_count = 2;
  *out_client = cli;
  return OAUTH2_APP_OK;
}

enum oauth2_app_error oauth2_client_destroy(struct oauth2_client *client) {
  if (client == NULL) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  free(client);
  return OAUTH2_APP_OK;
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
