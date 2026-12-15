/**
 * @file ui_tick_engine.c
 * @brief Implementation of the single-threaded tick engine and
 * cfc_ui_dispatcher_t adapter.
 */

/* clang-format off */
#include "../include/ui_tick_engine.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_task_node
 * @brief Internal representation of a queued UI or c-frontend-core task for the
 * tick engine.
 */
struct ui_task_node {
  ui_error_t (*callback)(
      void *); /**< Native UI task callback (NULL if cfc_callback is set). */
  cfc_dispatch_task_fn cfc_callback; /**< c-frontend-core task callback (NULL
                                        if callback is set). */
  void *user_data;                   /**< Opaque user data for the callback. */
  struct ui_task_node *next;         /**< Next queued task node. */
};

/**
 * @struct ui_tick_engine
 * @brief Internal implementation of the single-threaded tick engine.
 */
struct ui_tick_engine {
  struct ui_task_node *head;      /**< Head of the task queue. */
  struct ui_task_node *tail;      /**< Tail of the task queue. */
  ui_error_t (*on_dirty)(void *); /**< Optional UI frame dirty-mark callback. */
  void *dirty_user_data;          /**< User data forwarded to on_dirty. */
};

/**
 * @brief Enqueues a UI or cfc task node onto the tick engine and fires any
 * registered dirty-mark callback.
 *
 * @param engine Non-NULL tick engine.
 * @param ui_cb Native UI callback (or NULL if cfc_cb is non-NULL).
 * @param cfc_cb cfc dispatch callback (or NULL if ui_cb is non-NULL).
 * @param user_data Opaque user data pointer.
 * @return UI_ERROR_NONE on success, UI_ERROR_OUT_OF_MEMORY on allocation
 * failure, or dirty callback error.
 */
static ui_error_t ui_tick_engine_enqueue(struct ui_tick_engine *engine,
                                         ui_error_t (*ui_cb)(void *),
                                         cfc_dispatch_task_fn cfc_cb,
                                         void *user_data) {
  struct ui_task_node *node = NULL;
  struct ui_task_node *prev_tail = NULL;
  int linked = 0;
  ui_error_t rc = UI_ERROR_NONE;

  node = (struct ui_task_node *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_task_node));
  if (!node) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  node->callback = ui_cb;
  node->cfc_callback = cfc_cb;
  node->user_data = user_data;
  node->next = NULL;

  prev_tail = engine->tail;
  if (prev_tail) {
    prev_tail->next = node;
  } else {
    engine->head = node;
  }
  engine->tail = node;
  linked = 1;

  if (engine->on_dirty) {
    rc = engine->on_dirty(engine->dirty_user_data);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  node = NULL;
  linked = 0;

cleanup:
  if (linked) {
    if (prev_tail) {
      prev_tail->next = node->next;
      if (engine->tail == node) {
        engine->tail = prev_tail;
      }
    } else {
      engine->head = node->next;
      if (engine->tail == node) {
        engine->tail = NULL;
      }
    }
  }
  if (node != NULL) {
    C_MULTIPLATFORM_FREE(node);
  }
  return rc;
}

/**
 * @brief cfc_dispatch_fn callback scheduling a cfc_dispatch_task_fn onto a
 * ui_tick_engine.
 *
 * @param task Non-NULL cfc task callback to schedule.
 * @param task_arg Opaque task argument.
 * @param ui_ctx Pointer to the target struct ui_tick_engine.
 * @return CFC_OK on success, or mapped cfc_error_e on failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_tick_engine_cfc_dispatch_cb(
    cfc_dispatch_task_fn task, void *task_arg, void *ui_ctx) {
  struct ui_tick_engine *engine = (struct ui_tick_engine *)ui_ctx;

  if (!engine || !task) {
    return CFC_ERR_INVAL;
  }
  return ui_error_to_cfc(ui_tick_engine_enqueue(engine, NULL, task, task_arg));
}

/**
 * @brief Creates a new single-threaded tick engine.
 *
 * @param out_engine Pointer to receive the new engine handle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_tick_engine_create(struct ui_tick_engine **out_engine) {
  struct ui_tick_engine *engine = NULL;

  if (!out_engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_engine = NULL;

  engine = (struct ui_tick_engine *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_tick_engine));
  if (!engine) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  engine->head = NULL;
  engine->tail = NULL;
  engine->on_dirty = NULL;
  engine->dirty_user_data = NULL;

  *out_engine = engine;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a tick engine and frees its resources.
 *
 * @param engine The engine to destroy.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT if engine is
 * NULL.
 */
