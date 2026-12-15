/**
 * @file ui_window_backend_linux_wayland.c
 * @brief ui_window_backend_linux_wayland.c implementation.
 */
/* clang-format off */
#include "../include/ui_window_backend_linux.h"
#include <stddef.h>
#if defined(UI_ENABLE_WAYLAND) && (defined(__linux__) || defined(__FreeBSD__))
#include "../include/ui_event.h"
#include "ui_internal_mem.h"

#include <wayland-client.h>
#include <wayland-egl.h>
#include <EGL/egl.h>
#include <string.h>
#include "xdg-shell-client-protocol.h"
#endif
/* clang-format on */

#if defined(UI_ENABLE_WAYLAND) && (defined(__linux__) || defined(__FreeBSD__))

/**
 * @struct ui_window
 * \brief ui_window
 */
struct ui_window {
  struct wl_display *display;       /**< display */
  struct wl_registry *registry;     /**< registry */
  struct wl_compositor *compositor; /**< compositor */
  struct xdg_wm_base *xdg_wm_base;  /**< xdg_wm_base */

  struct wl_surface *surface;        /**< surface */
  struct xdg_surface *xdg_surface;   /**< xdg_surface */
  struct xdg_toplevel *xdg_toplevel; /**< xdg_toplevel */

  struct wl_egl_window *egl_window; /**< egl_window */
  EGLDisplay egl_display;           /**< egl_display */
  EGLContext egl_context;           /**< egl_context */
  EGLSurface egl_surface;           /**< egl_surface */

  void *context;                                      /**< context */
  int is_closing;                                     /**< is_closing */
  int width;                                          /**< width */
  int height;                                         /**< height */
  int needs_swap;                                     /**< needs_swap */
  struct ui_event pending_event;                      /**< pending_event */
  int has_pending_event;                              /**< has_pending_event */
  float scale_factor;                                 /**< scale_factor */
  ui_error_t (*on_resize_callback)(void *, int, int); /**< on_resize_callback */
  void *on_resize_user_data; /**< on_resize_user_data */
  ui_error_t (*on_dpi_change_callback)(void *, float,
                                       float); /**< on_dpi_change_callback */
  void *on_dpi_change_user_data;               /**< on_dpi_change_user_data */
};

/**
 * @brief log_xdg_toplevel_configure.
 * @param data Parameter data.
 * @param xdg_toplevel Parameter xdg_toplevel.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param states Parameter states.
 */
static void log_xdg_toplevel_configure(void *data,
                                       struct xdg_toplevel *xdg_toplevel,
                                       int32_t width, int32_t height,
                                       struct wl_array *states) {
  struct ui_window *win = (struct ui_window *)data;
  if (xdg_toplevel || states) {
  }

  if (width > 0 && height > 0 &&
      (win->width != width || win->height != height)) {
    win->width = width;
    win->height = height;
    if (win->egl_window) {
      wl_egl_window_resize(win->egl_window, width, height, 0, 0);
    }
    win->pending_event.type = UI_EVENT_WINDOW_RESIZE;
    win->pending_event.event_data.window.width = width;
    win->pending_event.event_data.window.height = height;
    win->has_pending_event = 1;
    if (win->on_resize_callback) {
      ui_error_t cb_rc =
          win->on_resize_callback(win->on_resize_user_data, width, height);
      if (cb_rc != UI_ERROR_NONE) {
        return;
      }
    }
  }
}

/**
 * @brief log_xdg_toplevel_close.
 * @param data Parameter data.
 * @param xdg_toplevel Parameter xdg_toplevel.
 */
static void log_xdg_toplevel_close(void *data,
                                   struct xdg_toplevel *xdg_toplevel) {
  struct ui_window *win = (struct ui_window *)data;
  if (xdg_toplevel) {
  }
  win->is_closing = 1;
  win->pending_event.type = UI_EVENT_WINDOW_CLOSE;
  win->has_pending_event = 1;
}

