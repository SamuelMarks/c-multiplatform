/**
 * @file test_offline_store.c
 * @brief Unit & integration tests for Room-backed offline user store, DAO CRUD,
 * cdd-c JSON codecs, OAuth2 401 auto-refresh, conflict policies,
 * CmpProgressBinding cancellation, and SSE/WebSocket real-time invalidation.
 */

/** @brief Instantiate single-header greatest.h runner definitions. */
#define GREATEST_IMPLEMENTATION
/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "c_abstract_http/cmp_integration.h"
#include "c_abstract_http/http_sse.h"
#include "c_abstract_http/http_ws.h"
#include "../offline_store.h"
/* clang-format on */

/**
 * @brief Tests offline store initialization, CRUD operations, and JSON file
 * persistence.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
static enum oauth2_app_error test_store_lifecycle(void) {
  struct oauth2_offline_store *store = NULL;
  struct oauth2_offline_store *loaded_store = NULL;
  struct oauth2_user user;
  struct oauth2_user *users_list = NULL;
  size_t count = 0;
  int created_tmp_file = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;
  const char *tmp_file = "test_offline_store_dump.json";

  if (oauth2_offline_store_init(NULL) != OAUTH2_APP_ERROR_INVALID_PARAM ||
      oauth2_offline_store_destroy(NULL) != OAUTH2_APP_ERROR_INVALID_PARAM ||
      oauth2_offline_store_seed_defaults(NULL) !=
          OAUTH2_APP_ERROR_INVALID_PARAM) {
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  rc = oauth2_offline_store_init(&store);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }

  rc = oauth2_offline_store_seed_defaults(store);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_offline_store_get_user_by_id(store, "user_admin_01", &user);
  if (rc != OAUTH2_APP_OK || user.role != OAUTH2_ROLE_ADMIN) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = oauth2_offline_store_get_user_by_id(store, "non_existent", &user);
  if (rc != OAUTH2_APP_ERROR_NOT_FOUND) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = oauth2_offline_store_get_user_by_username(store, "offline_alice", &user);
  if (rc != OAUTH2_APP_OK ||
      user.sync_status != OAUTH2_SYNC_STATUS_LOCAL_ONLY) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = oauth2_offline_store_update_about_me(store, "user_admin_01",
                                            "Updated Administrator Bio");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_offline_store_get_user_by_id(store, "user_admin_01", &user);
  if (rc != OAUTH2_APP_OK ||
      strcmp(user.about_me, "Updated Administrator Bio") != 0 ||
      user.sync_status != OAUTH2_SYNC_STATUS_MODIFIED_LOCALLY) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = oauth2_offline_store_list_users(store, &users_list, &count);
  if (rc != OAUTH2_APP_OK || count < 3u) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = oauth2_offline_store_save_to_file(store, tmp_file);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  created_tmp_file = 1;

  rc = oauth2_offline_store_init(&loaded_store);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_offline_store_load_from_file(loaded_store, tmp_file);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc =
      oauth2_offline_store_get_user_by_id(loaded_store, "user_admin_01", &user);
  if (rc != OAUTH2_APP_OK ||
      strcmp(user.about_me, "Updated Administrator Bio") != 0) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = OAUTH2_APP_OK;

cleanup:
  if (created_tmp_file) {
    remove(tmp_file);
  }
  if (loaded_store != NULL) {
    rc = oauth2_error_coalesce_destroy(
        rc, oauth2_offline_store_destroy(loaded_store));
  }
  if (store != NULL) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_offline_store_destroy(store));
  }
  return rc;
}

/**
 * @brief Tests OAuth2 401 auto-refresh, HTTP 409 conflict policies, cooperative
 * cancellation, and SSE/WebSocket real-time invalidation.
 * @return OAUTH2_APP_OK on success, or an error code.
 */
