/**
 * @file test_mock_backend.c
 * @brief greatest.h unit tests for the auth_flow mock backend.
 */

/** @brief Instantiate single-header greatest.h runner definitions. */
#define GREATEST_IMPLEMENTATION
/* clang-format off */
#include "greatest.h"
#include "../mock_backend.h"
#include "../auth_app_state.h"
#include "../../../src/ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Tests mock_login behavior with valid and invalid credentials.
 * @return greatest_test_res status.
 */
TEST test_mock_login_case(void) {
  struct app_state state;
  ui_error_t err = UI_ERROR_NONE;

  memset(&state, 0, sizeof(state));

  err = mock_login(&state, "admin", "password");
  ASSERT_EQ(UI_ERROR_NONE, err);
  EXPECT_EQ_INT(1, state.is_authenticated);
  EXPECT_STR_EQ("admin", state.current_user);

  err = mock_login(&state, "admin", "wrong");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, err);
  EXPECT_EQ_INT(0, state.is_authenticated);
  EXPECT_STR_EQ("err_invalid_credentials", state.auth_error_message);

  err = mock_login(&state, "wrong", "password");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, err);
  EXPECT_EQ_INT(0, state.is_authenticated);

  PASS();
}

/**
 * @brief Tests mock_signup behavior with duplicate, short, and valid inputs.
 * @return greatest_test_res status.
 */
TEST test_mock_signup_case(void) {
  struct app_state state;
  ui_error_t err = UI_ERROR_NONE;

  memset(&state, 0, sizeof(state));

  err = mock_signup(&state, "admin", "newpass");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, err);
  EXPECT_EQ_INT(0, state.is_authenticated);
  EXPECT_STR_EQ("err_user_exists", state.auth_error_message);

  err = mock_signup(&state, "newuser", "12");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, err);
  EXPECT_EQ_INT(0, state.is_authenticated);
  EXPECT_STR_EQ("err_invalid_credentials", state.auth_error_message);

  err = mock_signup(&state, "newuser", "goodpass");
  ASSERT_EQ(UI_ERROR_NONE, err);
  EXPECT_EQ_INT(1, state.is_authenticated);
  EXPECT_STR_EQ("newuser", state.current_user);

  PASS();
}

/**
 * @brief Tests mock_logout state reset behavior.
 * @return greatest_test_res status.
 */
TEST test_mock_logout_case(void) {
  struct app_state state;
  ui_error_t err = UI_ERROR_NONE;

  memset(&state, 0, sizeof(state));
  state.is_authenticated = 1;
  UI_STRCPY(state.current_user, sizeof(state.current_user), "test");
  UI_STRCPY(state.auth_error_message, sizeof(state.auth_error_message),
            "some error");

  err = mock_logout(&state);
  ASSERT_EQ(UI_ERROR_NONE, err);
  EXPECT_EQ_INT(0, state.is_authenticated);
  EXPECT_STR_EQ("", state.current_user);
  EXPECT_STR_EQ("", state.auth_error_message);

  PASS();
}

/**
 * @brief Test suite for auth_flow mock backend operations.
 */
SUITE(test_mock_backend_suite) {
  RUN_TEST(test_mock_login_case);
  RUN_TEST(test_mock_signup_case);
  RUN_TEST(test_mock_logout_case);
}

/**
 * @brief Unit test runner entry point for auth_flow mock backend.
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(test_mock_backend_suite);
  GREATEST_MAIN_END();
}
