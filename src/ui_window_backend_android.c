/**
 * @file ui_window_backend_android.c
 * @brief ui_window_backend_android.c implementation.
 */
#ifdef __ANDROID__

/* clang-format off */
#include "../include/ui_window_backend_android.h"
#include "../include/ui_event.h"
#include "ui_internal_mem.h"

#include <android/native_activity.h>
#include <EGL/egl.h>

/**
 * @struct ui_window
 * \brief ui_window
 */
struct ui_window {
    ANativeWindow* native_window; /**< native_window */
    EGLDisplay display; /**< display */
    EGLSurface surface; /**< surface */
    EGLContext context; /**< context */
    int width; /**< width */
    int height; /**< height */
    int is_closing; /**< is_closing */
    float scale_factor; /**< scale_factor */
    ui_error_t (*on_dpi_change_callback)(void*, float, float); /**< on_dpi_change_callback */
    void* on_dpi_change_user_data; /**< on_dpi_change_user_data */
};

/**
 * @brief android_create_window.
 * @param backend Parameter backend.
 * @param title Parameter title.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param out_window Parameter out_window.
 * @return Return value.
 */
static ui_error_t android_create_window(struct ui_window_backend* backend, const char* title, int width, int height, struct ui_window** out_window) {
    if (!backend || !title || !out_window) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    *out_window = NULL;
    return UI_ERROR_UNKNOWN; /* Stubbed native setup until hooked to Android lifecycle */
}

/**
 * @brief android_destroy_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t android_destroy_window(struct ui_window_backend* backend, struct ui_window* window) {
    if (!backend || !window) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    if (window->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(window->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (window->surface != EGL_NO_SURFACE) {
            eglDestroySurface(window->display, window->surface);
        }
        if (window->context != EGL_NO_CONTEXT) {
            eglDestroyContext(window->display, window->context);
        }
        eglTerminate(window->display);
    }
    if (window->native_window) {
        ANativeWindow_release(window->native_window);
    }
    C_MULTIPLATFORM_FREE(window);
    return UI_ERROR_NONE;
}

/**
 * @brief android_show_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t android_show_window(struct ui_window_backend* backend, struct ui_window* window) {
    if (!backend || !window) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    return UI_ERROR_NONE;
}

/**
 * @brief android_hide_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t android_hide_window(struct ui_window_backend* backend, struct ui_window* window) {
    if (!backend || !window) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    return UI_ERROR_NONE;
}

/**
 * @brief android_poll_events.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_event Parameter out_event.
 * @param out_has_event Parameter out_has_event.
 * @return Return value.
 */
static ui_error_t android_poll_events(struct ui_window_backend* backend, struct ui_window* window, struct ui_event* out_event, int* out_has_event) {
    if (!backend || !window || !out_event || !out_has_event) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    *out_has_event = 0;
    out_event->type = UI_EVENT_NONE;
    return UI_ERROR_NONE;
}

/**
 * @brief android_swap_buffers.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t android_swap_buffers(struct ui_window_backend* backend, struct ui_window* window) {
    if (!backend || !window) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    return UI_ERROR_NONE;
}

/**
 * @brief android_get_scale_factor.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_scale_factor Parameter out_scale_factor.
 * @return Return value.
 */
static ui_error_t android_get_scale_factor(struct ui_window_backend* backend, struct ui_window* window, float* out_scale_factor) {
    float scale = 2.0f;
    if (!backend || !window || !out_scale_factor) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    if (window->scale_factor > 0.0f) {
        scale = window->scale_factor;
    }
    *out_scale_factor = scale;
    return UI_ERROR_NONE;
}

/**
 * @brief android_get_framebuffer_size.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_fb_width Parameter out_fb_width.
 * @param out_fb_height Parameter out_fb_height.
 * @return Return value.
 */
static ui_error_t android_get_framebuffer_size(struct ui_window_backend* backend, struct ui_window* window, int* out_fb_width, int* out_fb_height) {
    float scale = 2.0f;
    ui_error_t rc;

    if (!backend || !window || !out_fb_width || !out_fb_height) {
        return UI_ERROR_INVALID_ARGUMENT;
    }

    rc = android_get_scale_factor(backend, window, &scale);
    if (rc != UI_ERROR_NONE) {
        return rc;
    }

    *out_fb_width = (int)((float)window->width * scale);
    *out_fb_height = (int)((float)window->height * scale);
    return UI_ERROR_NONE;
}

/**
 * @brief android_set_on_dpi_change_callback.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t android_set_on_dpi_change_callback(
    struct ui_window_backend* backend, struct ui_window* window,
    ui_error_t (*callback)(void*, float, float), void* user_data) {
    if (!backend || !window) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    window->on_dpi_change_callback = callback;
    window->on_dpi_change_user_data = user_data;
    return UI_ERROR_NONE;
}

/**
 * @brief ui_window_backend_android_create.
 * @param out_backend Parameter out_backend.
 * @return Return value.
 */
ui_error_t ui_window_backend_android_create(struct ui_window_backend** out_backend) {
    struct ui_window_backend* backend;

    if (!out_backend) {
        return UI_ERROR_INVALID_ARGUMENT;
    }

    backend = (struct ui_window_backend*)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_window_backend));
    if (!backend) {
        return UI_ERROR_OUT_OF_MEMORY;
    }

    backend->create_window = android_create_window;
    backend->destroy_window = android_destroy_window;
    backend->show_window = android_show_window;
    backend->hide_window = android_hide_window;
    backend->poll_events = android_poll_events;
    backend->swap_buffers = android_swap_buffers;
    backend->push_deep_link = NULL;
    backend->get_os_handle = NULL;
    backend->set_on_resize_callback = NULL;
    backend->get_scale_factor = android_get_scale_factor;
    backend->get_framebuffer_size = android_get_framebuffer_size;
    backend->set_on_dpi_change_callback = android_set_on_dpi_change_callback;
    backend->user_data = NULL;

    *out_backend = backend;
    return UI_ERROR_NONE;
}

/**
 * @brief ui_window_backend_android_destroy.
 * @param backend Parameter backend.
 * @return Return value.
 */
ui_error_t ui_window_backend_android_destroy(struct ui_window_backend* backend) {
    if (!backend) {
        return UI_ERROR_INVALID_ARGUMENT;
    }
    C_MULTIPLATFORM_FREE(backend);
    return UI_ERROR_NONE;
}

#else
/* Non-Android Platform Stub */
#include "../include/ui_window_backend_android.h"
#include <stddef.h>
/* clang-format on */

/**
 * @brief ui_window_backend_android_create.
 * @param out_backend Parameter out_backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_android_create(struct ui_window_backend **out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_backend = NULL;
  return UI_ERROR_UNKNOWN;
}

/* \brief ui_error
 */
/** @brief ui_window_backend_android_destroy function. */
ui_error_t
ui_window_backend_android_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_UNKNOWN;
}
#endif