static enum oauth2_app_error
test_room_sync_oauth2_conflicts_and_realtime(void) {
  struct oauth2_offline_store *store = NULL;
  struct oauth2_client *cli = NULL;
  struct oauth2_session session;
  struct oauth2_user user;
  struct CmpProgressBinding prog;
  struct c_abstract_http_sse_event sse_ev;
  struct c_abstract_http_ws_event ws_ev;
  const char *sse_json =
      "{\"table\":\"users\",\"action\":\"upsert\",\"entity\":{\"id\":"
      "\"sse_user_99\",\"username\":\"sse_dana\",\"about_me\":\"Live SSE "
      "profile\",\"role\":0,\"sync_status\":0,\"updated_at\":1700001234}}";
  const char *ws_json =
      "{\"table\":\"users\",\"action\":\"delete\",\"id\":\"sse_user_99\"}";
  size_t synced = 0;
  enum oauth2_app_error rc = OAUTH2_APP_OK;

  rc = oauth2_offline_store_init(&store);
  if (rc != OAUTH2_APP_OK) {
    return rc;
  }
  rc = oauth2_offline_store_seed_defaults(store);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_client_init("http://127.0.0.1:8080", &cli);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_client_login_password(cli, "online_admin", "password", &session);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  /* 1. Edit local user, arm one-shot HTTP 401 -> verify OAuth2 auto-refresh */
  rc = oauth2_offline_store_update_about_me(store, "user_admin_01",
                                            "Synced After 401 Refresh");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_client_set_unauthorized_once(cli, 1);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  rc = oauth2_offline_store_sync_with_client(
      store, cli, &session, CFC_CONFLICT_CLIENT_WINS, NULL, &synced);
  if (rc != OAUTH2_APP_OK || synced != 1u || cli->token_refresh_count != 1 ||
      strcmp(session.access_token, "renewed_token_admin_live_123") != 0) {
    fprintf(stderr,
            "401 auto-refresh verification failed (rc=%d, synced=%lu)\n",
            (int)rc, (unsigned long)synced);
    rc = OAUTH2_APP_ERROR_AUTH_FAILED;
    goto cleanup;
  }

  /* Verify remote users (srv_user_charlie) were also pulled into SQLite DAO! */
  rc = oauth2_offline_store_get_user_by_id(store, "srv_user_charlie", &user);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }

  /* 2. HTTP 409 Conflict with CFC_CONFLICT_SERVER_WINS */
  rc = oauth2_offline_store_update_about_me(store, "srv_user_charlie",
                                            "Local Conflicting Charlie Bio");
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_client_set_conflict_once(cli, 1);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_offline_store_sync_with_client(
      store, cli, &session, CFC_CONFLICT_SERVER_WINS, NULL, &synced);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_offline_store_get_user_by_id(store, "srv_user_charlie", &user);
  if (rc != OAUTH2_APP_OK ||
      strcmp(user.about_me,
             "Cloud platform engineer maintaining microservices.") != 0) {
    rc = OAUTH2_APP_ERROR_STORAGE_FAILED;
    goto cleanup;
  }

  /* 3. CmpProgressBinding cooperative cancellation */
  memset(&prog, 0, sizeof(prog));
  prog.cancel_requested = 1;
  rc = oauth2_offline_store_sync_with_client(
      store, cli, &session, CFC_CONFLICT_CLIENT_WINS, &prog, &synced);
  if (rc != OAUTH2_APP_ERROR_NETWORK) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  /* 4. Real-time SSE upsert + WebSocket delete invalidation */
  memset(&sse_ev, 0, sizeof(sse_ev));
  sse_ev.data = sse_json;
  sse_ev.data_len = strlen(sse_json);
  rc = oauth2_offline_store_handle_sse_event(store, cli, &sse_ev);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_offline_store_get_user_by_id(store, "sse_user_99", &user);
  if (rc != OAUTH2_APP_OK || strcmp(user.username, "sse_dana") != 0) {
    rc = OAUTH2_APP_ERROR_NOT_FOUND;
    goto cleanup;
  }

  memset(&ws_ev, 0, sizeof(ws_ev));
  ws_ev.opcode = C_ABSTRACT_HTTP_WS_OPCODE_TEXT;
  ws_ev.payload = (const unsigned char *)ws_json;
  ws_ev.payload_len = strlen(ws_json);
  rc = oauth2_offline_store_handle_ws_event(store, cli, &ws_ev);
  if (rc != OAUTH2_APP_OK) {
    goto cleanup;
  }
  rc = oauth2_offline_store_get_user_by_id(store, "sse_user_99", &user);
  if (rc != OAUTH2_APP_ERROR_NOT_FOUND) {
    rc = OAUTH2_APP_ERROR_INVALID_PARAM;
    goto cleanup;
  }

  rc = OAUTH2_APP_OK;

cleanup:
  if (cli != NULL) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_client_destroy(cli));
  }
  if (store != NULL) {
    rc = oauth2_error_coalesce_destroy(rc, oauth2_offline_store_destroy(store));
  }
  return rc;
}

/**
 * @brief Greatest test case verifying offline store CRUD and persistence.
 * @return greatest_test_res status.
 */
TEST test_offline_store_lifecycle_case(void) {
  ASSERT_EQ(OAUTH2_APP_OK, test_store_lifecycle());
  PASS();
}

/**
 * @brief Greatest test case verifying OAuth2 sync conflicts and SSE/WS events.
 * @return greatest_test_res status.
 */
TEST test_offline_store_sync_conflicts_case(void) {
  ASSERT_EQ(OAUTH2_APP_OK, test_room_sync_oauth2_conflicts_and_realtime());
  PASS();
}

/**
 * @brief Test suite for Room-backed OAuth2 offline store.
 */
SUITE(test_offline_store_suite) {
  RUN_TEST(test_offline_store_lifecycle_case);
  RUN_TEST(test_offline_store_sync_conflicts_case);
}

/**
 * @brief Test suite entry point for `offline_store`.
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return 0 on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(test_offline_store_suite);
  GREATEST_MAIN_END();
}
