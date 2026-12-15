/**
 * @file ui_execution_context.c
 * @brief Implementation of UI execution context and cfc_ui_dispatcher_t bridge.
 */

/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "../include/ui_execution_context.h"
#include "../include/ui_types.h"
#include "ui_internal_mem.h"
/* clang-format on */

/** @brief Inline FIFO capacity of queued tasks per execution context. */
#define UI_EXEC_CTX_MAX_TASKS ((size_t)64)

/**
 * @brief Thread-local pointer to the current execution context.
 */
static UI_THREAD_LOCAL struct ui_execution_context *g_current_context = NULL;

/**
 * @struct ui_exec_task_slot
 * @brief Represents a single queued UI or c-frontend-core task in an execution
 * context.
 */
struct ui_exec_task_slot {
  ui_error_t (*ui_callback)(
      void *); /**< Native UI task callback (NULL when cfc_callback is set). */
  cfc_dispatch_task_fn cfc_callback; /**< c-frontend-core task callback (NULL
                                        when ui_callback is set). */
  void *user_data;                   /**< Opaque user argument for callback. */
};

/**
 * @struct ui_execution_context
 * @brief Manages the execution context of UI and c-frontend-core tasks.
 */
struct ui_execution_context {
  struct ui_exec_task_slot
      tasks[UI_EXEC_CTX_MAX_TASKS]; /**< Inline FIFO task ring buffer. */
  size_t head;                      /**< Read index of oldest queued task. */
  size_t count;                     /**< Number of currently queued tasks. */
  ui_error_t (*on_dirty)(void *);   /**< Optional UI frame dirty-mark hook. */
  void *dirty_user_data;            /**< User data passed to on_dirty. */
};

/**
 * @brief Enqueues a UI or cfc task slot into the execution context ring buffer
 * and invokes any registered dirty-mark callback.
 *
 * @param ctx Non-NULL execution context.
 * @param ui_cb Native UI callback (or NULL if cfc_cb is non-NULL).
 * @param cfc_cb cfc dispatch callback (or NULL if ui_cb is non-NULL).
 * @param user_data Opaque callback argument.
 * @return UI_ERROR_NONE on success, UI_ERROR_QUEUE_FULL if full, or dirty
 * callback error.
 */
