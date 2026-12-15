/**
 * @file ui_asset_streamer.c
 * @brief Implementation of asynchronous asset streaming and loading.
 */

/* clang-format off */
#include "../include/ui_asset_streamer.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#endif
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_asset_streamer_mock_fail = 0;
extern int g_malloc_fail_countdown;

/**
 * @brief mock_promise_resolve.
 * @param promise Parameter promise.
 * @param value Parameter value.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t mock_promise_resolve(struct ui_promise *promise,
                                       void *value) {
  if (g_asset_streamer_mock_fail == 1 || g_asset_streamer_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_promise_resolve)(promise, value);
}
#undef ui_promise_resolve
/** @cond */
#define ui_promise_resolve mock_promise_resolve
/** @endcond */

/**
 * @brief Mock wrapper for ui_promise_reject.
 * @param promise Promise to reject.
 * @param error Rejection error code.
 * @return UI_ERROR_NONE on success, or injected error.
 */
static ui_error_t mock_promise_reject(struct ui_promise *promise,
                                      ui_error_t error) {
  if (g_asset_streamer_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_promise_reject)(promise, error);
}
#undef ui_promise_reject
/** @cond */
#define ui_promise_reject mock_promise_reject
/** @endcond */

/**
 * @brief Mock wrapper for ui_promise_destroy.
 * @param promise Promise to destroy.
 * @return UI_ERROR_NONE on success, or injected error after teardown.
 */
static ui_error_t mock_promise_destroy(struct ui_promise *promise) {
  if (g_asset_streamer_mock_fail == 3) {
    return ui_error_coalesce_destroy(UI_ERROR_UNKNOWN,
                                     (ui_promise_destroy)(promise));
  }
  return (ui_promise_destroy)(promise);
}
#undef ui_promise_destroy
/** @cond */
#define ui_promise_destroy mock_promise_destroy
/** @endcond */

/**
 * @brief Mock wrapper for ui_thread_pool_schedule.
 * @param pool Thread pool.
 * @param task Task callback.
 * @param user_data Task context.
 * @return UI_ERROR_NONE on success, or injected error.
 */
static ui_error_t mock_thread_pool_schedule(struct ui_thread_pool *pool,
                                            ui_error_t (*task)(void *),
                                            void *user_data) {
  if (g_asset_streamer_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_thread_pool_schedule)(pool, task, user_data);
}
#undef ui_thread_pool_schedule
/** @cond */
#define ui_thread_pool_schedule mock_thread_pool_schedule
/** @endcond */

/**
 * @brief Mock wrapper for ui_promise_get_state.
 * @param promise Promise to inspect.
 * @param out_state Output state pointer.
 * @return UI_ERROR_NONE on success, or injected error.
 */
static ui_error_t mock_promise_get_state(struct ui_promise *promise,
                                         enum ui_promise_state *out_state) {
  if (g_asset_streamer_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_promise_get_state)(promise, out_state);
}
#undef ui_promise_get_state
/** @cond */
#define ui_promise_get_state mock_promise_get_state
/** @endcond */
#endif

#ifdef UI_TEST_MOCK_ALLOC
extern int g_mock_io_fail;
/** @cond */
#define UI_FSEEK(f, o, w)                                                      \
  (((w) == SEEK_END && g_mock_io_fail == 1) ||                                 \
           ((w) == SEEK_SET && g_mock_io_fail == 4)                            \
       ? -1                                                                    \
       : fseek(f, o, w))
/** @endcond */
#define UI_FTELL(f)                                                            \
  (g_mock_io_fail == 2                                                         \
       ? -1                                                                    \
       : (g_mock_io_fail == 5 ? (long)(256 * 1024 * 1024) + 1L : ftell(f)))
