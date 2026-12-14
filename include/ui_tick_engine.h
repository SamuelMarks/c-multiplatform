/**
 * @file ui_tick_engine.h
 * @brief Defines the single-threaded tick engine for task scheduling and its
 * cfc_ui_dispatcher_t adapter.
 */

#ifndef UI_TICK_ENGINE_H
#define UI_TICK_ENGINE_H

/* clang-format off */
#include "cfc/sync.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle representing a single-threaded tick engine.
 */
struct ui_tick_engine;

/**
 * @brief Creates a new single-threaded tick engine.
 *
 * @param out_engine Pointer to receive the new engine handle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_tick_engine_create(struct ui_tick_engine **out_engine);

/**
 * @brief Destroys a tick engine and frees its resources.
 *
 * @param engine The engine to destroy.
 * @return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT if engine is
 * NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_tick_engine_destroy(struct ui_tick_engine *engine);

/**
 * @brief Schedules a task for execution on the next tick.
 *
 * @param engine The engine to schedule the task on.
 * @param callback The function to execute.
 * @param user_data Opaque pointer passed to the callback.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_tick_engine_schedule(struct ui_tick_engine *engine,
                        ui_error_t (*callback)(void *), void *user_data);

/**
 * @brief Processes all scheduled tasks in the queue.
 *
 * @param engine The engine to tick.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_tick_engine_tick(struct ui_tick_engine *engine);

/**
 * @brief Registers an optional UI dirty-mark callback invoked whenever a task
 * is scheduled onto the tick engine (including via cfc_ui_dispatcher_t).
 *
 * @param engine The tick engine.
 * @param on_dirty Optional dirty-mark callback (NULL clears the callback).
 * @param user_data Opaque pointer forwarded to on_dirty.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if engine is
 * NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_tick_engine_set_dirty_callback(
    struct ui_tick_engine *engine, ui_error_t (*on_dirty)(void *),
    void *user_data);

/**
 * @brief Populates a cfc_ui_dispatcher_t adapter that schedules
 * cfc_dispatch_task_fn callbacks onto this tick engine.
 *
 * @param engine The tick engine (must outlive uses of out_dispatcher).
 * @param out_dispatcher Pointer to receive the populated cfc_ui_dispatcher_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_tick_engine_as_cfc_dispatcher(
    struct ui_tick_engine *engine, cfc_ui_dispatcher_t *out_dispatcher);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_TICK_ENGINE_H */
