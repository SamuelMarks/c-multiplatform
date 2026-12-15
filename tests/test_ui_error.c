/**
 * @file test_ui_error.c
 * @brief Exhaustive greatest.h unit tests for ui_error <-> cfc_error_e
 * translators and cfc_allocator_t binding.
 */

/* clang-format off */
#include "greatest.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

TEST test_cfc_to_ui_error_mappings(void) {
  ui_error_t out = UI_ERROR_UNKNOWN;
  ui_error_t rc;

  rc = ui_error_from_cfc(CFC_OK, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = ui_error_from_cfc(CFC_OK, &out);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_ERROR_NONE, out);

  rc = ui_error_from_cfc((cfc_error_e)999, &out);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_ERROR_UNKNOWN, out);

  rc = ui_error_from_cfc((cfc_error_e)(-1), &out);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_ERROR_UNKNOWN, out);

  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_error_map_cfc((cfc_error_e)(-1)));

  ASSERT_EQ(UI_ERROR_NONE, ui_error_map_cfc(CFC_OK));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_error_map_cfc(CFC_ERR_NOMEM));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_error_map_cfc(CFC_ERR_INVAL));
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_error_map_cfc(CFC_ERR_NOT_FOUND));
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_error_map_cfc(CFC_ERR_IO));
  ASSERT_EQ(UI_ERROR_DB_FAILED, ui_error_map_cfc(CFC_ERR_DB));
  ASSERT_EQ(UI_ERROR_NETWORK_FAILED, ui_error_map_cfc(CFC_ERR_NETWORK));
  ASSERT_EQ(UI_ERROR_HTTP_STATUS, ui_error_map_cfc(CFC_ERR_HTTP_STATUS));
  ASSERT_EQ(UI_ERROR_AUTH_FAILED, ui_error_map_cfc(CFC_ERR_AUTH));
  ASSERT_EQ(UI_ERROR_CONFLICT, ui_error_map_cfc(CFC_ERR_CONFLICT));
  ASSERT_EQ(UI_ERROR_VALIDATION_FAILED, ui_error_map_cfc(CFC_ERR_VALIDATION));
  ASSERT_EQ(UI_ERROR_PARSE_FAILED, ui_error_map_cfc(CFC_ERR_PARSE));
  ASSERT_EQ(UI_ERROR_OVERFLOW, ui_error_map_cfc(CFC_ERR_OVERFLOW));
  ASSERT_EQ(UI_ERROR_EMPTY_STACK, ui_error_map_cfc(CFC_ERR_EMPTY_STACK));
  ASSERT_EQ(UI_ERROR_CYCLE, ui_error_map_cfc(CFC_ERR_CYCLE));
  ASSERT_EQ(UI_ERROR_GUARD_BLOCKED, ui_error_map_cfc(CFC_ERR_GUARD_BLOCKED));
  ASSERT_EQ(UI_ERROR_REDIRECT_LOOP, ui_error_map_cfc(CFC_ERR_REDIRECT_LOOP));
  ASSERT_EQ(UI_ERROR_CANCELLED, ui_error_map_cfc(CFC_ERR_CANCELLED));
  ASSERT_EQ(UI_ERROR_SYNC_FAILED, ui_error_map_cfc(CFC_ERR_SYNC));
  ASSERT_EQ(UI_ERROR_CRYPTO_FAILED, ui_error_map_cfc(CFC_ERR_CRYPTO));
  ASSERT_EQ(UI_ERROR_UNSUPPORTED, ui_error_map_cfc(CFC_ERR_UNSUPPORTED));
  ASSERT_EQ(UI_ERROR_UNKNOWN, ui_error_map_cfc((cfc_error_e)999));

  ASSERT_EQ(UI_ERROR_SYNC_FAILED,
            ui_error_coalesce_cfc(UI_ERROR_SYNC_FAILED, CFC_OK));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_error_coalesce_cfc(UI_ERROR_NONE, CFC_ERR_NOMEM));
  ASSERT_EQ(UI_ERROR_NONE, ui_error_coalesce_cfc(UI_ERROR_NONE, CFC_OK));

  ASSERT_EQ(UI_ERROR_SYNC_FAILED,
            ui_error_coalesce_destroy(UI_ERROR_SYNC_FAILED, UI_ERROR_NONE));
  ASSERT_EQ(
      UI_ERROR_SYNC_FAILED,
      ui_error_coalesce_destroy(UI_ERROR_SYNC_FAILED, UI_ERROR_IO_FAILED));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_error_coalesce_destroy(UI_ERROR_NONE, UI_ERROR_OUT_OF_MEMORY));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_error_coalesce_destroy(UI_ERROR_NONE, UI_ERROR_NONE));

  ASSERT_EQ(UI_ERROR_SYNC_FAILED,
            ui_error_coalesce_cfc_destroy(UI_ERROR_SYNC_FAILED, CFC_OK));
  ASSERT_EQ(UI_ERROR_SYNC_FAILED,
            ui_error_coalesce_cfc_destroy(UI_ERROR_SYNC_FAILED, CFC_ERR_IO));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_error_coalesce_cfc_destroy(UI_ERROR_NONE, CFC_ERR_NOMEM));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_error_coalesce_cfc_destroy(UI_ERROR_NONE, CFC_OK));

  PASS();
}

