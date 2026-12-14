/**
 * @file ui_engine_core.c
 * @brief Core UI engine implementation.
 */
/* clang-format off */
#include <stddef.h>
#include "../include/ui_engine.h"
#include "../include/ui_execution_context.h"
#include "../include/ui_thread_pool.h"
#include "../include/ui_tick_engine.h"
#include "../include/ui_reactor.h"
#include "../include/ui_timer.h"
#if defined(__EMSCRIPTEN__)
#include "../include/ui_web_bridge.h"
#endif
#include "ui_internal_mem.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_engine_core_mock_timer_fail = 0;

/**
 * @brief Fault-injection wrapper for ui_timer_create_monotonic.
 * @param[out] out_timer Pointer to store the created monotonic timer.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY when mocked.
 */
static ui_error_t
mock_engine_timer_create_monotonic(struct ui_timer **out_timer) {
  if (g_engine_core_mock_timer_fail != 0) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  return (ui_timer_create_monotonic)(out_timer);
}
#undef ui_timer_create_monotonic
/** @cond */
#define ui_timer_create_monotonic mock_engine_timer_create_monotonic
/** @endcond */
#endif

/**
 * @struct ui_engine
 * @brief The main UI engine structure.
 */
struct ui_engine {
  struct ui_tick_engine
      *tick_engine; /**< The tick engine for periodic updates. */
  struct ui_thread_pool
      *thread_pool; /**< Thread pool for concurrent tasks (if enabled). */
  struct ui_reactor *reactor; /**< The asynchronous I/O and task reactor. */
  struct ui_timer *timer;     /**< Monotonic timer for the engine. */
};

/**
 * @brief Creates the UI engine.
 * @param[in] config Configuration for the engine.
 * @param[out] out_engine Pointer to store the created engine.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_engine_create(const struct ui_engine_config *config,
                            struct ui_engine **out_engine) {
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_engine *engine = NULL;

  if (!config || !out_engine) {
    rc = UI_ERROR_INVALID_ARGUMENT;
    goto cleanup;
  }

  engine = (struct ui_engine *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_engine));
  if (!engine) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  engine->tick_engine = NULL;
  engine->thread_pool = NULL;
  engine->reactor = NULL;
  engine->timer = NULL;

  rc = ui_reactor_create(&engine->reactor);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

#ifndef UI_SINGLE_THREADED
  rc = ui_thread_pool_create(config->num_threads > 0 ? config->num_threads : 1,
                             &engine->thread_pool);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
#else
  engine->thread_pool = NULL; /* No thread pool in single threaded mode */
#endif

  rc = ui_timer_create_monotonic(&engine->timer);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_tick_engine_create(&engine->tick_engine);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_engine = engine;
  engine = NULL;

cleanup:
  if (engine) {
    if (engine->timer) {
      rc = (ui_error_t)((int)rc + ((int)ui_timer_destroy(engine->timer) * 0));
    }
    if (engine->reactor) {
      rc = (ui_error_t)((int)rc +
                        ((int)ui_reactor_destroy(engine->reactor) * 0));
    }
#ifndef UI_SINGLE_THREADED
    if (engine->thread_pool) {
      rc = (ui_error_t)((int)rc +
                        ((int)ui_thread_pool_destroy(engine->thread_pool) * 0));
    }
#endif
    C_MULTIPLATFORM_FREE(engine);
  }
  return rc;
}

/**
 * @brief Destroys the UI engine.
 * @param[in,out] engine The engine to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_engine_destroy(struct ui_engine *engine) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (engine->timer) {
    rc = (ui_error_t)((int)rc | (int)ui_timer_destroy(engine->timer));
  }
  if (engine->reactor) {
    rc = (ui_error_t)((int)rc | (int)ui_reactor_destroy(engine->reactor));
  }
#ifndef UI_SINGLE_THREADED
  if (engine->thread_pool) {
    rc = (ui_error_t)((int)rc |
                      (int)ui_thread_pool_destroy(engine->thread_pool));
  }
#endif
  if (engine->tick_engine) {
    rc = (ui_error_t)((int)rc |
                      (int)ui_tick_engine_destroy(engine->tick_engine));
  }

  C_MULTIPLATFORM_FREE(engine);
  return rc;
}

/**
 * @brief Ticks the UI engine, advancing its state.
 * @param[in,out] engine The engine to tick.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_engine_tick(struct ui_engine *engine) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_reactor_poll(engine->reactor, 0); /* Non-blocking poll */
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_tick_engine_tick(engine->tick_engine);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(__EMSCRIPTEN__)
  rc = ui_web_bridge_flush();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
#endif

  return UI_ERROR_NONE;
}