/**
 * @brief log_xdg_toplevel_configure_bounds.
 * @param data Parameter data.
 * @param xdg_toplevel Parameter xdg_toplevel.
 * @param width Parameter width.
 * @param height Parameter height.
 */
static void log_xdg_toplevel_configure_bounds(void *data,
                                              struct xdg_toplevel *xdg_toplevel,
                                              int32_t width, int32_t height) {
  if (data || xdg_toplevel || width > 0 || height > 0) {
  }
}

/**
 * @brief log_xdg_toplevel_wm_capabilities.
 * @param data Parameter data.
 * @param xdg_toplevel Parameter xdg_toplevel.
 * @param capabilities Parameter capabilities.
 */
static void log_xdg_toplevel_wm_capabilities(void *data,
                                             struct xdg_toplevel *xdg_toplevel,
                                             struct wl_array *capabilities) {
  if (data || xdg_toplevel || capabilities) {
  }
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
    log_xdg_toplevel_configure, log_xdg_toplevel_close,
    log_xdg_toplevel_configure_bounds, log_xdg_toplevel_wm_capabilities};

/**
 * @brief log_xdg_surface_configure.
 * @param data Parameter data.
 * @param xdg_surface Parameter xdg_surface.
 * @param serial Parameter serial.
 */
static void log_xdg_surface_configure(void *data,
                                      struct xdg_surface *xdg_surface,
                                      uint32_t serial) {
  struct ui_window *win = (struct ui_window *)data;
  if (win) {
  }
  xdg_surface_ack_configure(xdg_surface, serial);
}

static const struct xdg_surface_listener xdg_surface_listener = {
    log_xdg_surface_configure};

/**
 * @brief log_xdg_wm_base_ping.
 * @param data Parameter data.
 * @param xdg_wm_base Parameter xdg_wm_base.
 * @param serial Parameter serial.
 */
static void log_xdg_wm_base_ping(void *data, struct xdg_wm_base *xdg_wm_base,
                                 uint32_t serial) {
  if (data) {
  }
  xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    log_xdg_wm_base_ping};

/**
 * @brief log_registry_handler.
 * @param data Parameter data.
 * @param registry Parameter registry.
 * @param id Parameter id.
 * @param interface Parameter interface.
 * @param version Parameter version.
 */
static void log_registry_handler(void *data, struct wl_registry *registry,
                                 uint32_t id, const char *interface,
                                 uint32_t version) {
  struct ui_window *win = (struct ui_window *)data;
  if (version > 0) {
  }
  if (strcmp(interface, "wl_compositor") == 0) {
    win->compositor = (struct wl_compositor *)wl_registry_bind(
        registry, id, &wl_compositor_interface, 1);
  } else if (strcmp(interface, "xdg_wm_base") == 0) {
    win->xdg_wm_base = (struct xdg_wm_base *)wl_registry_bind(
        registry, id, &xdg_wm_base_interface, 1);
    xdg_wm_base_add_listener(win->xdg_wm_base, &xdg_wm_base_listener, win);
  }
}

/**
 * @brief log_registry_remover.
 * @param data Parameter data.
 * @param registry Parameter registry.
 * @param id Parameter id.
 */
static void log_registry_remover(void *data, struct wl_registry *registry,
                                 uint32_t id) {
  if (data || registry || id > 0) {
  }
}

static const struct wl_registry_listener registry_listener = {
    log_registry_handler, log_registry_remover};

/**
 * @brief linux_create_window.
 * @param backend Parameter backend.
 * @param title Parameter title.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param out_window Parameter out_window.
 * @return Return value.
 */