TEST test_ui_to_cfc_error_mappings(void) {
  ASSERT_EQ(CFC_OK, ui_error_to_cfc(UI_ERROR_NONE));
  ASSERT_EQ(CFC_ERR_NOMEM, ui_error_to_cfc(UI_ERROR_OUT_OF_MEMORY));
  ASSERT_EQ(CFC_ERR_INVAL, ui_error_to_cfc(UI_ERROR_INVALID_ARGUMENT));
  ASSERT_EQ(CFC_ERR_INVAL, ui_error_to_cfc(UI_ERROR_OUT_OF_BOUNDS));
  ASSERT_EQ(CFC_ERR_INVAL, ui_error_to_cfc(UI_ERROR_LAYOUT_VIOLATION));
  ASSERT_EQ(CFC_ERR_OVERFLOW, ui_error_to_cfc(UI_ERROR_QUEUE_FULL));
  ASSERT_EQ(CFC_ERR_OVERFLOW, ui_error_to_cfc(UI_ERROR_OVERFLOW));
  ASSERT_EQ(CFC_ERR_EMPTY_STACK, ui_error_to_cfc(UI_ERROR_QUEUE_EMPTY));
  ASSERT_EQ(CFC_ERR_EMPTY_STACK, ui_error_to_cfc(UI_ERROR_EMPTY_STACK));
  ASSERT_EQ(CFC_ERR_NOT_FOUND, ui_error_to_cfc(UI_ERROR_NOT_FOUND));
  ASSERT_EQ(CFC_ERR_PARSE, ui_error_to_cfc(UI_ERROR_PARSE_FAILED));
  ASSERT_EQ(CFC_ERR_IO, ui_error_to_cfc(UI_ERROR_EOF));
  ASSERT_EQ(CFC_ERR_IO, ui_error_to_cfc(UI_ERROR_IO_FAILED));
  ASSERT_EQ(CFC_ERR_UNSUPPORTED, ui_error_to_cfc(UI_ERROR_UNSUPPORTED));
  ASSERT_EQ(CFC_ERR_DB, ui_error_to_cfc(UI_ERROR_DB_FAILED));
  ASSERT_EQ(CFC_ERR_NETWORK, ui_error_to_cfc(UI_ERROR_NETWORK_FAILED));
  ASSERT_EQ(CFC_ERR_HTTP_STATUS, ui_error_to_cfc(UI_ERROR_HTTP_STATUS));
  ASSERT_EQ(CFC_ERR_AUTH, ui_error_to_cfc(UI_ERROR_AUTH_FAILED));
  ASSERT_EQ(CFC_ERR_CONFLICT, ui_error_to_cfc(UI_ERROR_CONFLICT));
  ASSERT_EQ(CFC_ERR_VALIDATION, ui_error_to_cfc(UI_ERROR_VALIDATION_FAILED));
  ASSERT_EQ(CFC_ERR_CYCLE, ui_error_to_cfc(UI_ERROR_CYCLE));
  ASSERT_EQ(CFC_ERR_GUARD_BLOCKED, ui_error_to_cfc(UI_ERROR_GUARD_BLOCKED));
  ASSERT_EQ(CFC_ERR_REDIRECT_LOOP, ui_error_to_cfc(UI_ERROR_REDIRECT_LOOP));
  ASSERT_EQ(CFC_ERR_CANCELLED, ui_error_to_cfc(UI_ERROR_CANCELLED));
  ASSERT_EQ(CFC_ERR_SYNC, ui_error_to_cfc(UI_ERROR_SYNC_FAILED));
  ASSERT_EQ(CFC_ERR_SYNC, ui_error_to_cfc(UI_ERROR_UNKNOWN));
  ASSERT_EQ(CFC_ERR_CRYPTO, ui_error_to_cfc(UI_ERROR_CRYPTO_FAILED));
  ASSERT_EQ(CFC_ERR_INVAL, ui_error_to_cfc((ui_error_t)999));

  PASS();
}

