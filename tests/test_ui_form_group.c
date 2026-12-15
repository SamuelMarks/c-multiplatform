/**
 * @file test_ui_form_group.c
 * @brief Unit tests for `ui_form_group` backed by `cfc_form_group_t`
 * (status/validity signals, cycle/conflict rejection, `c_orm_validate` schema
 * validation, parent detachment, and OOM coverage).
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "c_orm_inline_macros.h"
#include "greatest.h"
#include "../src/ui_form_node_internal.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
#endif

struct test_profile_orm {
  char *username;
  int32_t age;
};

static const c_orm_column_meta_t g_profile_cols[] = {
    C_ORM_DEFINE_COLUMN_EX("username", C_ORM_TYPE_STRING,
                           offsetof(struct test_profile_orm, username), true,
                           false, NULL, false, true, 0u, 0u, 8u, 0u),
    C_ORM_DEFINE_COLUMN("age", C_ORM_TYPE_INT32,
                        offsetof(struct test_profile_orm, age), false, false,
                        NULL, false, false)};

static const c_orm_table_meta_t g_profile_meta = C_ORM_DEFINE_MODEL(
    "profiles", g_profile_cols, 2u, sizeof(struct test_profile_orm), NULL, NULL,
    NULL, NULL, NULL, NULL, false, 0u, 0u, NULL, 0u);

TEST test_form_group_hierarchy_status_and_orm(void) {
  struct ui_arena *arena = NULL;
  ui_form_group_t *group = NULL;
  ui_form_group_t *sub = NULL;
  ui_form_group_t *sub_in_grp = NULL;
  ui_form_group_t *sub_in_arr = NULL;
  ui_form_array_t *arr = NULL;
  ui_form_control_t *c_user = NULL;
  ui_form_control_t *c_age = NULL;
  ui_form_control_t *c_extra[4];
  ui_form_control_t *out_ctrl = NULL;
  ui_form_node_t n_sub;
  ui_form_node_t n_root;
  ui_form_node_t out_node;
  union ui_signal_payload val;
  enum ui_form_status status = UI_FORM_STATUS_INVALID;
  ui_bool_t valid = UI_FALSE;
  ui_signal_t *st_sig = NULL;
  ui_signal_t *val_sig = NULL;
  cfc_form_group_t *cfc_grp = NULL;
  const char *err_msg = NULL;
  char key_buf[16];
  int k;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(16384, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_create(
                               arena, UI_SIGNAL_MODE_SINGLE_THREADED, &group));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &sub));
  ASSERT_EQ(
      UI_ERROR_NONE,
      ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &sub_in_grp));
  ASSERT_EQ(
      UI_ERROR_NONE,
      ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &sub_in_arr));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_array_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &arr));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create_string(
                arena, "alice", UI_SIGNAL_MODE_SINGLE_THREADED, &c_user));
  memset(&val, 0, sizeof(val));
  val.int_val = 28;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_control_create(arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                   UI_SIGNAL_MODE_SINGLE_THREADED, &c_age));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_add_control(group, "username", c_user));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_add_control(group, "age", c_age));

  /* Grow capacity past 4 entries (0 -> 4 -> 8) */
  for (k = 0; k < 4; ++k) {
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &c_extra[k]));
#if defined(_MSC_VER)
    sprintf_s(key_buf, sizeof(key_buf), "ex_%d", k);
#else
    sprintf(key_buf, "ex_%d", k);
