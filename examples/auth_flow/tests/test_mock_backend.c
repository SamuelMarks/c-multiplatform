/**
 * @file test_mock_backend.c
 * @brief Unit tests for the auth_flow mock backend.
 */

/* clang-format off */
#include "../mock_backend.h"
#include "../auth_app_state.h"
#include "../../../src/ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Tests mock_login behavior with valid and invalid credentials.
 * @return Number of failed assertions.
 */
static int test_mock_login(void) {
  struct app_state state;
  ui_error_t err;
  int fails = 0;

  memset(&state, 0, sizeof(state));

  err = mock_login(&state, "admin", "password");
  fails |= ((err != UI_ERROR_NONE) || (state.is_authenticated != 1) ||
            (strcmp(state.current_user, "admin") != 0));

  err = mock_login(&state, "admin", "wrong");
  fails |=
      ((err != UI_ERROR_INVALID_ARGUMENT) || (state.is_authenticated != 0) ||
       (strcmp(state.auth_error_message, "err_invalid_credentials") != 0));

  err = mock_login(&state, "wrong", "password");
  fails |=
      ((err != UI_ERROR_INVALID_ARGUMENT) || (state.is_authenticated != 0));

  return fails;
}

/**
 * @brief Tests mock_signup behavior with duplicate, short, and valid inputs.
 * @return Number of failed assertions.
 */
static int test_mock_signup(void) {
  struct app_state state;
  ui_error_t err;
  int fails = 0;

  memset(&state, 0, sizeof(state));

  err = mock_signup(&state, "admin", "newpass");
  fails |=
      ((err != UI_ERROR_INVALID_ARGUMENT) || (state.is_authenticated != 0) ||
       (strcmp(state.auth_error_message, "err_user_exists") != 0));

  err = mock_signup(&state, "newuser", "12");
  fails |=
      ((err != UI_ERROR_INVALID_ARGUMENT) || (state.is_authenticated != 0) ||
       (strcmp(state.auth_error_message, "err_invalid_credentials") != 0));

  err = mock_signup(&state, "newuser", "goodpass");
  fails |= ((err != UI_ERROR_NONE) || (state.is_authenticated != 1) ||
            (strcmp(state.current_user, "newuser") != 0));

  return fails;
}

/**
 * @brief Tests mock_logout state reset behavior.
 * @return Number of failed assertions.
 */
static int test_mock_logout(void) {
  struct app_state state;
  ui_error_t err;
  int fails = 0;

  memset(&state, 0, sizeof(state));
  state.is_authenticated = 1;
  UI_STRCPY(state.current_user, sizeof(state.current_user), "test");
  UI_STRCPY(state.auth_error_message, sizeof(state.auth_error_message),
            "some error");

  err = mock_logout(&state);
  fails |= ((err != UI_ERROR_NONE) || (state.is_authenticated != 0) ||
            (state.current_user[0] != '\0') ||
            (state.auth_error_message[0] != '\0'));

  return fails;
}

/**
 * @brief Unit test runner entry point for auth_flow mock backend.
 * @return 0 on success, non-zero on failure.
 */
int main(void) {
  int total_fails = 0;

  printf("Running Auth Flow mock backend tests...\n");

  total_fails += test_mock_login();
  total_fails += test_mock_signup();
  total_fails += test_mock_logout();

  return total_fails;
}
