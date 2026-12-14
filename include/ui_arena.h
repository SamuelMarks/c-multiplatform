/**
 * @file ui_arena.h
 * @brief Arena allocator definitions backed by c-frontend-core (cfc/arena.h).
 */

#ifndef UI_ARENA_H
#define UI_ARENA_H

/* clang-format off */
#include <stddef.h>
#include "cfc/arena.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle representing a memory arena.
 */
struct ui_arena;

/**
 * @brief Creates a new memory arena backed by cfc_arena_t.
 *
 * @param block_size The size of each contiguous memory block the arena
 * allocates (must be > 0).
 * @param out_arena Pointer to receive the new arena handle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_arena_create(size_t block_size, struct ui_arena **out_arena);

/**
 * @brief Destroys an arena and frees all its associated memory blocks.
 *
 * @param arena The arena to destroy.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT if arena is NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_arena_destroy(struct ui_arena *arena);

/**
 * @brief Allocates memory from the arena.
 *
 * @param arena The arena to allocate from.
 * @param size The number of bytes to allocate.
 * @param alignment The alignment requirement (must be a power of two).
 * @param out_ptr Pointer to receive the allocated memory address.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_arena_alloc(struct ui_arena *arena,
                                                        size_t size,
                                                        size_t alignment,
                                                        void **out_ptr);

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
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_arena_calloc(struct ui_arena *arena,
                                                         size_t count,
                                                         size_t size,
                                                         size_t alignment,
                                                         void **out_ptr);

/**
 * @brief Resets the arena, invalidating all allocations but retaining the
 * blocks for reuse.
 *
 * @param arena The arena to reset.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_arena_reset(struct ui_arena *arena);

/**
 * @brief Opaque handle representing a memory arena block cursor token.
 */
struct ui_arena_block;

/**
 * @brief Represents a savepoint in the arena for rollback.
 */
struct ui_arena_savepoint {
  struct ui_arena_block *block; /**< Encoded block cursor at the savepoint. */
  size_t used; /**< The amount of memory used in the block at the savepoint. */
};

/**
 * @brief Saves the current allocation state of the arena.
 *
 * @param arena The arena to save.
 * @param out_sp Pointer to receive the savepoint.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_arena_save(struct ui_arena *arena, struct ui_arena_savepoint *out_sp);

/**
 * @brief Restores the arena to a previously saved state.
 *
 * @param arena The arena to restore.
 * @param sp The savepoint to restore from.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_arena_restore(struct ui_arena *arena, struct ui_arena_savepoint sp);

/**
 * @brief Populates a cfc_allocator_t virtual method table backed by the arena.
 *
 * @param arena The arena to adapt (must outlive uses of out_alloc).
 * @param out_alloc Pointer to receive the cfc_allocator_t vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_arena_as_cfc_allocator(struct ui_arena *arena, cfc_allocator_t *out_alloc);

/**
 * @brief Retrieves the underlying cfc_arena_t handle owned by the arena.
 *
 * @param arena The arena handle.
 * @param out_cfc_arena Pointer to receive the underlying cfc_arena_t pointer.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_arena_get_cfc(struct ui_arena *arena, cfc_arena_t **out_cfc_arena);

/**
 * @brief Cleanup callback signature invoked in LIFO order when an arena is
 * reset or destroyed.
 *
 * @param user_data Opaque user context supplied at registration.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_arena_cleanup_fn)(void *user_data);

/**
 * @brief Registers a LIFO cleanup callback allocated inside the arena itself,
 * executed automatically on ui_arena_reset or ui_arena_destroy.
 *
 * @param arena The arena to attach the cleanup hook to.
 * @param cleanup_fn Non-NULL cleanup callback.
 * @param user_data Opaque user argument forwarded to cleanup_fn.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT on NULL args, or
 * UI_ERROR_OUT_OF_MEMORY if arena growth fails.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_arena_register_cleanup(
    struct ui_arena *arena, ui_arena_cleanup_fn cleanup_fn, void *user_data);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_ARENA_H */
