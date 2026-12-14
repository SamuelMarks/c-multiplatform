/**
 * @file ui_execution_context.h
 * @brief Execution context component and cfc_ui_dispatcher_t adapter.
 *
 * Provides an isolated execution context for scheduling and running UI tasks,
 * reactive effects, live Room queries, and async form validators.
 */

#ifndef UI_EXECUTION_CONTEXT_H
#define UI_EXECUTION_CONTEXT_H

/* clang-format off */
#include "cfc/sync.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle representing an isolated execution context.
 */
struct ui_execution_context;

/**
 * @brief Creates a new execution context.
 *
 * @param out_ctx Pointer to receive the new context handle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_create(struct ui_execution_context **out_ctx);

/**
 * @brief Destroys an execution context and frees its resources.
 *
 * @param ctx The context to destroy.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT if ctx is NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_destroy(struct ui_execution_context *ctx);

/**
 * @brief Schedules a task for execution in the context.
 *
 * @param ctx The context to schedule the task on.
 * @param callback The function to execute.
 * @param user_data Opaque pointer passed to the callback.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_schedule(struct ui_execution_context *ctx,
                              ui_error_t (*callback)(void *), void *user_data);

/**
 * @brief Processes scheduled tasks.
 *
 * @param ctx The context to tick.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_tick(struct ui_execution_context *ctx);

/**
 * @brief Sets the current execution context for the calling thread.
 *
 * @param ctx The execution context to set.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_set_current(struct ui_execution_context *ctx);

/**
 * @brief Retrieves the current execution context for the calling thread.
 *
 * @param out_ctx Pointer to receive the current execution context.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_get_current(struct ui_execution_context **out_ctx);

/**
 * @brief Cancels execution or tasks for the context.
 *
 * @param ctx The context to cancel.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_cancel(struct ui_execution_context *ctx);

/**
 * @brief Registers an optional UI dirty-mark callback invoked whenever a task
 * is scheduled onto the execution context (including via cfc_ui_dispatcher_t).
 *
 * @param ctx The execution context.
 * @param on_dirty Optional dirty-mark callback (NULL clears the callback).
 * @param user_data Opaque pointer forwarded to on_dirty.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if ctx is
 * NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_execution_context_set_dirty_callback(struct ui_execution_context *ctx,
                                        ui_error_t (*on_dirty)(void *),
                                        void *user_data);

/**
 * @brief Populates a cfc_ui_dispatcher_t adapter that schedules
 * cfc_dispatch_task_fn callbacks onto this execution context.
 *
 * @param ctx The execution context (must outlive uses of out_dispatcher).
 * @param out_dispatcher Pointer to receive the populated cfc_ui_dispatcher_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_execution_context_as_cfc_dispatcher(
    struct ui_execution_context *ctx, cfc_ui_dispatcher_t *out_dispatcher);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_EXECUTION_CONTEXT_H */
