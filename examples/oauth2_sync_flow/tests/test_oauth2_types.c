/**
 * @file test_oauth2_types.c
 * @brief Unit tests for core types, safe strcpy, and initializers.
 */

/** @brief Instantiate single-header greatest.h runner definitions. */
#define GREATEST_IMPLEMENTATION
/* clang-format off */
#include "greatest.h"
#include "../oauth2_types.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Validates core OAuth2 user/session initializers and bounded string
 * copy.
 * @return `OAUTH2_APP_OK` on success, or an error code on assertion failure.
 */
static enum oauth2_app_error test_types_init(void) {
  struct oauth2_user user;
  struct oauth2_session session;
  char buf[32];
  enum oauth2_app_error rc;

  /* Test null checks */
  rc = oauth2_user_init(NULL);
  if (rc != OAUTH2_APP_ERROR_INVALID_PARAM) {
    fprintf(stderr, "Expected INVALID_PARAM for NULL user\n");
    return rc;
  }

  rc = oauth2_session_init(NULL);
  if (rc != OAUTH2_APP_ERROR_INVALID_PARAM) {
    fprintf(stderr, "Expected INVALID_PARAM for NULL session\n");
    return rc;
  }

  rc = oauth2_safe_strcpy(NULL, 10, "test");
  if (rc != OAUTH2_APP_ERROR_INVALID_PARAM) {
    fprintf(stderr, "Expected INVALID_PARAM for NULL dest\n");
    return rc;
  }

  rc = oauth2_safe_strcpy(buf, 10, NULL);
  if (rc != OAUTH2_APP_ERROR_INVALID_PARAM) {
    fprintf(stderr, "Expected INVALID_PARAM for NULL src\n");
    return rc;
  }

  rc = oauth2_safe_strcpy(buf, 0, "test");
  if (rc != OAUTH2_APP_ERROR_INVALID_PARAM) {
    fprintf(stderr, "Expected INVALID_PARAM for zero size\n");
    return rc;
  }

  /* Test valid user initialization */
  rc = oauth2_user_init(&user);
  if (rc != OAUTH2_APP_OK) {
    fprintf(stderr, "oauth2_user_init failed: %d\n", (int)rc);
    return rc;
  }
  if (user.role != OAUTH2_ROLE_USER ||
      user.sync_status != OAUTH2_SYNC_STATUS_SYNCED) {
    fprintf(stderr, "User fields mismatch after init\n");
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  /* Test valid session initialization */
  rc = oauth2_session_init(&session);
  if (rc != OAUTH2_APP_OK) {
    fprintf(stderr, "oauth2_session_init failed: %d\n", (int)rc);
    return rc;
  }
  if (session.access_token[0] != '\0' || session.expires_in != 0) {
    fprintf(stderr, "Session fields mismatch after init\n");
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  /* Test safe string copy */
  rc = oauth2_safe_strcpy(buf, sizeof(buf), "hello oauth2");
  if (rc != OAUTH2_APP_OK) {
    fprintf(stderr, "oauth2_safe_strcpy failed: %d\n", (int)rc);
    return rc;
  }
  if (strcmp(buf, "hello oauth2") != 0) {
    fprintf(stderr, "String content mismatch: %s\n", buf);
    return OAUTH2_APP_ERROR_INVALID_PARAM;
  }

  return OAUTH2_APP_OK;
}

/**
 * @brief Greatest test case verifying OAuth2 core type initializers and copies.
 * @return greatest_test_res status.
 */
TEST test_oauth2_types_init_case(void) {
  ASSERT_EQ(OAUTH2_APP_OK, test_types_init());
  PASS();
}

/**
 * @brief Test suite for OAuth2 core types and bounded string helpers.
 */
SUITE(test_oauth2_types_suite) { RUN_TEST(test_oauth2_types_init_case); }

/**
 * @brief Entry point for `test_oauth2_types` unit test executable.
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(test_oauth2_types_suite);
  GREATEST_MAIN_END();
}
