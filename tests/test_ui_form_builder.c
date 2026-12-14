/**
 * @file test_ui_form_builder.c
 * @brief Unit tests for `ui_form_builder` constructing `cfc`-backed reactive
 * form trees (`greatest.h` + OOM coverage).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "ui_arena.h"
#include "ui_form_builder.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
#endif

static ui_error_t builder_fail_validator(struct ui_form_control *control,
                                         union ui_signal_payload value,
                                         void *user_data,
                                         ui_bool_t *out_is_valid) {
  struct ui_form_control *unused_c = control;
  void *unused_u = user_data;
  control = unused_c;
  user_data = unused_u;
  if (value.int_val) {
  }
  *out_is_valid = UI_FALSE;
  return UI_ERROR_NONE;
}

TEST test_form_builder_tree_and_errors(void) {
  struct ui_arena *arena = NULL;
  ui_form_builder_t *builder = NULL;
  ui_form_group_t *root = NULL;
  ui_form_node_t n;
  union ui_signal_payload p_int;
  union ui_signal_payload p_null;
  enum ui_form_status st = UI_FORM_STATUS_VALID;
  int i;

  memset(&p_int, 0, sizeof(p_int));
  p_int.int_val = 1;
  memset(&p_null, 0, sizeof(p_null));
  p_null.ptr_val = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(8192, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(arena, &builder));

  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(builder, NULL));
  /* Mismatched end on group -> array_end fails */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_array_end(builder));
  /* Invalid/duplicate child names inside group trigger rollback paths */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_group_start(builder, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_array_start(builder, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_control(builder, NULL, p_int, UI_SIGNAL_TYPE_INT32,
                                    NULL, NULL));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_builder_control(builder, "ctrl1", p_int,
                                    UI_SIGNAL_TYPE_INT32, NULL, NULL));
  ASSERT_EQ(UI_ERROR_CONFLICT,
            ui_form_builder_control(builder, "ctrl1", p_int,
                                    UI_SIGNAL_TYPE_INT32, NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_builder_control(builder, "ctrl_bad", p_null,
                                    UI_SIGNAL_TYPE_POINTER,
                                    builder_fail_validator, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_start(builder, "items"));
  /* Mismatched end on array -> group_end fails */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_group_end(builder));
  /* Nested array inside array */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_start(builder, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_end(builder));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_builder_control(builder, NULL, p_int, UI_SIGNAL_TYPE_INT32,
                                    NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(builder, NULL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_builder_control(builder, "nested_ctrl", p_int,
                                    UI_SIGNAL_TYPE_INT32, NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_end(builder));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_end(builder));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_end(builder));

  /* Second root group disallowed */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_group_start(builder, "extra_root"));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_build(NULL, &root));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_build(builder, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_build(builder, &root));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(builder));

  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_status(root, &st));
  ASSERT_EQ(UI_FORM_STATUS_INVALID, st);

  /* Destroying a child control before its parent group detaches cleanly */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_node(root, "ctrl_bad", &n));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_destroy(n.node.control));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_status(root, &st));
  ASSERT_EQ(UI_FORM_STATUS_VALID, st);

  /* Invalid state transitions, NULL handles & depth overflow */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_create(NULL, &builder));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_create(arena, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_group_start(NULL, "g"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_group_end(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_array_start(NULL, "a"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_array_end(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_control(NULL, "c", p_int, UI_SIGNAL_TYPE_INT32,
                                    NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_destroy(NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(arena, &builder));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_group_end(builder));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_array_end(builder));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_array_start(builder, "a"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_builder_control(builder, "c", p_int, UI_SIGNAL_TYPE_INT32,
                                    NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_build(builder, &root));

  for (i = 0; i < 32; ++i) {
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(builder, "g"));
  }
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_form_builder_group_start(builder, "g"));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_form_builder_array_start(builder, "a"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_builder_build(builder, &root));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(builder));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

TEST test_form_builder_oom(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_arena *tiny = NULL;
  ui_form_builder_t *b = NULL;
  union ui_signal_payload p;
  int countdown;

  memset(&p, 0, sizeof(p));
  p.int_val = 1;
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &tiny));

  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_form_builder_create(tiny, &b));
  g_malloc_fail_countdown = -1;

  /* OOM sweeps across group_start, array_start, control (group & array parent)
   */
  for (countdown = 0; countdown < 30; ++countdown) {
    ui_error_t rc;
    struct ui_arena *a2 = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &a2));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(a2, &b));
    g_malloc_fail_countdown = countdown;
    rc = ui_form_builder_group_start(b, NULL);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(b));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(a2));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  for (countdown = 0; countdown < 35; ++countdown) {
    ui_error_t rc;
    struct ui_arena *a2 = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &a2));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(a2, &b));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(b, NULL));
    g_malloc_fail_countdown = countdown;
    rc = ui_form_builder_control(b, "f", p, UI_SIGNAL_TYPE_INT32,
                                 builder_fail_validator, NULL);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(b));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(a2));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  for (countdown = 0; countdown < 30; ++countdown) {
    ui_error_t rc;
    struct ui_arena *a2 = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &a2));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(a2, &b));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(b, NULL));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_start(b, "arr"));
    g_malloc_fail_countdown = countdown;
    rc = ui_form_builder_group_start(b, NULL);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(b));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(a2));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  for (countdown = 0; countdown < 30; ++countdown) {
    ui_error_t rc;
    struct ui_arena *a2 = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &a2));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(a2, &b));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(b, NULL));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_start(b, "arr"));
    g_malloc_fail_countdown = countdown;
    rc = ui_form_builder_array_start(b, NULL);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(b));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(a2));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  for (countdown = 0; countdown < 35; ++countdown) {
    ui_error_t rc;
    struct ui_arena *a2 = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(32, &a2));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_create(a2, &b));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_group_start(b, NULL));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_array_start(b, "arr"));
    g_malloc_fail_countdown = countdown;
    rc = ui_form_builder_control(b, NULL, p, UI_SIGNAL_TYPE_INT32, NULL, NULL);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_form_builder_destroy(b));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(a2));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(tiny));
#endif
  PASS();
}

SUITE(ui_form_builder_suite) {
  RUN_TEST(test_form_builder_tree_and_errors);
  RUN_TEST(test_form_builder_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_builder_suite);
  GREATEST_MAIN_END();
}