#endif
    ASSERT_EQ(UI_ERROR_NONE,
              ui_form_group_add_control(group, key_buf, c_extra[k]));
  }

  /* Duplicate key rejected with UI_ERROR_CONFLICT */
  ASSERT_EQ(UI_ERROR_CONFLICT,
            ui_form_group_add_control(group, "username", c_age));

  /* Nested group + ancestor cycle detection */
  memset(&n_sub, 0, sizeof(n_sub));
  n_sub.type = UI_FORM_NODE_GROUP;
  n_sub.node.group = sub;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_add_node(group, "sub", n_sub));

  memset(&n_root, 0, sizeof(n_root));
  n_root.type = UI_FORM_NODE_GROUP;
  n_root.node.group = group;
  ASSERT_EQ(UI_ERROR_CYCLE, ui_form_group_add_node(sub, "cycle", n_root));

  /* Destroying child groups while attached to parent group and parent array */
  memset(&n_sub, 0, sizeof(n_sub));
  n_sub.type = UI_FORM_NODE_GROUP;
  n_sub.node.group = sub_in_grp;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_add_node(group, "temp_grp", n_sub));
  /* Overwrite parent_key before destroying to cover parent_key replacement */
  ASSERT_EQ(UI_ERROR_NONE,
            _ui_form_group_set_parent(sub_in_grp, group, "temp_grp", NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(sub_in_grp));

  memset(&n_sub, 0, sizeof(n_sub));
  n_sub.type = UI_FORM_NODE_GROUP;
  n_sub.node.group = sub_in_arr;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_array_push(arr, n_sub));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(sub_in_arr));

  /* Lookups */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_get_node(group, "username", &out_node));
  ASSERT_EQ(UI_FORM_NODE_CONTROL, out_node.type);
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_form_group_get_node(group, "missing", &out_node));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_get_control(group, "username", &out_ctrl));
  ASSERT(out_ctrl == c_user);
  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_form_group_get_control(group, "missing", &out_ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_control(group, "sub", &out_ctrl));

  /* Reactive status & validity signals */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_status(group, &status));
  ASSERT_EQ(UI_FORM_STATUS_VALID, status);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_is_valid(group, &valid));
  ASSERT_EQ(UI_TRUE, valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_status_signal(group, &st_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_is_valid_signal(group, &val_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_cfc(group, &cfc_grp));
  ASSERT(cfc_grp != NULL);

  /* Debounce PENDING aggregation + validate_all with non-NULL and NULL out */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_debounce_ms(c_age, 200));
  val.int_val = 29;
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(c_age, val));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_status(group, &status));
  ASSERT_EQ(UI_FORM_STATUS_PENDING, status);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_validate_all(group, &status));
  ASSERT_EQ(UI_FORM_STATUS_VALID, status);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_validate_all(group, NULL));

  /* c_orm_validate schema validation via ui_form_group_validate_orm_meta */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_validate_orm_meta(group, &g_profile_meta, &valid));
  ASSERT_EQ(UI_TRUE, valid);

  memset(&val, 0, sizeof(val));
  val.ptr_val = (void *)"too_long_username";
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_set_value(c_user, val));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_form_group_validate_orm_meta(group, &g_profile_meta, &valid));
  ASSERT_EQ(UI_FALSE, valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_is_valid(group, &valid));
  ASSERT_EQ(UI_FALSE, valid);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_get_status(group, &status));
  ASSERT_EQ(UI_FORM_STATUS_INVALID, status);
  ASSERT_EQ(UI_ERROR_NONE, ui_form_control_get_error(c_user, &err_msg));
  ASSERT(err_msg != NULL);

  /* Touch propagation & reset */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_mark_all_as_touched(group));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_reset(group));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_is_valid(group, &valid));
  ASSERT_EQ(UI_TRUE, valid);

  /* Remove non-terminal child (shifts entries) & terminal child */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_remove(group, "ex_0"));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_remove(group, "sub"));
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_form_group_remove(group, "sub"));

  /* Idempotent destroy while group still holds remaining children */
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(sub));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(group));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(group));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  PASS();
}