static ui_error_t ui_exec_ctx_enqueue(struct ui_execution_context *ctx,
                                      ui_error_t (*ui_cb)(void *),
                                      cfc_dispatch_task_fn cfc_cb,
                                      void *user_data) {
  size_t tail_idx = 0;
  int pushed = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (ctx->count >= UI_EXEC_CTX_MAX_TASKS) {
    return UI_ERROR_QUEUE_FULL;
  }

  tail_idx = (ctx->head + ctx->count) % UI_EXEC_CTX_MAX_TASKS;
  ctx->tasks[tail_idx].ui_callback = ui_cb;
  ctx->tasks[tail_idx].cfc_callback = cfc_cb;
  ctx->tasks[tail_idx].user_data = user_data;
  ctx->count += 1;
  pushed = 1;

  if (ctx->on_dirty) {
    rc = ctx->on_dirty(ctx->dirty_user_data);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  pushed = 0;

cleanup:
  if (pushed) {
    ctx->tasks[tail_idx].ui_callback = NULL;
    ctx->tasks[tail_idx].cfc_callback = NULL;
    ctx->tasks[tail_idx].user_data = NULL;
    ctx->count -= 1;
  }
  return rc;
}

/**
 * @brief cfc_dispatch_fn callback scheduling a cfc_dispatch_task_fn onto a
 * ui_execution_context.
 *
 * @param task Non-NULL cfc task callback to schedule.
 * @param task_arg Opaque task argument.
 * @param ui_ctx Pointer to the target struct ui_execution_context.
 * @return CFC_OK on success, or mapped cfc_error_e on failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_exec_ctx_cfc_dispatch_cb(
    cfc_dispatch_task_fn task, void *task_arg, void *ui_ctx) {
  struct ui_execution_context *ctx = (struct ui_execution_context *)ui_ctx;

  if (!ctx || !task) {
    return CFC_ERR_INVAL;
  }
  return ui_error_to_cfc(ui_exec_ctx_enqueue(ctx, NULL, task, task_arg));
}

/**
 * @brief Creates a new execution context.
 * @param[out] out_ctx Pointer to store the created context.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_execution_context_create(struct ui_execution_context **out_ctx) {
  struct ui_execution_context *ctx = NULL;

  if (!out_ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_ctx = NULL;

  ctx = (struct ui_execution_context *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_execution_context));
  if (!ctx) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(ctx, 0, sizeof(struct ui_execution_context));
  *out_ctx = ctx;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys an execution context.
 * @param[in,out] ctx The context to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_execution_context_destroy(struct ui_execution_context *ctx) {
  if (!ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  C_MULTIPLATFORM_FREE(ctx);
  return UI_ERROR_NONE;
}

/**
 * @brief Schedules a callback in the execution context.
 * @param[in,out] ctx The execution context.
 * @param[in] callback The callback function to schedule.
 * @param[in] user_data User data to pass to the callback.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_execution_context_schedule(struct ui_execution_context *ctx,
                                         ui_error_t (*callback)(void *),
                                         void *user_data) {
  if (!ctx || !callback) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_exec_ctx_enqueue(ctx, callback, NULL, user_data);
}

/**
 * @brief Ticks the execution context, running scheduled tasks queued prior to
 * this tick.
 * @param[in,out] ctx The execution context.
 * @return UI_ERROR_NONE on success, or the first task error encountered.
 */
ui_error_t ui_execution_context_tick(struct ui_execution_context *ctx) {
  ui_error_t tick_rc = UI_ERROR_NONE;
  size_t batch_count;
  size_t i;

  if (!ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  batch_count = ctx->count;
  for (i = 0; i < batch_count; ++i) {
    struct ui_exec_task_slot slot;
    ui_error_t cb_rc;

    slot = ctx->tasks[ctx->head];
    ctx->tasks[ctx->head].ui_callback = NULL;
    ctx->tasks[ctx->head].cfc_callback = NULL;
    ctx->tasks[ctx->head].user_data = NULL;
    ctx->head = (ctx->head + 1) % UI_EXEC_CTX_MAX_TASKS;
    ctx->count -= 1;

    if (slot.ui_callback) {
      /** @cond */
#define UI_EXEC_RUN_UI_CB(s) (s).ui_callback((s).user_data)
      /** @endcond */
      cb_rc = UI_EXEC_RUN_UI_CB(slot);
    } else {
      /** @cond */
#define UI_EXEC_RUN_CFC_CB(s) ui_error_map_cfc((s).cfc_callback((s).user_data))
      /** @endcond */
      cb_rc = UI_EXEC_RUN_CFC_CB(slot);
    }

    if (cb_rc != UI_ERROR_NONE && tick_rc == UI_ERROR_NONE) {
      tick_rc = cb_rc;
    }
  }

  return tick_rc;
}

/**
 * @brief Cancels pending tasks in the execution context.
 * @param[in,out] ctx The execution context.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_execution_context_cancel(struct ui_execution_context *ctx) {
  if (!ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ctx->head = 0;
  ctx->count = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the current execution context for the thread.
 * @param[in,out] ctx The context to set as current.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_execution_context_set_current(struct ui_execution_context *ctx) {
  g_current_context = ctx;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the current execution context for the thread.
 * @param[out] out_ctx Pointer to store the current execution context.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_execution_context_get_current(struct ui_execution_context **out_ctx) {
  if (!out_ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_ctx = NULL;

  *out_ctx = g_current_context;
  return UI_ERROR_NONE;
}

/**
 * @brief Registers an optional UI dirty-mark callback invoked whenever a task
 * is scheduled onto the execution context.
 *
 * @param ctx The execution context.
 * @param on_dirty Optional dirty-mark callback (NULL clears the callback).
 * @param user_data Opaque pointer forwarded to on_dirty.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if ctx is
 * NULL.
 */
ui_error_t
ui_execution_context_set_dirty_callback(struct ui_execution_context *ctx,
                                        ui_error_t (*on_dirty)(void *),
                                        void *user_data) {
  if (!ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ctx->on_dirty = on_dirty;
  ctx->dirty_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief Populates a cfc_ui_dispatcher_t adapter that schedules
 * cfc_dispatch_task_fn callbacks onto this execution context.
 *
 * @param ctx The execution context (must outlive uses of out_dispatcher).
 * @param out_dispatcher Pointer to receive the populated cfc_ui_dispatcher_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
ui_error_t
ui_execution_context_as_cfc_dispatcher(struct ui_execution_context *ctx,
                                       cfc_ui_dispatcher_t *out_dispatcher) {
  if (!ctx || !out_dispatcher) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_dispatcher->dispatch_fn = ui_exec_ctx_cfc_dispatch_cb;
  out_dispatcher->ui_ctx = (void *)ctx;
  return UI_ERROR_NONE;
}