/** @cond */
#define UI_FREAD(p, s, n, f) (g_mock_io_fail == 3 ? 0 : fread(p, s, n, f))
/** @endcond */
#else
/** @cond */
#define UI_FSEEK(f, o, w) fseek(f, o, w)
/** @endcond */
/** @cond */
#define UI_FTELL(f) ftell(f)
/** @endcond */
/** @cond */
#define UI_FREAD(p, s, n, f) fread(p, s, n, f)
/** @endcond */
#endif

#if defined(__EMSCRIPTEN__)
extern int fetch_asset_js(const char *url_cstr, int task_ptr);
#endif

/**
 * @struct ui_asset_streamer
 * @struct ui_asset_streamer
 * @brief Internal representation of an asset streamer.
 */
struct ui_asset_streamer {
  struct ui_thread_pool *pool;      /**< Thread pool used for async loading */
  struct ui_execution_context *ctx; /**< Context to resolve promises on */
};

/**
 * @struct ui_asset_task
 * @struct ui_asset_task
 * @brief Internal task for loading an asset asynchronously.
 */
struct ui_asset_task {
  struct ui_asset_streamer *streamer; /**< The parent streamer */
  char *url;                          /**< URL or path being loaded */
  enum ui_asset_type type;            /**< Expected type of the asset */
  struct ui_promise *promise; /**< Promise to resolve/reject upon completion */
  struct ui_asset *asset;     /**< The constructed asset if successful */
  ui_error_t error;           /**< The resulting error code, if any */
};

