/**
 * @file ui_error.c
 * @brief Bidirectional cfc_error_e <-> ui_error_t translators and
 * cfc_allocator_t binding to C_MULTIPLATFORM_MALLOC/REALLOC/FREE.
 */

/* clang-format off */
#include "../include/ui_error.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @brief Allocates heap memory for c-frontend-core via C_MULTIPLATFORM_MALLOC.
 *
 * @param ctx Unused allocator context pointer.
 * @param size Requested allocation size in bytes.
 * @param out_ptr Output pointer receiving the allocated block address.
 * @return CFC_OK on success, CFC_ERR_INVAL if out_ptr is NULL, or
 * CFC_ERR_NOMEM on allocation failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_cfc_malloc_cb(void *ctx, size_t size,
                                                   void **out_ptr) {
  void *unused_ctx = ctx;
  void *ptr = NULL;

  ctx = unused_ctx;
  if (!out_ptr) {
    return CFC_ERR_INVAL;
  }
  ptr = C_MULTIPLATFORM_MALLOC(size == 0 ? 1 : size);
  if (!ptr) {
    *out_ptr = NULL;
    return CFC_ERR_NOMEM;
  }
  *out_ptr = ptr;
  return CFC_OK;
}

/**
 * @brief Resizes heap memory for c-frontend-core via C_MULTIPLATFORM_REALLOC.
 *
 * @param ctx Unused allocator context pointer.
 * @param ptr Existing allocation pointer (or NULL).
 * @param new_size Requested new byte size.
 * @param out_ptr Output pointer receiving the resized block address.
 * @return CFC_OK on success, CFC_ERR_INVAL if out_ptr is NULL, or
 * CFC_ERR_NOMEM on reallocation failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_cfc_realloc_cb(void *ctx, void *ptr,
                                                    size_t new_size,
                                                    void **out_ptr) {
  void *unused_ctx = ctx;
  void *resized = NULL;

  ctx = unused_ctx;
  if (!out_ptr) {
    return CFC_ERR_INVAL;
  }
  resized = C_MULTIPLATFORM_REALLOC(ptr, new_size == 0 ? 1 : new_size);
  if (!resized) {
    return CFC_ERR_NOMEM;
  }
  *out_ptr = resized;
  return CFC_OK;
}

/**
 * @brief Frees heap memory for c-frontend-core via C_MULTIPLATFORM_FREE.
 *
 * @param ctx Unused allocator context pointer.
 * @param ptr Pointer to free (NULL is a safe no-op).
 * @return CFC_OK always.
 */
static CFC_NO_DISCARD cfc_error_e ui_cfc_free_cb(void *ctx, void *ptr) {
  void *unused_ctx = ctx;

  ctx = unused_ctx;
  C_MULTIPLATFORM_FREE(ptr);
  return CFC_OK;
}

/**
 * @brief Exported cfc_allocator_t vtable routing all allocations through
 * C_MULTIPLATFORM_MALLOC / REALLOC / FREE.
 */
const cfc_allocator_t g_ui_cfc_allocator = {NULL, ui_cfc_malloc_cb,
                                            ui_cfc_realloc_cb, ui_cfc_free_cb};

/**
 * @brief Lookup table mapping cfc_error_e [0..CFC_ERR_UNSUPPORTED] to exact
 * ui_error_t counterparts.
 */
