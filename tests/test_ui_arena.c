/**
 * @file test_ui_arena.c
 * @brief Exhaustive greatest.h unit tests for ui_arena backed by cfc_arena_t.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "ui_test_greatest_oom.h"
#include "../include/ui_arena.h"
#include "../include/ui_types.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static ui_error_t arena_cleanup_ok(void *user_data) {
  int *order_log = (int *)user_data;
  *order_log = (*order_log * 10) + 1;
  return UI_ERROR_NONE;
}

static ui_error_t arena_cleanup_ok2(void *user_data) {
  int *order_log = (int *)user_data;
  *order_log = (*order_log * 10) + 2;
  return UI_ERROR_NONE;
}

static ui_error_t arena_cleanup_fail(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_SYNC_FAILED;
}

static ui_error_t arena_cleanup_fail2(void *user_data) {
  void *unused_ud = user_data;
  user_data = unused_ud;
  return UI_ERROR_IO_FAILED;
}

TEST test_arena_cleanup_hooks(void) {
  struct ui_arena *arena = NULL;
  void *fill = NULL;
  ui_error_t rc;
  int order_log = 0;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_arena_register_cleanup(NULL, arena_cleanup_ok, NULL));

  rc = ui_arena_create(64, &arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_arena_register_cleanup(arena, NULL, NULL));

  /* LIFO execution order on reset: ok registered first, ok2 second -> 21 */
  rc = ui_arena_register_cleanup(arena, arena_cleanup_ok, &order_log);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_register_cleanup(arena, arena_cleanup_ok2, &order_log);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_reset(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(21, order_log);

  /* Failing cleanup on reset still resets underlying cfc_arena and percolates
   * first error */
  rc = ui_arena_register_cleanup(arena, arena_cleanup_fail2, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_register_cleanup(arena, arena_cleanup_fail, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_reset(arena);
  ASSERT_EQ(UI_ERROR_SYNC_FAILED, rc);
  {
    struct ui_arena_savepoint post_reset_sp;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_save(arena, &post_reset_sp));
    ASSERT_EQ(0u, post_reset_sp.used);
    ASSERT_EQ(NULL, post_reset_sp.block);
  }

  /* OOM when registering cleanup on full block */
  rc = ui_arena_alloc(arena, 64, 8, &fill);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_malloc_fail_countdown = 0;
  rc = ui_arena_register_cleanup(arena, arena_cleanup_ok, &order_log);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  /* Failing cleanup on destroy still frees arena and returns cleanup error */
  rc = ui_arena_register_cleanup(arena, arena_cleanup_fail, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_destroy(arena);
  ASSERT_EQ(UI_ERROR_SYNC_FAILED, rc);

  PASS();
}

TEST test_arena_invalid_args_and_create_oom(void) {
  struct ui_arena *arena = NULL;
  void *ptr = NULL;
  ui_error_t rc;
  int fail_step;

  rc = ui_arena_create(0, &arena);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = ui_arena_create(1024, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  for (fail_step = 0; fail_step <= 3; ++fail_step) {
    g_malloc_fail_countdown = fail_step;
    rc = ui_arena_create(1024, &arena);
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    ASSERT_EQ(NULL, arena);
  }

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_reset(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_alloc(NULL, 100, 8, &ptr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_calloc(NULL, 4, 8, 8, &ptr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_as_cfc_allocator(NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_get_cfc(NULL, NULL));

  PASS();
}

TEST test_arena_alloc_save_restore_and_adapters(void) {
  struct ui_arena *arena = NULL;
  struct ui_arena_savepoint empty_sp;
  struct ui_arena_savepoint bad_sp;
  struct ui_arena_savepoint sps[100];
  cfc_allocator_t cfc_alloc;
  cfc_arena_t *raw_cfc = NULL;
  void *ptr0 = NULL;
  void *ptr1 = NULL;
  void *ptr2 = NULL;
  void *ptr3 = NULL;
  void *ad_ptr = NULL;
  void *ad_resized = NULL;
  ui_error_t rc;
  cfc_error_e cfc_rc;
  int i;

  rc = ui_arena_create(1024, &arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(arena != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_get_cfc(arena, NULL));
  rc = ui_arena_get_cfc(arena, &raw_cfc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(raw_cfc != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_as_cfc_allocator(arena, NULL));
  rc = ui_arena_as_cfc_allocator(arena, &cfc_alloc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  cfc_rc = cfc_alloc_malloc(&cfc_alloc, 24, &ad_ptr);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT(ad_ptr != NULL);
  memset(ad_ptr, 0x5A, 24);
  cfc_rc = cfc_alloc_realloc(&cfc_alloc, ad_ptr, 48, &ad_resized);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT(ad_resized != NULL);
  cfc_rc = cfc_alloc_free_ptr(&cfc_alloc, ad_resized);
  ASSERT_EQ(CFC_OK, cfc_rc);

  rc = ui_arena_reset(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Empty savepoint test */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_save(NULL, &empty_sp));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_save(arena, NULL));
  rc = ui_arena_save(arena, &empty_sp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0u, empty_sp.used);
  ASSERT_EQ(NULL, empty_sp.block);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_restore(NULL, empty_sp));
  rc = ui_arena_restore(arena, empty_sp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  bad_sp.block = (struct ui_arena_block *)(ui_uintptr)99;
  bad_sp.used = 0;
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_restore(arena, bad_sp));

  /* Alloc argument checks */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_alloc(arena, 100, 8, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_alloc(arena, 100, 0, &ptr1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_alloc(arena, 100, 7, &ptr1));

  /* Zero-size allocation */
  rc = ui_arena_alloc(arena, 0, 4, &ptr0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(ptr0 != NULL);

  /* Alignments 4, 8, 16, 32 */
  rc = ui_arena_alloc(arena, 100, 4, &ptr1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0u, (ui_uintptr)ptr1 % 4u);

  rc = ui_arena_alloc(arena, 100, 8, &ptr1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0u, (ui_uintptr)ptr1 % 8u);

  rc = ui_arena_alloc(arena, 200, 16, &ptr2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0u, (ui_uintptr)ptr2 % 16u);

  rc = ui_arena_alloc(arena, 2048, 32, &ptr3);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0u, (ui_uintptr)ptr3 % 32u);

  /* Calloc tests */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_arena_calloc(arena, 4, 8, 8, NULL));
  ASSERT_EQ(UI_ERROR_OVERFLOW,
            ui_arena_calloc(arena, ((size_t)-1) / 2 + 2, 4, 8, &ptr2));
  rc = ui_arena_calloc(arena, 16, sizeof(int), 8, &ptr2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < 16; ++i) {
    ASSERT_EQ(0, ((int *)ptr2)[i]);
  }

  /* OOM on block expansion */
  g_malloc_fail_countdown = 0;
  rc = ui_arena_alloc(arena, 4096, 32, &ptr3);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  /* Debug zeroing after reset */
  rc = ui_arena_alloc(arena, 128, 8, &ptr1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  memset(ptr1, 0xFF, 128);
  rc = ui_arena_reset(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_arena_alloc(arena, 128, 8, &ptr2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
#ifndef NDEBUG
  for (i = 0; i < 128; ++i) {
    ASSERT_EQ(0, ((unsigned char *)ptr2)[i]);
  }
#endif

  /* Nested save/restore 100 levels deep */
  rc = ui_arena_reset(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < 100; ++i) {
    rc = ui_arena_save(arena, &sps[i]);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_arena_alloc(arena, 32, 8, &ptr1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  for (i = 99; i >= 0; --i) {
    rc = ui_arena_restore(arena, sps[i]);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = ui_arena_destroy(arena);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  PASS();
}

static greatest_err_t sweep_arena_multiblock_lifecycle(void *udata) {
  void *unused_udata = udata;
  struct ui_arena *arena = NULL;
  void *p1 = NULL;
  void *p2 = NULL;
  int cleanup_log = 0;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t d_rc = UI_ERROR_NONE;

  udata = unused_udata;
  rc = ui_arena_create(64U, &arena);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  rc = ui_arena_alloc(arena, 48U, 8U, &p1);
  if (rc == UI_ERROR_NONE) {
    rc = ui_arena_alloc(arena, 96U, 16U, &p2);
  }
  if (rc == UI_ERROR_NONE) {
    rc = ui_arena_register_cleanup(arena, arena_cleanup_ok, &cleanup_log);
  }
  d_rc = ui_arena_destroy(arena);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return UI_GREATEST_OOM_MAP_ERR(rc);
}

TEST test_arena_greatest_oom_sweeps(void) {
  UI_ASSERT_OOM_SWEEP(sweep_arena_multiblock_lifecycle, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_arena_multiblock_lifecycle, NULL, 0);
  PASS();
}

SUITE(ui_arena_suite) {
  RUN_TEST(test_arena_invalid_args_and_create_oom);
  RUN_TEST(test_arena_alloc_save_restore_and_adapters);
  RUN_TEST(test_arena_cleanup_hooks);
  RUN_TEST(test_arena_greatest_oom_sweeps);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_arena_suite);
  GREATEST_MAIN_END();
}