TEST test_form_group_null_and_oom(void) {
  struct ui_arena *arena = NULL;
  ui_form_group_t *group = NULL;
  ui_form_group_t *dead_grp = NULL;
  ui_form_node_t bad_node;
  ui_form_node_t out_node;
  ui_form_control_t *out_ctrl = NULL;
  ui_signal_t *sig = NULL;
  cfc_form_group_t *cfc_grp = NULL;
  enum ui_form_status st = UI_FORM_STATUS_VALID;
  ui_bool_t valid = UI_FALSE;
  union ui_signal_payload val;
#ifdef UI_TEST_MOCK_ALLOC
  ui_form_control_t *ctrl = NULL;
  ui_form_node_t good_node;
  int i;
#endif

  memset(&bad_node, 0, sizeof(bad_node));
  bad_node.type = UI_FORM_NODE_CONTROL;
  bad_node.node.control = NULL;
  memset(&val, 0, sizeof(val));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_create(
                               arena, UI_SIGNAL_MODE_SINGLE_THREADED, &group));
  ASSERT_EQ(
      UI_ERROR_NONE,
      ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &dead_grp));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(dead_grp));

  /* Exhaustive NULL and destroyed-handle checks */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_create(NULL, UI_SIGNAL_MODE_SINGLE_THREADED, &group));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_destroy(NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_add_node(NULL, "k", bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_add_node(dead_grp, "k", bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_add_node(group, NULL, bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_add_node(group, "", bad_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_add_node(group, "k", bad_node));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_remove(NULL, "k"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_remove(dead_grp, "k"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_remove(group, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_node(NULL, "k", &out_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_node(group, NULL, &out_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_node(group, "k", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_control(NULL, "k", &out_ctrl));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_control(group, "k", NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_get_status(group, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_get_status(NULL, &st));
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, _ui_form_group_get_status_internal(
                                        group, &st, UI_FORM_MAX_DEPTH + 1u));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_is_valid(group, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_is_valid(NULL, &valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_validate_all(NULL, &st));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_mark_all_as_touched(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_reset(NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_status_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_status_signal(group, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_is_valid_signal(NULL, &sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_is_valid_signal(group, NULL));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_validate_orm_meta(group, &g_profile_meta, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_validate_orm_meta(NULL, &g_profile_meta, &valid));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_validate_orm_meta(group, NULL, &valid));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_get_cfc(NULL, &cfc_grp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_form_group_get_cfc(dead_grp, &cfc_grp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_form_group_get_cfc(group, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            _ui_form_group_set_parent(NULL, NULL, NULL, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));

#ifdef UI_TEST_MOCK_ALLOC
  /* OOM on default graph init + every allocation inside ui_form_group_create */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  for (i = 0; i < 30; ++i) {
    ui_error_t rc;
    arena = NULL;
    group = NULL;
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(24, &arena));

    g_malloc_fail_countdown = i;
    rc = ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &group);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_form_group_destroy(group));
      ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  }

  /* OOM on every allocation inside ui_form_group_add_node (realloc, strdup,
   * cfc_form_group_add_node, and _ui_form_node_bind_parent strdup) */
  for (i = 0; i < 15; ++i) {
    ui_error_t rc;
    arena = NULL;
    group = NULL;
    ctrl = NULL;
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &arena));
    ASSERT_EQ(
        UI_ERROR_NONE,
        ui_form_group_create(arena, UI_SIGNAL_MODE_SINGLE_THREADED, &group));
    ASSERT_EQ(UI_ERROR_NONE, ui_form_control_create(
                                 arena, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                                 UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl));
    memset(&good_node, 0, sizeof(good_node));
    good_node.type = UI_FORM_NODE_CONTROL;
    good_node.node.control = ctrl;

    g_malloc_fail_countdown = i;
    rc = ui_form_group_add_node(group, "field_a", good_node);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
    if (rc == UI_ERROR_NONE) {
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  /* OOM inside _ui_form_group_set_parent preserves existing parent_key */
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(1024, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_form_group_create(
                               arena, UI_SIGNAL_MODE_SINGLE_THREADED, &group));
  ASSERT_EQ(UI_ERROR_NONE,
            _ui_form_group_set_parent(group, NULL, "orig_k", NULL));
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            _ui_form_group_set_parent(group, NULL, "parent_k", NULL));
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
#endif

  PASS();
}

SUITE(ui_form_group_suite) {
  RUN_TEST(test_form_group_hierarchy_status_and_orm);
  RUN_TEST(test_form_group_null_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_form_group_suite);
  GREATEST_MAIN_END();
}