static const ui_error_t s_cfc_to_ui_map[21] = {
    UI_ERROR_NONE,              /* CFC_OK = 0 */
    UI_ERROR_OUT_OF_MEMORY,     /* CFC_ERR_NOMEM = 1 */
    UI_ERROR_INVALID_ARGUMENT,  /* CFC_ERR_INVAL = 2 */
    UI_ERROR_NOT_FOUND,         /* CFC_ERR_NOT_FOUND = 3 */
    UI_ERROR_IO_FAILED,         /* CFC_ERR_IO = 4 */
    UI_ERROR_DB_FAILED,         /* CFC_ERR_DB = 5 */
    UI_ERROR_NETWORK_FAILED,    /* CFC_ERR_NETWORK = 6 */
    UI_ERROR_HTTP_STATUS,       /* CFC_ERR_HTTP_STATUS = 7 */
    UI_ERROR_AUTH_FAILED,       /* CFC_ERR_AUTH = 8 */
    UI_ERROR_CONFLICT,          /* CFC_ERR_CONFLICT = 9 */
    UI_ERROR_VALIDATION_FAILED, /* CFC_ERR_VALIDATION = 10 */
    UI_ERROR_PARSE_FAILED,      /* CFC_ERR_PARSE = 11 */
    UI_ERROR_OVERFLOW,          /* CFC_ERR_OVERFLOW = 12 */
    UI_ERROR_EMPTY_STACK,       /* CFC_ERR_EMPTY_STACK = 13 */
    UI_ERROR_CYCLE,             /* CFC_ERR_CYCLE = 14 */
    UI_ERROR_GUARD_BLOCKED,     /* CFC_ERR_GUARD_BLOCKED = 15 */
    UI_ERROR_REDIRECT_LOOP,     /* CFC_ERR_REDIRECT_LOOP = 16 */
    UI_ERROR_CANCELLED,         /* CFC_ERR_CANCELLED = 17 */
    UI_ERROR_SYNC_FAILED,       /* CFC_ERR_SYNC = 18 */
    UI_ERROR_CRYPTO_FAILED,     /* CFC_ERR_CRYPTO = 19 */
    UI_ERROR_UNSUPPORTED        /* CFC_ERR_UNSUPPORTED = 20 */
};

/**
 * @brief Directly maps and returns the ui_error_t counterpart for a
 * cfc_error_e enumerator.
 *
 * @param cfc_err Error status returned by c-frontend-core.
 * @return Exact corresponding ui_error_t enumerator.
 */
ui_error_t ui_error_map_cfc(cfc_error_e cfc_err) {
  int code = (int)cfc_err;
  if (code >= 0 && code <= (int)CFC_ERR_UNSUPPORTED) {
    return s_cfc_to_ui_map[code];
  }
  return UI_ERROR_UNKNOWN;
}

/**
 * @brief Translates a cfc_error_e enumerator to its exact ui_error_t
 * counterpart via an output pointer.
 *
 * @param cfc_err Error status returned by c-frontend-core.
 * @param out_err Non-NULL output pointer receiving the mapped ui_error_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if out_err is
 * NULL.
 */
