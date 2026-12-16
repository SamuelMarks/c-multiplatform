/**
 * @file ui_renderer.c
 * @brief ui_renderer.c implementation.
 */
/* clang-format off */
#include "../include/ui_renderer.h"
#include "../include/ui_error.h"
#include "ui_internal_mem.h"
/* clang-format on */

/* Forward declare the Native and GLES backends.
   These will be implemented in subsequent steps. */

/* Native renderer initialization. Returns non-zero (error) if
 * unsupported/fails. */
ui_error_t ui_renderer_native_init(struct ui_renderer *renderer);

#if !defined(_WIN32) &&                                                        \
    !(defined(__APPLE__) && (defined(__clang__) || defined(__BLOCKS__)))
/* Stub for platforms without native backends. */
/** @brief ui_renderer_native_init function. */
ui_error_t ui_renderer_native_init(struct ui_renderer *renderer) {
  if (!renderer)
    return UI_ERROR_INVALID_ARGUMENT;
  return UI_ERROR_UNSUPPORTED;
}
#endif

/* GLES fallback initialization. */
ui_error_t ui_renderer_gles_fallback_init(struct ui_renderer *renderer);

#ifdef UI_TEST_MOCK_ALLOC
extern int g_native_init_fail;
extern int g_gles_init_fail;
#endif

/**
 * @brief Probes native renderer backend initialization.
 * @param[in,out] renderer Renderer instance to initialize.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t probe_native_renderer(struct ui_renderer *renderer) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_native_init_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  return ui_renderer_native_init(renderer);
}

/**
 * @brief Probes GLES fallback renderer backend initialization.
 * @param[in,out] renderer Renderer instance to initialize.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t probe_gles_fallback_renderer(struct ui_renderer *renderer) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_gles_init_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  return ui_renderer_gles_fallback_init(renderer);
}

/*
 * @brief ui_renderer_create.
 * @param out_renderer Parameter out_renderer.
 * @return Return value.
 */
ui_error_t ui_renderer_create(struct ui_renderer **out_renderer) {
  struct ui_renderer *renderer;
  ui_error_t init_rc;
  ui_error_t fb_rc;

  if (!out_renderer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  renderer =
      (struct ui_renderer *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_renderer));
  if (!renderer) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  renderer->vtable = NULL;
  renderer->ctx = NULL;

  /* 1. Runtime Probing: Attempt to initialize Native backend first */
  init_rc = probe_native_renderer(renderer);
  if (init_rc != UI_ERROR_NONE) {
    /* 2. Seamless fallback to GLES 2.0 */
    fb_rc = probe_gles_fallback_renderer(renderer);
    if (fb_rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(renderer);
      return fb_rc;
    }
    goto done_init;
  }

done_init:
  *out_renderer = renderer;
  return (init_rc == UI_ERROR_NONE) ? init_rc : UI_ERROR_NONE;
}

/*
 * @brief ui_renderer_destroy.
 * @param renderer Parameter renderer.
 * @return Return value.
 */
ui_error_t ui_renderer_destroy(struct ui_renderer *renderer) {
  if (!renderer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (renderer->vtable && renderer->vtable->destroy) {
    ui_error_t destroy_rc = renderer->vtable->destroy(renderer->ctx);
    if (destroy_rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(renderer);
      return destroy_rc;
    }
  }

  C_MULTIPLATFORM_FREE(renderer);
  return UI_ERROR_NONE;
}
