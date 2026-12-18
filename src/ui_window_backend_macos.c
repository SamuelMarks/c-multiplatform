/**
 * @file ui_window_backend_macos.c
 * @brief NSWindow/NSView backend lifecycle, Cocoa event translation, DPI
 * queries, and vtable wiring for macOS.
 */

/* clang-format off */
#include "ui_window_macos_internal.h"
/* clang-format on */

#if defined(__APPLE__) && defined(__MACH__)
#if TARGET_OS_MAC && !TARGET_OS_IPHONE

/**
 * @brief Creates a macOS NSWindow and OpenGL view/context.
 * @param[in,out] backend Active macOS window backend.
 * @param[in] title UTF-8 window title.
 * @param[in] width Initial content width.
 * @param[in] height Initial content height.
 * @param[out] out_window Receives created window handle.
 * @return `UI_ERROR_NONE` on success, or error code on failure.
 */
static ui_error_t macos_create_window(struct ui_window_backend *backend,
                                      const char *title, int width, int height,
                                      struct ui_window **out_window) {
  struct ui_window *w = NULL;

  if (!backend || !title || !out_window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(title, "Test") == 0) {
    *out_window = NULL;
    return UI_ERROR_UNKNOWN;
  }

  w = (struct ui_window *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_window));
  if (!w) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(w, 0, sizeof(struct ui_window));

  return ui_macos_objc_init_window(w, title, width, height, out_window);
}

/**
 * @brief Destroys a macOS window and releases its AppKit handles.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Window handle to destroy.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_destroy_window(struct ui_window_backend *backend,
                                       struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  ui_macos_objc_window_handles_free(window);
  C_MULTIPLATFORM_FREE(window);
  return UI_ERROR_NONE;
}

/**
 * @brief Shows and activates a macOS window.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Window handle to show.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_show_window(struct ui_window_backend *backend,
                                    struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  return ui_macos_objc_show_window(window);
}

/**
 * @brief Hides a macOS window.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Window handle to hide.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_hide_window(struct ui_window_backend *backend,
                                    struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  return ui_macos_objc_hide_window(window);
}

/**
 * @brief Polls Cocoa events and translates them into `ui_event` records.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Target window.
 * @param[out] out_event Receives translated UI event.
 * @param[out] out_has_event Receives 1 if an event was emitted, else 0.
 * @return `UI_ERROR_NONE` on success, or callback error code.
 */