ui_error_t ui_error_from_cfc(cfc_error_e cfc_err, ui_error_t *out_err) {
  int code = (int)cfc_err;
  if (!out_err) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (code >= 0 && code <= (int)CFC_ERR_UNSUPPORTED) {
    *out_err = s_cfc_to_ui_map[code];
  } else {
    *out_err = UI_ERROR_UNKNOWN;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Directly maps and returns the cfc_error_e counterpart for a
 * ui_error_t enumerator.
 *
 * @param ui_err Error status returned by a UI engine callback.
 * @return Corresponding cfc_error_e enumerator.
 */
CFC_NO_DISCARD cfc_error_e ui_error_to_cfc(ui_error_t ui_err) {
  switch (ui_err) {
  case UI_ERROR_NONE:
    return CFC_OK;
  case UI_ERROR_OUT_OF_MEMORY:
    return CFC_ERR_NOMEM;
  case UI_ERROR_INVALID_ARGUMENT:
  case UI_ERROR_OUT_OF_BOUNDS:
  case UI_ERROR_LAYOUT_VIOLATION:
    return CFC_ERR_INVAL;
  case UI_ERROR_QUEUE_FULL:
  case UI_ERROR_OVERFLOW:
    return CFC_ERR_OVERFLOW;
  case UI_ERROR_QUEUE_EMPTY:
  case UI_ERROR_EMPTY_STACK:
    return CFC_ERR_EMPTY_STACK;
  case UI_ERROR_NOT_FOUND:
    return CFC_ERR_NOT_FOUND;
  case UI_ERROR_PARSE_FAILED:
    return CFC_ERR_PARSE;
  case UI_ERROR_EOF:
  case UI_ERROR_IO_FAILED:
    return CFC_ERR_IO;
  case UI_ERROR_UNSUPPORTED:
    return CFC_ERR_UNSUPPORTED;
  case UI_ERROR_DB_FAILED:
    return CFC_ERR_DB;
  case UI_ERROR_NETWORK_FAILED:
    return CFC_ERR_NETWORK;
  case UI_ERROR_HTTP_STATUS:
    return CFC_ERR_HTTP_STATUS;
  case UI_ERROR_AUTH_FAILED:
    return CFC_ERR_AUTH;
  case UI_ERROR_CONFLICT:
    return CFC_ERR_CONFLICT;
  case UI_ERROR_VALIDATION_FAILED:
    return CFC_ERR_VALIDATION;
  case UI_ERROR_CYCLE:
    return CFC_ERR_CYCLE;
  case UI_ERROR_GUARD_BLOCKED:
    return CFC_ERR_GUARD_BLOCKED;
  case UI_ERROR_REDIRECT_LOOP:
    return CFC_ERR_REDIRECT_LOOP;
  case UI_ERROR_CANCELLED:
    return CFC_ERR_CANCELLED;
  case UI_ERROR_SYNC_FAILED:
  case UI_ERROR_UNKNOWN:
    return CFC_ERR_SYNC;
  case UI_ERROR_CRYPTO_FAILED:
    return CFC_ERR_CRYPTO;
  default:
    return CFC_ERR_INVAL;
  }
}

/**
 * @brief Coalesces a primary `ui_error_t` with a secondary `ui_error_t`
 * cleanup/destructor status, preserving `primary_err` when non-zero and
 * otherwise returning `cleanup_err`.
 *
 * @param primary_err Primary UI operation error status.
 * @param cleanup_err Secondary UI cleanup or destructor error status.
 * @return `primary_err` if non-`UI_ERROR_NONE`, else `cleanup_err`.
 */
ui_error_t ui_error_coalesce_destroy(ui_error_t primary_err,
                                     ui_error_t cleanup_err) {
  if (primary_err != UI_ERROR_NONE) {
    return primary_err;
  }
  return cleanup_err;
}

/**
 * @brief Coalesces a primary `ui_error_t` with a `cfc_error_e` cleanup status,
 * preserving `primary_err` when non-zero and otherwise mapping `cleanup_err`.
 *
 * @param primary_err Primary UI operation error status.
 * @param cleanup_err Secondary c-frontend-core cleanup status.
 * @return `primary_err` if non-`UI_ERROR_NONE`, else mapped `cleanup_err`.
 */
ui_error_t ui_error_coalesce_cfc(ui_error_t primary_err,
                                 cfc_error_e cleanup_err) {
  if (primary_err != UI_ERROR_NONE) {
    return primary_err;
  }
  return ui_error_map_cfc(cleanup_err);
}

/**
 * @brief Coalesces a primary `ui_error_t` with a `cfc_error_e` destructor or
 * cleanup status, preserving `primary_err` when non-zero and otherwise mapping
 * `cleanup_err`.
 *
 * @param primary_err Primary UI operation error status.
 * @param cleanup_err Secondary c-frontend-core cleanup status.
 * @return `primary_err` if non-`UI_ERROR_NONE`, else mapped `cleanup_err`.
 */
ui_error_t ui_error_coalesce_cfc_destroy(ui_error_t primary_err,
                                         cfc_error_e cleanup_err) {
  if (primary_err != UI_ERROR_NONE) {
    return primary_err;
  }
  return ui_error_map_cfc(cleanup_err);
}

/**
 * @brief Binds C_MULTIPLATFORM_MALLOC, C_MULTIPLATFORM_REALLOC, and
 * C_MULTIPLATFORM_FREE as the process-wide default cfc_allocator_t.
 *
 * @return UI_ERROR_NONE on success, or a mapped error code.
 */
ui_error_t ui_memory_bind_cfc_allocator(void) {
  return ui_error_map_cfc(cfc_allocator_set_default(&g_ui_cfc_allocator));
}
