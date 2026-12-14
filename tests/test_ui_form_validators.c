/**
 * @file test_ui_form_validators.c
 * @brief Unit tests for `ui_form_validators` backed by `cfc/form_validators.h`
 * (`greatest.h` + OOM coverage).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "c_orm_inline_macros.h"
#include "greatest.h"
#include "ui_form_control.h"
#include "ui_form_validators.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
#endif

struct test_orm_user_entity {
  char *username;
  int32_t age;
  float score;
  bool active;
};

static const c_orm_column_meta_t g_test_orm_cols[] = {
    C_ORM_DEFINE_COLUMN_EX("username", C_ORM_TYPE_STRING,
                           offsetof(struct test_orm_user_entity, username),
                           true, false, NULL, false, true, 0u, 0u, 12u, 0u),
    C_ORM_DEFINE_COLUMN("age", C_ORM_TYPE_INT32,
                        offsetof(struct test_orm_user_entity, age), false,
                        false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("score", C_ORM_TYPE_FLOAT,
                        offsetof(struct test_orm_user_entity, score), false,
                        false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("active", C_ORM_TYPE_BOOL,
                        offsetof(struct test_orm_user_entity, active), false,
                        false, NULL, false, false)};

static const c_orm_table_meta_t g_test_orm_meta = C_ORM_DEFINE_MODEL(
    "users", g_test_orm_cols, 4u, sizeof(struct test_orm_user_entity), NULL,
    NULL, NULL, NULL, NULL, NULL, false, 0u, 0u, NULL, 0u);

TEST test_validators_required_and_pattern(void) {
  ui_validator_fn fn = NULL;
  ui_bool_t is_valid = UI_FALSE;
  union ui_signal_payload val;
  struct ui_arena *arena = NULL;
  ui_form_control_t *str_ctrl = NULL;
  ui_form_control_t *bool_ctrl = NULL;
  ui_form_control_t *ptr_ctrl = NULL;
  ui_form_control_t *dead_ctrl = NULL;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_validators_required(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validators_required(&fn));
  ASSERT(fn == ui_validator_required);

  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"test";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_required(NULL, val, NULL, NULL));

  val.ptr_val = (void *)"hello";
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_required(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"";
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_required(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_required(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  /* Required on STRING, BOOL, POINTER, and destroyed controls */
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create_string(
                arena, "", UI_SIGNAL_MODE_SINGLE_THREADED, &str_ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                               arena, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &ptr_ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &dead_ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(dead_ctrl));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_required(dead_ctrl, val, NULL, &is_valid));

  val.ptr_val = (void *)"ok";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_required(ptr_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_required(str_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);
  val.ptr_val = (void *)"ok";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_required(str_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  memset(&val, 0, sizeof(val));
  val.bool_val = UI_FALSE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &bool_ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_required(bool_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);
  val.bool_val = UI_TRUE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_required(bool_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  /* Pattern validator (cfc_pattern_match regex engine) */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_validators_pattern(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validators_pattern(&fn));
  ASSERT(fn == ui_validator_pattern);

  val.ptr_val = (void *)"abc";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_pattern(NULL, val, (void *)"a", NULL));

  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_pattern(NULL, val, (void *)"a", &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"abc";
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_pattern(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"abc";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_pattern(NULL, val, (void *)"", &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"abcdef";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_pattern(NULL, val, (void *)"cde", &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"user@example.com";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_pattern(NULL, val, (void *)".+@.+", &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"user_example.com";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_pattern(NULL, val, (void *)".+@.+", &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"abc123";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_pattern(NULL, val, (void *)"^[a-z]+\\d+$", &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"abc";
  ASSERT_EQ(UI_ERROR_PARSE_FAILED,
            ui_validator_pattern(NULL, val, (void *)"[unclosed", &is_valid));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

TEST test_validators_length_email_range_and_orm(void) {
  ui_validator_fn fn = NULL;
  ui_bool_t is_valid = UI_FALSE;
  union ui_signal_payload val;
  int min_len = 5;
  int max_len = 10;
  int zero_len = 0;
  int neg_len = -1;
  cfc_validator_range_int32_args_t r_i32;
  cfc_validator_range_int32_args_t bad_i32;
  cfc_validator_range_float64_args_t r_f64;
  cfc_validator_range_float64_args_t bad_f64;
  cfc_validator_orm_column_args_t orm_args;
  struct ui_arena *arena = NULL;
  ui_form_control_t *str_ctrl = NULL;
  ui_form_control_t *i32_ctrl = NULL;
  ui_form_control_t *f32_ctrl = NULL;
  ui_form_control_t *bool_ctrl = NULL;
  ui_form_control_t *ptr_ctrl = NULL;
  ui_form_control_t *dead_ctrl = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(8192, &arena));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create_string(
                arena, "hello", UI_SIGNAL_MODE_SINGLE_THREADED, &str_ctrl));
  memset(&val, 0, sizeof(val));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                               arena, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &ptr_ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &bool_ctrl));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &dead_ctrl));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(dead_ctrl));

  /* Min length */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_validators_min_length(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validators_min_length(&fn));
  ASSERT(fn == ui_validator_min_length);

  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"abc";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_min_length(NULL, val, &min_len, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_min_length(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_min_length(dead_ctrl, val, &min_len, &is_valid));

  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_min_length(NULL, val, &min_len, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_min_length(NULL, val, &zero_len, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"12345";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_min_length(ptr_ctrl, val, &min_len, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  val.ptr_val = (void *)"1234";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_min_length(ptr_ctrl, val, &min_len, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"12345";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_min_length(str_ctrl, val, &min_len, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  val.ptr_val = (void *)"1234";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_min_length(str_ctrl, val, &min_len, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  /* Max length */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_validators_max_length(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validators_max_length(&fn));
  ASSERT(fn == ui_validator_max_length);

  val.ptr_val = (void *)"abc";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_max_length(NULL, val, &max_len, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_max_length(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_max_length(NULL, val, &neg_len, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_max_length(dead_ctrl, val, &max_len, &is_valid));

  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_max_length(NULL, val, &max_len, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"1234567890";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_max_length(ptr_ctrl, val, &max_len, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  val.ptr_val = (void *)"12345678901";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_max_length(ptr_ctrl, val, &max_len, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"1234567890";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_max_length(str_ctrl, val, &max_len, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  val.ptr_val = (void *)"12345678901";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_max_length(str_ctrl, val, &max_len, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  /* Email validator */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_validators_email(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_validators_email(&fn));
  ASSERT(fn == ui_validator_email);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_email(NULL, val, NULL, NULL));

  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"";
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  val.ptr_val = (void *)"alice@example.org";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_email(dead_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(ptr_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(str_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  val.ptr_val = (void *)"not-an-email";
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(ptr_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_validator_email(str_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  /* Range int32 validator */
  r_i32.min_val = 10;
  r_i32.max_val = 20;
  bad_i32.min_val = 20;
  bad_i32.max_val = 10;
  memset(&val, 0, sizeof(val));
  val.int_val = 15;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_int32(NULL, val, &r_i32, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_int32(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_int32(NULL, val, &bad_i32, &is_valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_int32(dead_ctrl, val, &r_i32, &is_valid));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_int32(NULL, val, &r_i32, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &i32_ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_int32(i32_ctrl, val, &bad_i32, &is_valid));
  val.int_val = 25;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_int32(i32_ctrl, val, &r_i32, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"15";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_int32(str_ctrl, val, &r_i32, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  /* Range float64 validator */
  r_f64.min_val = 0.0;
  r_f64.max_val = 1.0;
  bad_f64.min_val = 2.0;
  bad_f64.max_val = 1.0;
  memset(&val, 0, sizeof(val));
  val.float_val = 0.5f;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_float64(NULL, val, &r_f64, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_float64(NULL, val, NULL, &is_valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_float64(NULL, val, &bad_f64, &is_valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_range_float64(dead_ctrl, val, &r_f64, &is_valid));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_float64(NULL, val, &r_f64, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                               arena, val, UI_SIGNAL_TYPE_FLOAT32, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &f32_ctrl));
  val.float_val = 1.5f;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_float64(f32_ctrl, val, &r_f64, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"0.5";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_float64(str_ctrl, val, &r_f64, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  memset(&val, 0, sizeof(val));
  val.int_val = 1;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_range_float64(i32_ctrl, val, &r_f64, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  /* c-orm column validator across all payload types */
  orm_args.meta = &g_test_orm_meta;
  orm_args.column_name = "username";
  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"alice";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_orm_column(NULL, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_orm_column(str_ctrl, val, NULL, &is_valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_orm_column(str_ctrl, val, &orm_args, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_orm_column(dead_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(str_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  /* Violates fixed_length = 12 */
  val.ptr_val = (void *)"username_exceeding_twelve_chars";
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(str_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  /* POINTER control against text column -> type mismatch -> UI_FALSE */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(ptr_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_FALSE, is_valid);

  /* INT32, FLOAT32, BOOL columns */
  orm_args.column_name = "age";
  memset(&val, 0, sizeof(val));
  val.int_val = 30;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(i32_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  orm_args.column_name = "score";
  memset(&val, 0, sizeof(val));
  val.float_val = 9.5f;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(f32_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  orm_args.column_name = "active";
  memset(&val, 0, sizeof(val));
  val.bool_val = UI_TRUE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(bool_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);
  val.bool_val = UI_FALSE;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_validator_orm_column(bool_ctrl, val, &orm_args, &is_valid));
  ASSERT_EQ(UI_TRUE, is_valid);

  /* Unknown column -> UI_ERROR_INVALID_ARGUMENT */
  orm_args.column_name = "missing_col";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_validator_orm_column(str_ctrl, val, &orm_args, &is_valid));

#ifdef UI_TEST_MOCK_ALLOC
  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"alice@example.org";
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_validator_email(NULL, val, NULL, &is_valid));
  g_malloc_fail_countdown = -1;
#endif

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

SUITE(ui_form_validators_suite) {
  RUN_TEST(test_validators_required_and_pattern);
  RUN_TEST(test_validators_length_email_range_and_orm);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_validators_suite);
  GREATEST_MAIN_END();
}