ui_error_t ui_tick_engine_destroy(struct ui_tick_engine *engine) {
  struct ui_task_node *current = NULL;
  struct ui_task_node *next = NULL;

  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  current = engine->head;
  while (current) {
    next = current->next;
    C_MULTIPLATFORM_FREE(current);
    current = next;
  }

  C_MULTIPLATFORM_FREE(engine);
  return UI_ERROR_NONE;
}

/**
 * @brief Schedules a task for execution on the next tick.
 *
 * @param engine The engine to schedule the task on.
 * @param callback The function to execute.
 * @param user_data Opaque pointer passed to the callback.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_tick_engine_schedule(struct ui_tick_engine *engine,
                                   ui_error_t (*callback)(void *),
                                   void *user_data) {
  if (!engine || !callback) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_tick_engine_enqueue(engine, callback, NULL, user_data);
}

/**
 * @brief Processes all scheduled tasks in the queue.
 *
 * @param engine The engine to tick.
 * @return UI_ERROR_NONE on success, or the first task error encountered.
 */
ui_error_t ui_tick_engine_tick(struct ui_tick_engine *engine) {
  struct ui_task_node *current = NULL;
  struct ui_task_node *next = NULL;
  ui_error_t tick_rc = UI_ERROR_NONE;

  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  current = engine->head;
  engine->head = NULL;
  engine->tail = NULL;

  while (current) {
    ui_error_t cb_rc;

    next = current->next;
    if (current->callback) {
      /** @cond */
#define UI_TICK_EXECUTE_CB(c) (c)->callback((c)->user_data)
      /** @endcond */
      cb_rc = UI_TICK_EXECUTE_CB(current);
    } else {
      /** @cond */
#define UI_TICK_EXECUTE_CFC_CB(c)                                              \
  ui_error_map_cfc((c)->cfc_callback((c)->user_data))
      /** @endcond */
      cb_rc = UI_TICK_EXECUTE_CFC_CB(current);
    }

    if (cb_rc != UI_ERROR_NONE && tick_rc == UI_ERROR_NONE) {
      tick_rc = cb_rc;
    }

    C_MULTIPLATFORM_FREE(current);
    current = next;
  }

  return tick_rc;
}

/**
 * @brief Registers an optional UI dirty-mark callback invoked whenever a task
 * is scheduled onto the tick engine.
 *
 * @param engine The tick engine.
 * @param on_dirty Optional dirty-mark callback (NULL clears the callback).
 * @param user_data Opaque pointer forwarded to on_dirty.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if engine is
 * NULL.
 */
ui_error_t ui_tick_engine_set_dirty_callback(struct ui_tick_engine *engine,
                                             ui_error_t (*on_dirty)(void *),
                                             void *user_data) {
  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  engine->on_dirty = on_dirty;
  engine->dirty_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief Populates a cfc_ui_dispatcher_t adapter that schedules
 * cfc_dispatch_task_fn callbacks onto this tick engine.
 *
 * @param engine The tick engine (must outlive uses of out_dispatcher).
 * @param out_dispatcher Pointer to receive the populated cfc_ui_dispatcher_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
ui_error_t
ui_tick_engine_as_cfc_dispatcher(struct ui_tick_engine *engine,
                                 cfc_ui_dispatcher_t *out_dispatcher) {
  if (!engine || !out_dispatcher) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_dispatcher->dispatch_fn = ui_tick_engine_cfc_dispatch_cb;
  out_dispatcher->ui_ctx = (void *)engine;
  return UI_ERROR_NONE;
}
