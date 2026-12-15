/**
 * @file ui_arena.c
 * @brief Arena allocator implementation backed directly by c-frontend-core
 * (cfc/arena.h).
 */

/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "../include/ui_arena.h"
#include "../include/ui_types.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_arena_cleanup_node
 * @brief Arena-allocated LIFO cleanup hook node for tearing down external
 * registrations (such as cfc signal graph nodes or OS mutexes) on reset or
 * destroy.
 */
struct ui_arena_cleanup_node {
  ui_arena_cleanup_fn cleanup_fn;     /**< Cleanup callback function. */
  void *user_data;                    /**< Opaque callback context. */
  struct ui_arena_cleanup_node *next; /**< Next cleanup node in LIFO list. */
};

/**
 * @struct ui_arena
 * @brief Arena wrapper delegating all block management to cfc_arena_t.
 */
struct ui_arena {
  cfc_arena_t *cfc_arena; /**< Underlying c-frontend-core arena handle. */
  struct ui_arena_cleanup_node
      *cleanups; /**< LIFO list of registered cleanup callbacks. */
};

/**
 * @brief Runs and clears all registered LIFO cleanup callbacks on an arena.
 *
 * @param arena Non-NULL arena handle.
 * @return UI_ERROR_NONE on success, or the first cleanup error encountered.
 */
static ui_error_t ui_arena_run_cleanups_destroy(struct ui_arena *arena) {
  struct ui_arena_cleanup_node *curr = arena->cleanups;
  ui_error_t first_err = UI_ERROR_NONE;

  arena->cleanups = NULL;
  while (curr) {
    struct ui_arena_cleanup_node *next = curr->next;
    ui_error_t cb_rc;

    /** @cond */
#define UI_ARENA_INVOKE_CLEANUP(n) (n)->cleanup_fn((n)->user_data)
    /** @endcond */
    cb_rc = UI_ARENA_INVOKE_CLEANUP(curr);
    if (cb_rc != UI_ERROR_NONE && first_err == UI_ERROR_NONE) {
      first_err = cb_rc;
    }
    curr = next;
  }
  return first_err;
}

/**
 * @brief Creates a new memory arena backed by cfc_arena_t.
 *
 * @param block_size The size of each contiguous memory block the arena
 * allocates (must be > 0).
 * @param out_arena Pointer to receive the new arena handle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_arena_create(size_t block_size, struct ui_arena **out_arena) {
  struct ui_arena *arena = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_arena || block_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_arena = NULL;

  arena = (struct ui_arena *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_arena));
  if (!arena) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  arena->cfc_arena = NULL;
  arena->cleanups = NULL;
  rc = ui_error_map_cfc(
      cfc_arena_create(&g_ui_cfc_allocator, block_size, &arena->cfc_arena));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_arena = arena;
  arena = NULL;

cleanup:
  if (arena != NULL) {
    C_MULTIPLATFORM_FREE(arena);
  }
  return rc;
}

/**
 * @brief Destroys an arena and frees all its associated memory blocks.
 *
 * @param arena The arena to destroy.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT if arena is NULL.
 */