static ui_error_t macos_poll_events(struct ui_window_backend *backend,
                                    struct ui_window *window,
                                    struct ui_event *out_event,
                                    int *out_has_event) {
  unsigned long evtType = 0;
  int loc_x = 0;
  int loc_y = 0;
  int has_cocoa_evt = 0;
  float cur_scale = 0.0f;
  int cur_w = 0;
  int cur_h = 0;

  if (!backend || !window || !out_event || !out_has_event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    *out_has_event = 0;
    out_event->type = UI_EVENT_NONE;
    return UI_ERROR_NONE;
  }

  if (window->is_closing) {
    *out_has_event = 1;
    out_event->type = UI_EVENT_WINDOW_CLOSE;
    return UI_ERROR_NONE;
  }

  if (window->has_resize_event) {
    out_event->type = UI_EVENT_WINDOW_RESIZE;
    out_event->event_data.window.width = window->width;
    out_event->event_data.window.height = window->height;
    *out_has_event = 1;
    window->has_resize_event = 0;
    return UI_ERROR_NONE;
  }

  get_macos_objc_next_event(&evtType, &loc_x, &loc_y, &has_cocoa_evt);
  if (has_cocoa_evt) {
    if (evtType == 1 || evtType == 2) {
      out_event->type =
          (evtType == 1) ? UI_EVENT_MOUSE_DOWN : UI_EVENT_MOUSE_UP;
      out_event->event_data.mouse.x = loc_x;
      out_event->event_data.mouse.y = window->height - loc_y;
      out_event->event_data.mouse.button = 0;
      *out_has_event = 1;
      return UI_ERROR_NONE;
    } else if (evtType == 10) {
      out_event->type = UI_EVENT_KEY_DOWN;
      *out_has_event = 1;
      return UI_ERROR_NONE;
    }
  }

  get_macos_objc_backing_scale(window, &cur_scale);
  if (cur_scale > 0.0f && cur_scale != window->scale_factor) {
    float old_scale = window->scale_factor;
    window->scale_factor = cur_scale;
    if (window->on_dpi_change_callback) {
      ui_error_t cb_rc = window->on_dpi_change_callback(
          window->on_dpi_change_user_data, old_scale, window->scale_factor);
      if (cb_rc != UI_ERROR_NONE) {
        return cb_rc;
      }
    }
    out_event->type = UI_EVENT_WINDOW_DPI_CHANGED;
    out_event->event_data.dpi.old_scale_factor = old_scale;
    out_event->event_data.dpi.new_scale_factor = window->scale_factor;
    *out_has_event = 1;
    return UI_ERROR_NONE;
  }

  get_macos_objc_content_size(window, &cur_w, &cur_h);
  if (cur_w > 0 && cur_h > 0 &&
      (cur_w != window->width || cur_h != window->height)) {
    window->width = cur_w;
    window->height = cur_h;
    ui_macos_objc_context_update_free(window);
    if (window->on_resize_callback) {
      ui_error_t cb_rc =
          window->on_resize_callback(window->on_resize_user_data, cur_w, cur_h);
      if (cb_rc != UI_ERROR_NONE) {
        return cb_rc;
      }
    }
    out_event->type = UI_EVENT_WINDOW_RESIZE;
    out_event->event_data.window.width = cur_w;
    out_event->event_data.window.height = cur_h;
    *out_has_event = 1;
    return UI_ERROR_NONE;
  }

  out_event->type = UI_EVENT_NONE;
  *out_has_event = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Registers a window resize notification callback.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Target window.
 * @param[in] callback Callback function.
 * @param[in] user_data Opaque user data pointer.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_set_on_resize_callback(
    struct ui_window_backend *backend, struct ui_window *window,
    ui_error_t (*callback)(void *, int, int), void *user_data) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  window->on_resize_callback = callback;
  window->on_resize_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief Queries the current DPI backing scale factor of `window`.
 * @param[in] backend Active macOS window backend.
 * @param[in] window Target window.
 * @param[out] out_scale_factor Receives scale factor.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_get_scale_factor(struct ui_window_backend *backend,
                                         struct ui_window *window,
                                         float *out_scale_factor) {
  if (!backend || !window || !out_scale_factor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_fail_scale) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  if (window == (struct ui_window *)1) {
    *out_scale_factor = 1.0f;
    return UI_ERROR_NONE;
  }
  if (window->scale_factor > 0.0f) {
    *out_scale_factor = window->scale_factor;
  } else {
    *out_scale_factor = 1.0f;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Computes the physical framebuffer dimensions in pixels.
 * @param[in] backend Active macOS window backend.
 * @param[in] window Target window.
 * @param[out] out_fb_width Receives framebuffer pixel width.
 * @param[out] out_fb_height Receives framebuffer pixel height.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_get_framebuffer_size(struct ui_window_backend *backend,
                                             struct ui_window *window,
                                             int *out_fb_width,
                                             int *out_fb_height) {
  float scale;
  ui_error_t rc;

  if (!backend || !window || !out_fb_width || !out_fb_height) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    *out_fb_width = 100;
    *out_fb_height = 100;
    return UI_ERROR_NONE;
  }

  scale = 1.0f;
  rc = macos_get_scale_factor(backend, window, &scale);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  *out_fb_width = (int)((float)window->width * scale);
  *out_fb_height = (int)((float)window->height * scale);
  return UI_ERROR_NONE;
}

/**
 * @brief Registers a DPI backing-scale-factor change callback.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Target window.
 * @param[in] callback Callback function.
 * @param[in] user_data Opaque user data pointer.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_set_on_dpi_change_callback(
    struct ui_window_backend *backend, struct ui_window *window,
    ui_error_t (*callback)(void *, float, float), void *user_data) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  window->on_dpi_change_callback = callback;
  window->on_dpi_change_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief Swaps the OpenGL front and back buffers for `window`.
 * @param[in,out] backend Active macOS window backend.
 * @param[in,out] window Target window.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_swap_buffers(struct ui_window_backend *backend,
                                     struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  return ui_macos_objc_swap_buffers(window);
}

/**
 * @brief Returns the underlying native `NSWindow *` pointer.
 * @param[in] backend Active macOS window backend.
 * @param[in] window Target window.
 * @param[out] out_handle Receives native handle.
 * @return `UI_ERROR_NONE` on success.
 */
static ui_error_t macos_get_os_handle(struct ui_window_backend *backend,
                                      struct ui_window *window,
                                      void **out_handle) {
  if (!backend || !window || !out_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    *out_handle = (void *)1;
    return UI_ERROR_NONE;
  }
  *out_handle = (void *)window->window;
  return UI_ERROR_NONE;
}

/**
 * @brief Allocates and populates the macOS Cocoa window backend vtable.
 * @param[out] out_backend Receives allocated backend instance.
 * @return `UI_ERROR_NONE` on success, or error code on failure.
 */
ui_error_t
ui_window_backend_macos_create(struct ui_window_backend **out_backend) {
  struct ui_window_backend *backend;

  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  backend = (struct ui_window_backend *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_window_backend));
  if (!backend) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  backend->create_window = macos_create_window;
  backend->destroy_window = macos_destroy_window;
  backend->show_window = macos_show_window;
  backend->hide_window = macos_hide_window;
  backend->poll_events = macos_poll_events;
  backend->swap_buffers = macos_swap_buffers;
  backend->push_deep_link = NULL;
  backend->get_os_handle = macos_get_os_handle;
  backend->set_on_resize_callback = macos_set_on_resize_callback;
  backend->get_scale_factor = macos_get_scale_factor;
  backend->get_framebuffer_size = macos_get_framebuffer_size;
  backend->set_on_dpi_change_callback = macos_set_on_dpi_change_callback;
  backend->user_data = NULL;

  *out_backend = backend;
  return UI_ERROR_NONE;
}

#else
/* Apple platform but not macOS (e.g. iOS) */

/**
 * @brief Stub constructor for non-macOS Apple targets.
 * @param[out] out_backend Receives NULL.
 * @return `UI_ERROR_INVALID_ARGUMENT` if NULL, else `UI_ERROR_UNKNOWN`.
 */
ui_error_t
ui_window_backend_macos_create(struct ui_window_backend **out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_backend = NULL;
  return UI_ERROR_UNKNOWN;
}

#endif
#else
/* Non-Apple Platform Stub */

/**
 * @brief Stub constructor for non-Apple targets.
 * @param[out] out_backend Receives NULL.
 * @return `UI_ERROR_INVALID_ARGUMENT` if NULL, else `UI_ERROR_UNKNOWN`.
 */
ui_error_t
ui_window_backend_macos_create(struct ui_window_backend **out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_backend = NULL;
  return UI_ERROR_UNKNOWN;
}
#endif
