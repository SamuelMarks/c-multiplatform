/**
 * @file ui_test_mock_mem.h
 * @brief Mock memory allocator and fault-injection hooks for unit testing.
 */

#ifndef UI_TEST_MOCK_MEM_H
#define UI_TEST_MOCK_MEM_H

/* clang-format off */
#include <stddef.h>
#include "../include/ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Countdown before ui_mock_malloc/ui_mock_realloc returns NULL (-1 =
 * disabled). */
extern int g_malloc_fail_countdown;
/** @brief Total count of ui_mock_malloc and ui_mock_realloc invocations. */
extern int g_malloc_called;
/** @brief Fault-injection flag forcing timer clock queries to fail. */
extern int g_ui_timer_clock_gettime_fail;
/** @brief Fault-injection flag forcing clipboard fallback code paths. */
extern int g_ui_clipboard_force_fallback;
/** @brief Fault-injection flag forcing mock I/O operations to fail. */
extern int g_mock_io_fail;
/** @brief Fault-injection flag forcing mock thread operations to fail. */
extern int g_mock_thread_fail;

/** @brief Fault-injection flag forcing GLES2 context creation to fail. */
extern int g_mock_gles2_create_fail;
/** @brief Fault-injection flag forcing GLES2 context destruction to fail. */
extern int g_mock_gles2_destroy_fail;
/** @brief Fault-injection flag forcing GLES2 flush operations to fail. */
extern int g_mock_gles2_flush_fail;
/** @brief Fault-injection flag forcing native backend initialization to fail.
 */
extern int g_native_init_fail;
/** @brief Fault-injection flag forcing GLES initialization to fail. */
extern int g_gles_init_fail;
/** @brief Fault-injection flag forcing DOM append_child calls to fail. */
extern int g_mock_append_child_fail;
/** @brief Countdown before DOM append_child fails (-1 = disabled). */
extern int g_mock_append_child_fail_countdown;
/** @brief Fault-injection mode for UI_STRCPY (0 = off, 1 = immediate, 2 = 2nd
 * call). */
extern int g_mock_strcpy_fail;
/** @brief Fault-injection flag simulating lock contention. */
extern int g_mock_lock_contention;
/** @brief Fault-injection flag forcing CoreGraphics operations to fail. */
extern int g_mock_cg_fail;
/** @brief Fault-injection flag forcing reactive graph operations to fail. */
extern int g_mock_reactive_graph_fail;

/**
 * @brief Pluggable allocation hook signature bridging to external OOM trackers.
 * @param size Requested allocation size in bytes.
 * @return Pointer to allocated block, or NULL on simulated/actual OOM.
 */
typedef void *(*ui_mock_alloc_hook_fn)(size_t size);

/**
 * @brief Pluggable reallocation hook signature bridging to external OOM
 * trackers.
 * @param ptr Existing tracked pointer (or NULL).
 * @param size New requested byte size.
 * @return Pointer to resized block, or NULL on simulated/actual OOM.
 */
typedef void *(*ui_mock_realloc_hook_fn)(void *ptr, size_t size);

/**
 * @brief Pluggable deallocation hook signature bridging to external OOM
 * trackers.
 * @param ptr Pointer to free (NULL is a safe no-op).
 */
typedef void (*ui_mock_free_hook_fn)(void *ptr);

/**
 * @brief Install custom allocator bridge callbacks (e.g. greatest.h
 * TRACK_ALLOC).
 * @param alloc_fn Allocation callback (must be non-NULL).
 * @param realloc_fn Reallocation callback (must be non-NULL).
 * @param free_fn Deallocation callback (must be non-NULL).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if any hook is
 * NULL.
 */
ui_error_t ui_mock_set_alloc_hooks(ui_mock_alloc_hook_fn alloc_fn,
                                   ui_mock_realloc_hook_fn realloc_fn,
                                   ui_mock_free_hook_fn free_fn);

/**
 * @brief Clear any installed allocator bridge callbacks and restore default CRT
 * calls.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_mock_clear_alloc_hooks(void);

/**
 * @brief Mock malloc wrapper supporting countdown faults and external OOM
 * hooks.
 * @param size Requested byte size.
 * @return Allocated memory block, or NULL on failure.
 */
void *ui_mock_malloc(size_t size);

/**
 * @brief Mock realloc wrapper supporting countdown faults and external OOM
 * hooks.
 * @param ptr Existing block pointer (or NULL).
 * @param size New requested byte size.
 * @return Resized memory block, or NULL on failure.
 */
void *ui_mock_realloc(void *ptr, size_t size);

/**
 * @brief Mock free wrapper routing through installed OOM hook or CRT free().
 * @param ptr Memory block pointer to release.
 */
void ui_mock_free(void *ptr);

/**
 * @brief Mock strdup wrapper routing allocation through ui_mock_malloc().
 * @param src Null-terminated string to duplicate.
 * @return Newly allocated duplicate string, or NULL on failure.
 */
char *ui_mock_strdup(const char *src);

/**
 * @brief Fault-injection check invoked by UI_STRCPY under UI_TEST_MOCK_ALLOC.
 * @return UI_ERROR_NONE when allowed, or UI_ERROR_OUT_OF_MEMORY when faulted.
 */
ui_error_t ui_mock_strcpy_check(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_TEST_MOCK_MEM_H */