static ui_error_t linux_create_window(struct ui_window_backend *backend,
                                      const char *title, int width, int height,
                                      struct ui_window **out_window) {
  struct ui_window *win_obj = NULL;
  EGLint num_config = 0;
  EGLConfig egl_config;
  EGLint egl_major = 0, egl_minor = 0;
  ui_error_t rc = UI_ERROR_NONE;
  EGLint attribs[] = {EGL_SURFACE_TYPE,
                      EGL_WINDOW_BIT,
                      EGL_RED_SIZE,
                      8,
                      EGL_GREEN_SIZE,
                      8,
                      EGL_BLUE_SIZE,
                      8,
                      EGL_ALPHA_SIZE,
                      8,
                      EGL_RENDERABLE_TYPE,
                      EGL_OPENGL_BIT,
                      EGL_NONE};

  if (!backend || !title || !out_window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  win_obj =
      (struct ui_window *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_window));
  if (!win_obj) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(win_obj, 0, sizeof(struct ui_window));
  win_obj->egl_display = EGL_NO_DISPLAY;
  win_obj->egl_context = EGL_NO_CONTEXT;
  win_obj->egl_surface = EGL_NO_SURFACE;
  win_obj->width = width;
  win_obj->height = height;
  win_obj->scale_factor = 1.0f;

  win_obj->display = wl_display_connect(NULL);
  if (!win_obj->display) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  win_obj->registry = wl_display_get_registry(win_obj->display);
  if (!win_obj->registry) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }
  wl_registry_add_listener(win_obj->registry, &registry_listener, win_obj);
  wl_display_roundtrip(win_obj->display);

  if (!win_obj->compositor || !win_obj->xdg_wm_base) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  win_obj->surface = wl_compositor_create_surface(win_obj->compositor);
  if (!win_obj->surface) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }
  win_obj->xdg_surface =
      xdg_wm_base_get_xdg_surface(win_obj->xdg_wm_base, win_obj->surface);
  if (!win_obj->xdg_surface) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }
  xdg_surface_add_listener(win_obj->xdg_surface, &xdg_surface_listener,
                           win_obj);

  win_obj->xdg_toplevel = xdg_surface_get_toplevel(win_obj->xdg_surface);
  if (!win_obj->xdg_toplevel) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }
  xdg_toplevel_add_listener(win_obj->xdg_toplevel, &xdg_toplevel_listener,
                            win_obj);
  xdg_toplevel_set_title(win_obj->xdg_toplevel, title);

  wl_surface_commit(win_obj->surface);
  wl_display_roundtrip(win_obj->display);

  win_obj->egl_window = wl_egl_window_create(win_obj->surface, width, height);
  if (!win_obj->egl_window) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  win_obj->egl_display = eglGetDisplay((EGLNativeDisplayType)win_obj->display);
  if (win_obj->egl_display == EGL_NO_DISPLAY) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  if (!eglInitialize(win_obj->egl_display, &egl_major, &egl_minor)) {
    win_obj->egl_display = EGL_NO_DISPLAY;
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  eglBindAPI(EGL_OPENGL_API);

  if (!eglChooseConfig(win_obj->egl_display, attribs, &egl_config, 1,
                       &num_config) ||
      num_config == 0) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  win_obj->egl_context =
      eglCreateContext(win_obj->egl_display, egl_config, EGL_NO_CONTEXT, NULL);
  if (win_obj->egl_context == EGL_NO_CONTEXT) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  win_obj->egl_surface =
      eglCreateWindowSurface(win_obj->egl_display, egl_config,
                             (EGLNativeWindowType)win_obj->egl_window, NULL);
  if (win_obj->egl_surface == EGL_NO_SURFACE) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  if (!eglMakeCurrent(win_obj->egl_display, win_obj->egl_surface,
                      win_obj->egl_surface, win_obj->egl_context)) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  *out_window = win_obj;
  return UI_ERROR_NONE;

cleanup:
  if (win_obj) {
    if (win_obj->display) {
      if (win_obj->egl_display != EGL_NO_DISPLAY) {
        eglMakeCurrent(win_obj->egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE,
                       EGL_NO_CONTEXT);
        if (win_obj->egl_surface != EGL_NO_SURFACE) {
          eglDestroySurface(win_obj->egl_display, win_obj->egl_surface);
        }
        if (win_obj->egl_context != EGL_NO_CONTEXT) {
          eglDestroyContext(win_obj->egl_display, win_obj->egl_context);
        }
        eglTerminate(win_obj->egl_display);
      }
      if (win_obj->egl_window) {
        wl_egl_window_destroy(win_obj->egl_window);
      }
      if (win_obj->xdg_toplevel) {
        xdg_toplevel_destroy(win_obj->xdg_toplevel);
      }
      if (win_obj->xdg_surface) {
        xdg_surface_destroy(win_obj->xdg_surface);
      }
      if (win_obj->surface) {
        wl_surface_destroy(win_obj->surface);
      }
      if (win_obj->xdg_wm_base) {
        xdg_wm_base_destroy(win_obj->xdg_wm_base);
      }
      if (win_obj->compositor) {
        wl_compositor_destroy(win_obj->compositor);
      }
      if (win_obj->registry) {
        wl_registry_destroy(win_obj->registry);
      }
      wl_display_disconnect(win_obj->display);
    }
    C_MULTIPLATFORM_FREE(win_obj);
  }
  return rc;
}