TEST test_cfc_allocator_binding_and_oom(void) {
  ui_error_t rc;
  cfc_error_e cfc_rc;
  void *ptr = NULL;
  void *resized = NULL;

  /* Direct vtable callback edge cases */
  cfc_rc = g_ui_cfc_allocator.malloc_fn(NULL, 16, NULL);
  ASSERT_EQ(CFC_ERR_INVAL, cfc_rc);
  cfc_rc = g_ui_cfc_allocator.realloc_fn(NULL, NULL, 16, NULL);
  ASSERT_EQ(CFC_ERR_INVAL, cfc_rc);

  /* size == 0 branches */
  cfc_rc = g_ui_cfc_allocator.malloc_fn(NULL, 0, &ptr);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT(ptr != NULL);

  cfc_rc = g_ui_cfc_allocator.realloc_fn(NULL, ptr, 0, &resized);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT(resized != NULL);

  cfc_rc = g_ui_cfc_allocator.free_fn(NULL, resized);
  ASSERT_EQ(CFC_OK, cfc_rc);
  cfc_rc = g_ui_cfc_allocator.free_fn(NULL, NULL);
  ASSERT_EQ(CFC_OK, cfc_rc);

  /* Bind default allocator and exercise cfc_malloc / cfc_realloc / OOM */
  rc = ui_memory_bind_cfc_allocator();
  ASSERT_EQ(UI_ERROR_NONE, rc);

  g_malloc_fail_countdown = 0;
  cfc_rc = cfc_malloc(32, &ptr);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(CFC_ERR_NOMEM, cfc_rc);
  ASSERT_EQ(NULL, ptr);

  cfc_rc = cfc_malloc(32, &ptr);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT(ptr != NULL);

  g_malloc_fail_countdown = 0;
  cfc_rc = cfc_realloc(ptr, 64, &resized);
  g_malloc_fail_countdown = -1;
  ASSERT_EQ(CFC_ERR_NOMEM, cfc_rc);

  cfc_rc = cfc_realloc(ptr, 64, &resized);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT(resized != NULL);

  cfc_rc = cfc_free(&resized);
  ASSERT_EQ(CFC_OK, cfc_rc);
  ASSERT_EQ(NULL, resized);

  PASS();
}

SUITE(ui_error_suite) {
  RUN_TEST(test_cfc_to_ui_error_mappings);
  RUN_TEST(test_ui_to_cfc_error_mappings);
  RUN_TEST(test_cfc_allocator_binding_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_error_suite);
  GREATEST_MAIN_END();
}