/**
 * @brief ui_asset_streamer_create.
 * @param pool Parameter pool.
 * @param ctx Parameter ctx.
 * @param out_streamer Parameter out_streamer.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_asset_streamer_create(struct ui_thread_pool *pool,
                                    struct ui_execution_context *ctx,
                                    struct ui_asset_streamer **out_streamer) {
  struct ui_asset_streamer *streamer = NULL;

  if (!pool || !ctx || !out_streamer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  streamer = (struct ui_asset_streamer *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_asset_streamer));
  if (!streamer) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  streamer->pool = pool;
  streamer->ctx = ctx;
  *out_streamer = streamer;

  return UI_ERROR_NONE;
}

/**
 * @brief ui_asset_streamer_destroy.
 * @param streamer Parameter streamer.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_asset_streamer_destroy(struct ui_asset_streamer *streamer) {
  if (!streamer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(streamer);
  return UI_ERROR_NONE;
}

/**
 * @brief ui_asset_destroy.
 * @param asset Parameter asset.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_asset_destroy(struct ui_asset *asset) {
  if (asset) {
    C_MULTIPLATFORM_FREE(asset->url);
    C_MULTIPLATFORM_FREE(asset->data);
    C_MULTIPLATFORM_FREE(asset);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys an asset only if its target promise was not fulfilled.
 * @param promise Target promise to inspect.
 * @param asset Asset to destroy when unsettled.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t unsettled_asset_destroy(struct ui_promise *promise,
                                          struct ui_asset *asset) {
  enum ui_promise_state pstate = UI_PROMISE_PENDING;
  ui_error_t rc;
  if (!asset) {
    return UI_ERROR_NONE;
  }
  if (promise) {
    rc = ui_promise_get_state(promise, &pstate);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, ui_asset_destroy(asset));
    }
    if (pstate == UI_PROMISE_FULFILLED) {
      return UI_ERROR_NONE;
    }
  }
  return ui_asset_destroy(asset);
}

/**
 * @brief asset_task_complete.
 * @param user_data Parameter user_data.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t asset_task_complete(void *user_data) {
  struct ui_asset_task *task = (struct ui_asset_task *)user_data;
  ui_error_t rc = UI_ERROR_NONE;

  if (task->error == UI_ERROR_NONE) {
    rc = ui_promise_resolve(task->promise, task->asset);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    task->asset = NULL;
  } else {
    rc = ui_promise_reject(task->promise, task->error);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

cleanup:
  rc = ui_error_coalesce_destroy(
      rc, unsettled_asset_destroy(task->promise, task->asset));
  task->asset = NULL;
  C_MULTIPLATFORM_FREE(task->url);
  C_MULTIPLATFORM_FREE(task);
  return rc;
}

/**
 * @brief asset_task_execute.
 * @param user_data Parameter user_data.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t asset_task_execute(void *user_data) {
  struct ui_asset_task *task = (struct ui_asset_task *)user_data;
  FILE *f = NULL;
  long size;
  size_t read_bytes;
  ui_error_t sched_rc;

#if defined(_MSC_VER)
  if (fopen_s(&f, task->url, "rb") != 0) {
    f = NULL;
  }
#else
  f = fopen(task->url, "rb");
#endif

  if (!f) {
    task->error = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  if (UI_FSEEK(f, 0, SEEK_END) != 0) {
    task->error = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  size = UI_FTELL(f);
  if (size <= 0 ||
      size >
          256 * 1024 *
              1024) { /* Cap at 256MB to prevent fishy malloc on directories */
    task->error = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  if (UI_FSEEK(f, 0, SEEK_SET) != 0) {
    task->error = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  task->asset =
      (struct ui_asset *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_asset));
  if (!task->asset) {
    task->error = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(task->asset, 0, sizeof(struct ui_asset));

  task->asset->type = task->type;
  task->asset->size = (ui_uint32)size;
  task->asset->data = C_MULTIPLATFORM_MALLOC(
      (size_t)size + 1); /* +1 for null terminator safety */
  if (!task->asset->data) {
    task->error = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  read_bytes = UI_FREAD(task->asset->data, 1, (size_t)size, f);
  if (read_bytes != (size_t)size) {
    task->error = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  /* Null terminate for text compatibility */
  ((char *)task->asset->data)[size] = '\0';

  task->asset->url = C_MULTIPLATFORM_STRDUP(task->url);
  if (!task->asset->url) {
    task->error = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

cleanup:
  if (f) {
    fclose(f);
  }

  if (task->error != UI_ERROR_NONE && task->asset) {
    task->error =
        ui_error_coalesce_destroy(task->error, ui_asset_destroy(task->asset));
    task->asset = NULL;
  }

  sched_rc = ui_execution_context_schedule(task->streamer->ctx,
                                           asset_task_complete, task);
  if (sched_rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(task->url);
    if (task->asset) {
      ui_asset_destroy(task->asset);
    }
    C_MULTIPLATFORM_FREE(task);
    return sched_rc;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief ui_asset_streamer_request.
 * @param streamer Parameter streamer.
 * @param url Parameter url.
 * @param type Parameter type.
 * @param out_promise Parameter out_promise.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_asset_streamer_request(struct ui_asset_streamer *streamer,
                                     const char *url, enum ui_asset_type type,
                                     struct ui_promise **out_promise) {
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_asset_task *task = NULL;
  struct ui_promise *promise = NULL;

  if (!streamer || !url || !out_promise) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_promise_create(&promise);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  task = (struct ui_asset_task *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_asset_task));
  if (task) {
    memset(task, 0, sizeof(struct ui_asset_task));
  }
  if (!task) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  task->streamer = streamer;
  task->type = type;
  task->promise = promise;
  task->asset = NULL;
  task->error = UI_ERROR_NONE;

  task->url = C_MULTIPLATFORM_STRDUP(url);
  if (!task->url) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  rc = ui_thread_pool_schedule(streamer->pool, asset_task_execute, task);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_promise = promise;
  task = NULL;
  promise = NULL;

cleanup:
  if (rc != UI_ERROR_NONE) {
    if (promise) {
      rc = ui_error_coalesce_destroy(rc, ui_promise_destroy(promise));
    }
    if (task) {
      if (task->url) {
        C_MULTIPLATFORM_FREE(task->url);
      }
      C_MULTIPLATFORM_FREE(task);
    }
  }
  return rc;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief run_asset_streamer_coverage.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t run_asset_streamer_coverage(void);
ui_error_t run_asset_streamer_coverage(void) { return UI_ERROR_NONE; }
#endif