/**
 * @brief linux_destroy_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t linux_destroy_window(struct ui_window_backend *backend,
                                       struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window->display) {
    if (window->egl_display != EGL_NO_DISPLAY) {
      eglMakeCurrent(window->egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE,
                     EGL_NO_CONTEXT);
      if (window->egl_surface != EGL_NO_SURFACE) {
        eglDestroySurface(window->egl_display, window->egl_surface);
      }
      if (window->egl_context != EGL_NO_CONTEXT) {
        eglDestroyContext(window->egl_display, window->egl_context);
      }
      eglTerminate(window->egl_display);
    }
    if (window->egl_window) {
      wl_egl_window_destroy(window->egl_window);
    }
    if (window->xdg_toplevel) {
      xdg_toplevel_destroy(window->xdg_toplevel);
    }
    if (window->xdg_surface) {
      xdg_surface_destroy(window->xdg_surface);
    }
    if (window->surface) {
      wl_surface_destroy(window->surface);
    }
    if (window->xdg_wm_base) {
      xdg_wm_base_destroy(window->xdg_wm_base);
    }
    if (window->compositor) {
      wl_compositor_destroy(window->compositor);
    }
    if (window->registry) {
      wl_registry_destroy(window->registry);
    }
    wl_display_disconnect(window->display);
  }
  C_MULTIPLATFORM_FREE(window);
  return UI_ERROR_NONE;
}

/**
 * @brief linux_show_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t linux_show_window(struct ui_window_backend *backend,
                                    struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief linux_hide_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t linux_hide_window(struct ui_window_backend *backend,
                                    struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief linux_poll_events.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_event Parameter out_event.
 * @param out_has_event Parameter out_has_event.
 * @return Return value.
 */