ui_error_t ui_arena_destroy(struct ui_arena *arena) {
  cfc_arena_t *cfc_arena = NULL;
  ui_error_t clean_rc = UI_ERROR_NONE;

  if (!arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  clean_rc = ui_arena_run_cleanups_destroy(arena);
  cfc_arena = arena->cfc_arena;
  C_MULTIPLATFORM_FREE(arena);
  return ui_error_coalesce_cfc_destroy(clean_rc, cfc_arena_destroy(&cfc_arena));
}

/**
 * @brief Allocates memory from the arena.
 *
 * @param arena The arena to allocate from.
 * @param size The number of bytes to allocate.
 * @param alignment The alignment requirement (must be a power of two).
 * @param out_ptr Pointer to receive the allocated memory address.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_arena_alloc(struct ui_arena *arena, size_t size, size_t alignment,
                          void **out_ptr) {
  cfc_error_e cfc_rc;

  if (!arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_arena_alloc(arena->cfc_arena, size, alignment, out_ptr);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  memset(*out_ptr, 0, size == 0 ? 1 : size);

  return UI_ERROR_NONE;
}

/**
 * @brief Allocates zero-initialized array memory from the arena with overflow
 * checking.
 *
 * @param arena The arena to allocate from.
 * @param count Number of elements to allocate.
 * @param size Byte size of each element.
 * @param alignment The alignment requirement (must be a power of two).
 * @param out_ptr Pointer to receive the zeroed allocated memory address.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_arena_calloc(struct ui_arena *arena, size_t count, size_t size,
                           size_t alignment, void **out_ptr) {
  if (!arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_arena_calloc(arena->cfc_arena, count, size, alignment, out_ptr));
}

/**
 * @brief Resets the arena, invalidating all allocations but retaining the
 * blocks for reuse.
 *
 * @param arena The arena to reset.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_arena_reset(struct ui_arena *arena) {
  ui_error_t clean_rc = UI_ERROR_NONE;

  if (!arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  clean_rc = ui_arena_run_cleanups_destroy(arena);
  return ui_error_coalesce_cfc_destroy(clean_rc,
                                       cfc_arena_reset(arena->cfc_arena));
}

/**
 * @brief Saves the current allocation state of the arena.
 *
 * @param arena The arena to save.
 * @param out_sp Pointer to receive the savepoint.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_arena_save(struct ui_arena *arena,
                         struct ui_arena_savepoint *out_sp) {
  cfc_arena_savepoint_t cfc_sp;
  cfc_error_e cfc_rc;

  cfc_sp.block_index = 0;
  cfc_sp.offset = 0;
  cfc_rc =
      cfc_arena_save(arena ? arena->cfc_arena : NULL, out_sp ? &cfc_sp : NULL);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  out_sp->block = (struct ui_arena_block *)(ui_uintptr)cfc_sp.block_index;
  out_sp->used = cfc_sp.offset;
  return UI_ERROR_NONE;
}

/**
 * @brief Restores the arena to a previously saved state.
 *
 * @param arena The arena to restore.
 * @param sp The savepoint to restore from.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_arena_restore(struct ui_arena *arena,
                            struct ui_arena_savepoint sp) {
  cfc_arena_savepoint_t cfc_sp;

  if (!arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_sp.block_index = (size_t)(ui_uintptr)sp.block;
  cfc_sp.offset = sp.used;
  return ui_error_map_cfc(cfc_arena_restore(arena->cfc_arena, cfc_sp));
}

/**
 * @brief Populates a cfc_allocator_t virtual method table backed by the arena.
 *
 * @param arena The arena to adapt (must outlive uses of out_alloc).
 * @param out_alloc Pointer to receive the cfc_allocator_t vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
ui_error_t ui_arena_as_cfc_allocator(struct ui_arena *arena,
                                     cfc_allocator_t *out_alloc) {
  if (!arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_arena_as_allocator(arena->cfc_arena, out_alloc));
}

/**
 * @brief Retrieves the underlying cfc_arena_t handle owned by the arena.
 *
 * @param arena The arena handle.
 * @param out_cfc_arena Pointer to receive the underlying cfc_arena_t pointer.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
ui_error_t ui_arena_get_cfc(struct ui_arena *arena,
                            cfc_arena_t **out_cfc_arena) {
  if (!arena || !out_cfc_arena) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_arena = arena->cfc_arena;
  return UI_ERROR_NONE;
}

/**
 * @brief Registers a LIFO cleanup callback executed when the arena is reset or
 * destroyed.
 *
 * @param arena Non-NULL arena handle.
 * @param cleanup_fn Non-NULL cleanup callback.
 * @param user_data Opaque pointer passed to `cleanup_fn`.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_arena_register_cleanup(struct ui_arena *arena,
                                     ui_arena_cleanup_fn cleanup_fn,
                                     void *user_data) {
  struct ui_arena_cleanup_node *node = NULL;
  void *raw = NULL;
  ui_error_t rc;

  if (!arena || !cleanup_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_arena_cleanup_node),
                      sizeof(void *), &raw);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  node = (struct ui_arena_cleanup_node *)raw;
  node->cleanup_fn = cleanup_fn;
  node->user_data = user_data;
  node->next = arena->cleanups;
  arena->cleanups = node;
  return UI_ERROR_NONE;
}