static ui_error_t linux_poll_events(struct ui_window_backend *backend,
                                    struct ui_window *window,
                                    struct ui_event *out_event,
                                    int *out_has_event) {
  if (!backend || !window || !out_event || !out_has_event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  wl_display_dispatch_pending(window->display);

  if (window->has_pending_event) {
    *out_event = window->pending_event;
    *out_has_event = 1;
    window->has_pending_event = 0;
  } else {
    *out_has_event = 0;
    out_event->type = UI_EVENT_NONE;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief linux_swap_buffers.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t linux_swap_buffers(struct ui_window_backend *backend,
                                     struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  eglSwapBuffers(window->egl_display, window->egl_surface);
  return UI_ERROR_NONE;
}

/**
 * @brief wayland_set_on_resize_callback.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t wayland_set_on_resize_callback(
    struct ui_window_backend *backend, struct ui_window *window,
    ui_error_t (*callback)(void *, int, int), void *user_data) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  window->on_resize_callback = callback;
  window->on_resize_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief wayland_get_scale_factor.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_scale_factor Parameter out_scale_factor.
 * @return Return value.
 */
static ui_error_t wayland_get_scale_factor(struct ui_window_backend *backend,
                                           struct ui_window *window,
                                           float *out_scale_factor) {
  if (!backend || !window || !out_scale_factor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window->scale_factor > 0.0f) {
    *out_scale_factor = window->scale_factor;
  } else {
    *out_scale_factor = 1.0f;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief wayland_get_framebuffer_size.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_fb_width Parameter out_fb_width.
 * @param out_fb_height Parameter out_fb_height.
 * @return Return value.
 */
static ui_error_t
wayland_get_framebuffer_size(struct ui_window_backend *backend,
                             struct ui_window *window, int *out_fb_width,
                             int *out_fb_height) {
  float scale;
  ui_error_t rc;

  if (!backend || !window || !out_fb_width || !out_fb_height) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  scale = 1.0f;
  rc = wayland_get_scale_factor(backend, window, &scale);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_fb_width = (int)((float)window->width * scale);
  *out_fb_height = (int)((float)window->height * scale);
  return UI_ERROR_NONE;
}

/**
 * @brief wayland_set_on_dpi_change_callback.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t wayland_set_on_dpi_change_callback(
    struct ui_window_backend *backend, struct ui_window *window,
    ui_error_t (*callback)(void *, float, float), void *user_data) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  window->on_dpi_change_callback = callback;
  window->on_dpi_change_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief wayland_get_os_handle.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_handle Parameter out_handle.
 * @return Return value.
 */
static ui_error_t wayland_get_os_handle(struct ui_window_backend *backend,
                                        struct ui_window *window,
                                        void **out_handle) {
  if (!backend || !window || !out_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_handle = (void *)window->surface;
  return UI_ERROR_NONE;
}

/**
 * @brief Creates a Linux Wayland window backend.
 * @param out_backend Parameter out_backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_linux_wayland_create(struct ui_window_backend **out_backend) {
  struct ui_window_backend *backend;

  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  backend = (struct ui_window_backend *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_window_backend));
  if (!backend) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  backend->create_window = linux_create_window;
  backend->destroy_window = linux_destroy_window;
  backend->show_window = linux_show_window;
  backend->hide_window = linux_hide_window;
  backend->poll_events = linux_poll_events;
  backend->swap_buffers = linux_swap_buffers;
  backend->push_deep_link = NULL;
  backend->get_os_handle = wayland_get_os_handle;
  backend->set_on_resize_callback = wayland_set_on_resize_callback;
  backend->get_scale_factor = wayland_get_scale_factor;
  backend->get_framebuffer_size = wayland_get_framebuffer_size;
  backend->set_on_dpi_change_callback = wayland_set_on_dpi_change_callback;
  backend->user_data = NULL;

  *out_backend = backend;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a Linux Wayland window backend.
 * @param backend Parameter backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_linux_wayland_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(backend);
  return UI_ERROR_NONE;
}

#if !defined(HAVE_X11)
/**
 * @brief ui_window_backend_linux_create.
 * @param out_backend Parameter out_backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_linux_create(struct ui_window_backend **out_backend) {
  return ui_window_backend_linux_wayland_create(out_backend);
}

/**
 * @brief ui_window_backend_linux_destroy.
 * @param backend Parameter backend.
 * @return Return value.
 */
ui_error_t ui_window_backend_linux_destroy(struct ui_window_backend *backend) {
  return ui_window_backend_linux_wayland_destroy(backend);
}
#endif

#else
/* Non-Wayland Platform Stub */

/**
 * @brief Creates a Linux Wayland window backend stub on non-Wayland platforms.
 * @param out_backend Parameter out_backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_linux_wayland_create(struct ui_window_backend **out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_backend = NULL;
  return UI_ERROR_UNKNOWN;
}

/**
 * @brief Destroys a Linux Wayland window backend stub on non-Wayland platforms.
 * @param backend Parameter backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_linux_wayland_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_UNKNOWN;
}
#endif
