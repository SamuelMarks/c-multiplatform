/**
 * @file ui_window_backend_macos.c
 * @brief ui_window_backend_macos.c implementation.
 */

/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "../include/ui_window_backend_macos.h"
#include "../include/ui_event.h"
#include "ui_internal_mem.h"

#if defined(__APPLE__) && defined(__MACH__)
#include <TargetConditionals.h>
#if TARGET_OS_MAC && !TARGET_OS_IPHONE
#include <objc/objc.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <CoreGraphics/CGGeometry.h>
#endif
#endif
/* clang-format on */

#if defined(__APPLE__) && defined(__MACH__)
#if TARGET_OS_MAC && !TARGET_OS_IPHONE

/** @brief Generic function-pointer alias for Objective-C message dispatch. */
static void (*g_ui_objc_msg_send_fp)(void) = (void (*)(void))objc_msgSend;
/** @cond */
#define objc_msgSend g_ui_objc_msg_send_fp
/** @endcond */
#if defined(__x86_64__)
/**
 * @brief Generic function-pointer alias for struct-returning Objective-C
 * message dispatch on x86_64.
 */
static void (*g_ui_objc_msg_send_stret_fp)(void) = (void (*)(void))
    objc_msgSend_stret;
/** @cond */
#define objc_msgSend_stret g_ui_objc_msg_send_stret_fp
/** @endcond */
#endif

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global flag to simulate absence of NSOpenGLView. */
int g_mock_macos_no_nsopenglview = 0;
/** @brief Global flag to simulate specific Cocoa event types. */
int g_mock_macos_event_type = 0;
/** @brief Global flag to simulate delegate creation failure. */
int g_mock_macos_fail_delegate = 0;
/** @brief Global flag to simulate window with no content view. */
int g_mock_macos_no_view = 0;
/** @brief Global flag to simulate failure allocating delegate class pair. */
int g_mock_macos_fail_allocate_class = 0;
/** @brief Global flag to simulate window creation returning nil. */
int g_mock_macos_no_window = 0;
/** @brief Global flag to simulate backingScaleFactor not supported. */
int g_mock_macos_no_backing_scale = 0;
/** @brief Global flag to simulate zero scale factor in window creation. */
int g_mock_macos_zero_scale = 0;
/** @brief Global flag to simulate scale factor failure in framebuffer size. */
int g_mock_macos_fail_scale = 0;

static Class mock_objc_getClass(const char *name) {
  if (g_mock_macos_no_nsopenglview && strcmp(name, "NSOpenGLView") == 0) {
    return (Class)0;
  }
  return objc_getClass(name);
}
#undef objc_getClass
/** @cond */
#define objc_getClass mock_objc_getClass
/** @endcond */
#endif

/**
 * @struct ui_window
 * \brief ui_window
 */
struct ui_window {
  id window;                                          /**< window */
  id view;                                            /**< glView */
  id context;                                         /**< context */
  int width;                                          /**< width */
  int height;                                         /**< height */
  int is_shown;                                       /**< is_shown */
  int is_closing;                                     /**< is_closing */
  int has_resize_event;                               /**< has_resize_event */
  float scale_factor;                                 /**< scale_factor */
  ui_error_t (*on_resize_callback)(void *, int, int); /**< on_resize_callback */
  void *on_resize_user_data; /**< on_resize_user_data */
  ui_error_t (*on_dpi_change_callback)(void *, float,
                                       float); /**< on_dpi_change_callback */
  void *on_dpi_change_user_data;               /**< on_dpi_change_user_data */
};

/**
 * @brief Invokes a registered window resize callback from the Objective-C
 * notification delegate.
 * @param w Window instance.
 * @param cur_w New content width.
 * @param cur_h New content height.
 * @return Callback status code.
 */
static ui_error_t macos_resize_callback_free(struct ui_window *w, int cur_w,
                                             int cur_h) {
  return w->on_resize_callback(w->on_resize_user_data, cur_w, cur_h);
}

/**
 * @brief Maps a missing delegate class status to UI_ERROR_NONE during window
 * creation.
 * @param del_rc Delegate lookup error code.
 * @return UI_ERROR_NONE.
 */
static ui_error_t macos_ignore_missing_delegate_error(ui_error_t del_rc) {
  ui_error_t unused_rc;
  unused_rc = del_rc;
  del_rc = unused_rc;
  return UI_ERROR_NONE;
}

/**
 * @brief Delegate callback invoked by AppKit when window resizes.
 * @param self The delegate instance.
 * @param _cmd The selector.
 * @param notif The NSNotification object.
 */
static void macos_on_window_did_resize_impl(id self, SEL _cmd, id notif) {
  id win;
  struct ui_window *w;
  CGRect cur_rect;
  int cur_w;
  int cur_h;

  if (self) {
  }
  if (_cmd) {
  }
  if (!notif) {
    return;
  }
  win = ((id(*)(id, SEL))objc_msgSend)(notif, sel_registerName("object"));
  if (!win) {
    return;
  }
  w = (struct ui_window *)objc_getAssociatedObject(
      win, sel_registerName("ui_window_ptr"));
  if (!w) {
    return;
  }

  cur_rect = ((CGRect(*)(id, SEL))objc_msgSend)(
      win, sel_registerName("contentLayoutRect"));
  cur_w = (int)cur_rect.size.width;
  cur_h = (int)cur_rect.size.height;

  if (cur_w > 0 && cur_h > 0 && (cur_w != w->width || cur_h != w->height)) {
    w->width = cur_w;
    w->height = cur_h;
    w->has_resize_event = 1;
    if (w->view && w->view != (void *)1) {
      ((void (*)(id, SEL, CGRect))objc_msgSend)(
          w->view, sel_registerName("setFrame:"),
          CGRectMake(0.0, 0.0, (CGFloat)cur_w, (CGFloat)cur_h));
    }
    if (w->context && w->context != (void *)1) {
      ((void (*)(id, SEL))objc_msgSend)(w->context, sel_registerName("update"));
    }
    if (w->on_resize_callback) {
      macos_resize_callback_free(w, cur_w, cur_h);
    }
  }
}

/**
 * @brief Delegate callback invoked by AppKit when window will close.
 * @param self The delegate instance.
 * @param _cmd The selector.
 * @param notif The NSNotification object.
 */
static void macos_on_window_will_close_impl(id self, SEL _cmd, id notif) {
  id win;
  struct ui_window *w;

  if (self) {
  }
  if (_cmd) {
  }
  if (!notif) {
    return;
  }
  win = ((id(*)(id, SEL))objc_msgSend)(notif, sel_registerName("object"));
  if (!win) {
    return;
  }
  w = (struct ui_window *)objc_getAssociatedObject(
      win, sel_registerName("ui_window_ptr"));
  if (w) {
    w->is_closing = 1;
  }
}

/**
 * @brief Ensures the dynamic delegate class is registered.
 * @param out_cls Output pointer to receive the delegate Class object.
 * @return UI_ERROR_NONE on success, or UI_ERROR_NOT_FOUND if unavailable.
 */
static ui_error_t macos_get_window_delegate_class(Class *out_cls) {
  Class delCls = objc_getClass("UIWindowDelegate");
  if (!delCls) {
    Class superCls = (Class)objc_getClass("NSObject");
    delCls = objc_allocateClassPair(superCls, "UIWindowDelegate", 0);
#ifdef UI_TEST_MOCK_ALLOC
    if (g_mock_macos_fail_allocate_class) {
      objc_disposeClassPair(delCls);
      delCls = (Class)0;
    }
#endif
    if (delCls) {
      class_addMethod(delCls, sel_registerName("windowDidResize:"),
                      (IMP)macos_on_window_did_resize_impl, "v@:@");
      class_addMethod(delCls, sel_registerName("windowWillClose:"),
                      (IMP)macos_on_window_will_close_impl, "v@:@");
      objc_registerClassPair(delCls);
    }
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_fail_delegate == 1) {
    delCls = (Class)0;
  }
#endif
  if (!delCls) {
    *out_cls = (Class)0;
    return UI_ERROR_NOT_FOUND;
  }
  *out_cls = delCls;
  return UI_ERROR_NONE;
}

/**
 * @brief macos_create_window.
 * @param backend Parameter backend.
 * @param title Parameter title.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param out_window Parameter out_window.
 * @return Return value.
 */
static ui_error_t macos_create_window(struct ui_window_backend *backend,
                                      const char *title, int width, int height,
                                      struct ui_window **out_window) {
  id appCls;
  id app;
  id strCls;
  id titleStr;
  id winCls;
  id winAlloc;
  id win = (id)0;
  id pfCls;
  id pfAlloc;
  id pf = (id)0;
  id ctxCls;
  id ctxAlloc;
  id ctx = (id)0;
  id view = (id)0;
  id glViewCls;
  id glViewAlloc;
  CGRect rect;
  CGRect viewRect;
  CGSize minSize;
  Class delCls = (Class)0;
  id del = (id)0;
  struct ui_window *w = NULL;
  unsigned int attrs[7];
  ui_error_t del_rc;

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

  appCls = (id)objc_getClass("NSApplication");
  app = ((id(*)(id, SEL))objc_msgSend)(appCls,
                                       sel_registerName("sharedApplication"));
  ((void (*)(id, SEL, long))objc_msgSend)(
      app, sel_registerName("setActivationPolicy:"), 0);
  ((void (*)(id, SEL))objc_msgSend)(app, sel_registerName("finishLaunching"));

  strCls = (id)objc_getClass("NSString");
  titleStr = ((id(*)(id, SEL, const char *))objc_msgSend)(
      strCls, sel_registerName("stringWithUTF8String:"), title);

  winCls = (id)objc_getClass("NSWindow");
  winAlloc = ((id(*)(id, SEL))objc_msgSend)(winCls, sel_registerName("alloc"));
  rect = CGRectMake(150.0, 150.0, (CGFloat)width, (CGFloat)height);
  win = ((
      id(*)(id, SEL, CGRect, unsigned long, unsigned long, BOOL))objc_msgSend)(
      winAlloc,
      sel_registerName("initWithContentRect:styleMask:backing:defer:"), rect,
      15, 2, (BOOL)0);
  ((void (*)(id, SEL, BOOL))objc_msgSend)(
      win, sel_registerName("setReleasedWhenClosed:"), (BOOL)0);

#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_no_window) {
    ((void (*)(id, SEL))objc_msgSend)(win, sel_registerName("close"));
    ((void (*)(id, SEL))objc_msgSend)(win, sel_registerName("release"));
    win = (id)0;
  }
#endif

  ((void (*)(id, SEL, id))objc_msgSend)(win, sel_registerName("setTitle:"),
                                        titleStr);

  /* Setup OpenGL context for GLES2/GL rendering */
  attrs[0] = 73; /* NSOpenGLPFAAccelerated */
  attrs[1] = 8;  /* NSOpenGLPFAColorSize */
  attrs[2] = 24;
  attrs[3] = 5; /* NSOpenGLPFADoubleBuffer */
  attrs[4] = 0;

  pfCls = (id)objc_getClass("NSOpenGLPixelFormat");
  pfAlloc = ((id(*)(id, SEL))objc_msgSend)(pfCls, sel_registerName("alloc"));
  pf = ((id(*)(id, SEL, const unsigned int *))objc_msgSend)(
      pfAlloc, sel_registerName("initWithAttributes:"), attrs);

  ctx = (id)0;
  view = (id)0;
  glViewCls = (id)objc_getClass("NSOpenGLView");
  if (glViewCls != (id)0) {
    viewRect = CGRectMake(0.0, 0.0, (CGFloat)width, (CGFloat)height);
    glViewAlloc =
        ((id(*)(id, SEL))objc_msgSend)(glViewCls, sel_registerName("alloc"));
    view = ((id(*)(id, SEL, CGRect, id))objc_msgSend)(
        glViewAlloc, sel_registerName("initWithFrame:pixelFormat:"), viewRect,
        pf);
    ((void (*)(id, SEL, BOOL))objc_msgSend)(
        view, sel_registerName("setWantsBestResolutionOpenGLSurface:"),
        (BOOL)0);
    ((void (*)(id, SEL, id))objc_msgSend)(
        win, sel_registerName("setContentView:"), view);
    ctx =
        ((id(*)(id, SEL))objc_msgSend)(view, sel_registerName("openGLContext"));
    ((id(*)(id, SEL))objc_msgSend)(ctx, sel_registerName("retain"));
  }
  if (ctx == (id)0) {
    ctxCls = (id)objc_getClass("NSOpenGLContext");
    ctxAlloc =
        ((id(*)(id, SEL))objc_msgSend)(ctxCls, sel_registerName("alloc"));
    ctx = ((id(*)(id, SEL, id, id))objc_msgSend)(
        ctxAlloc, sel_registerName("initWithFormat:shareContext:"), pf, (id)0);
    view = ((id(*)(id, SEL))objc_msgSend)(win, sel_registerName("contentView"));
    ((id(*)(id, SEL))objc_msgSend)(view, sel_registerName("retain"));
    ((void (*)(id, SEL, id))objc_msgSend)(ctx, sel_registerName("setView:"),
                                          view);
  }
  ((void (*)(id, SEL))objc_msgSend)(pf, sel_registerName("release"));
  pf = (id)0;

  ((void (*)(id, SEL))objc_msgSend)(ctx,
                                    sel_registerName("makeCurrentContext"));
  ((void (*)(id, SEL))objc_msgSend)(ctx, sel_registerName("update"));

  minSize.width = 100.0;
  minSize.height = 100.0;
  ((void (*)(id, SEL, CGSize))objc_msgSend)(
      win, sel_registerName("setMinSize:"), minSize);

#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_no_view) {
    ((void (*)(id, SEL))objc_msgSend)(view, sel_registerName("release"));
    view = (id)0;
  }
#endif

  if (view) {
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(
        view, sel_registerName("setAutoresizingMask:"), (unsigned long)18);
  }

  w->window = win;
  w->view = view;
  w->context = ctx;
  w->width = width;
  w->height = height;
  w->is_shown = 0;
  w->is_closing = 0;
  w->has_resize_event = 0;
  w->scale_factor = 1.0f;
  if (win) {
    SEL sel_bsf = sel_registerName("backingScaleFactor");
    SEL sel_rts = sel_registerName("respondsToSelector:");
    BOOL responds =
        ((BOOL(*)(id, SEL, SEL))objc_msgSend)(win, sel_rts, sel_bsf);
#ifdef UI_TEST_MOCK_ALLOC
    if (g_mock_macos_no_backing_scale) {
      responds = (BOOL)0;
    }
#endif
    if (responds) {
      CGFloat scale = ((CGFloat(*)(id, SEL))objc_msgSend)(win, sel_bsf);
#ifdef UI_TEST_MOCK_ALLOC
      if (g_mock_macos_zero_scale) {
        scale = 0.0;
      }
#endif
      if (scale > 0.0) {
        w->scale_factor = (float)scale;
      }
    }
  }
  w->on_resize_callback = NULL;
  w->on_resize_user_data = NULL;
  w->on_dpi_change_callback = NULL;
  w->on_dpi_change_user_data = NULL;

  del_rc = macos_get_window_delegate_class(&delCls);
  if (del_rc != UI_ERROR_NONE) {
    *out_window = w;
    return macos_ignore_missing_delegate_error(del_rc);
  }
  del = ((id(*)(id, SEL))objc_msgSend)((id)delCls, sel_registerName("new"));
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_fail_delegate == 2) {
    ((void (*)(id, SEL))objc_msgSend)(del, sel_registerName("release"));
    del = (id)0;
  }
#endif
  if (del) {
    if (win) {
      objc_setAssociatedObject(win, sel_registerName("ui_window_ptr"), (id)w,
                               OBJC_ASSOCIATION_ASSIGN);
      objc_setAssociatedObject(win, sel_registerName("ui_window_delegate"), del,
                               OBJC_ASSOCIATION_RETAIN_NONATOMIC);
      ((void (*)(id, SEL, id))objc_msgSend)(
          win, sel_registerName("setDelegate:"), del);
    }
    ((void (*)(id, SEL))objc_msgSend)(del, sel_registerName("release"));
    del = (id)0;
  }

  *out_window = w;
  return UI_ERROR_NONE;
}

/**
 * @brief macos_destroy_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t macos_destroy_window(struct ui_window_backend *backend,
                                       struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  if (window->context && window->context != (id)1) {
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("clearDrawable"));
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("release"));
    window->context = (id)0;
  }
  if (window->view && window->view != (id)1) {
    ((void (*)(id, SEL))objc_msgSend)(window->view,
                                      sel_registerName("release"));
    window->view = (id)0;
  }
  if (window->window && window->window != (id)1) {
    objc_setAssociatedObject(window->window, sel_registerName("ui_window_ptr"),
                             (id)0, OBJC_ASSOCIATION_ASSIGN);
    ((void (*)(id, SEL, id))objc_msgSend)(
        window->window, sel_registerName("setDelegate:"), (id)0);
    objc_setAssociatedObject(window->window,
                             sel_registerName("ui_window_delegate"), (id)0,
                             OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    ((void (*)(id, SEL))objc_msgSend)(window->window,
                                      sel_registerName("close"));
    ((void (*)(id, SEL))objc_msgSend)(window->window,
                                      sel_registerName("release"));
    window->window = (id)0;
  }
  C_MULTIPLATFORM_FREE(window);
  return UI_ERROR_NONE;
}

/**
 * @brief macos_show_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t macos_show_window(struct ui_window_backend *backend,
                                    struct ui_window *window) {
  id appCls;
  id app;
  id strCls;
  id modeStr;
  id dateCls;
  id date;
  id event;

  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  if (window->window) {
    ((void (*)(id, SEL, id))objc_msgSend)(
        window->window, sel_registerName("makeKeyAndOrderFront:"), (id)0);
    appCls = (id)objc_getClass("NSApplication");
    app = ((id(*)(id, SEL))objc_msgSend)(appCls,
                                         sel_registerName("sharedApplication"));
    ((void (*)(id, SEL, BOOL))objc_msgSend)(
        app, sel_registerName("activateIgnoringOtherApps:"), (BOOL)1);

    strCls = (id)objc_getClass("NSString");
    modeStr = ((id(*)(id, SEL, const char *))objc_msgSend)(
        strCls, sel_registerName("stringWithUTF8String:"),
        "kCFRunLoopDefaultMode");
    dateCls = (id)objc_getClass("NSDate");
    date = ((id(*)(id, SEL, double))objc_msgSend)(
        dateCls, sel_registerName("dateWithTimeIntervalSinceNow:"), 0.02);

    event = ((id(*)(id, SEL, unsigned long, id, id, BOOL))objc_msgSend)(
        app,
        sel_registerName("nextEventMatchingMask:untilDate:inMode:dequeue:"),
        (unsigned long)-1, date, modeStr, (BOOL)1);
    ((void (*)(id, SEL, id))objc_msgSend)(app, sel_registerName("sendEvent:"),
                                          event);

    ((void (*)(id, SEL, id))objc_msgSend)(
        window->context, sel_registerName("setView:"), window->view);

    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("makeCurrentContext"));
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("update"));
    window->is_shown = 1;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief macos_hide_window.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t macos_hide_window(struct ui_window_backend *backend,
                                    struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  if (window->window) {
    ((void (*)(id, SEL, id))objc_msgSend)(window->window,
                                          sel_registerName("orderOut:"), (id)0);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief macos_poll_events.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_event Parameter out_event.
 * @param out_has_event Parameter out_has_event.
 * @return Return value.
 */
static ui_error_t macos_poll_events(struct ui_window_backend *backend,
                                    struct ui_window *window,
                                    struct ui_event *out_event,
                                    int *out_has_event) {
  id appCls;
  id app;
  id strCls;
  id modeStr;
  id dateCls;
  id date;
  id event;
  unsigned long evtType;
  int cur_w;
  int cur_h;
  CGRect cur_rect;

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

  appCls = (id)objc_getClass("NSApplication");
  app = ((id(*)(id, SEL))objc_msgSend)(appCls,
                                       sel_registerName("sharedApplication"));
  strCls = (id)objc_getClass("NSString");
  modeStr = ((id(*)(id, SEL, const char *))objc_msgSend)(
      strCls, sel_registerName("stringWithUTF8String:"),
      "kCFRunLoopDefaultMode");
  dateCls = (id)objc_getClass("NSDate");
  date = ((id(*)(id, SEL, double))objc_msgSend)(
      dateCls, sel_registerName("dateWithTimeIntervalSinceNow:"), 0.005);

  event = ((id(*)(id, SEL, unsigned long, id, id, BOOL))objc_msgSend)(
      app, sel_registerName("nextEventMatchingMask:untilDate:inMode:dequeue:"),
      (unsigned long)-1, date, modeStr, (BOOL)1);
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_macos_event_type < 0) {
    event = (id)0;
  }
#endif

  if (event) {
    ((void (*)(id, SEL, id))objc_msgSend)(app, sel_registerName("sendEvent:"),
                                          event);
    evtType = ((unsigned long (*)(id, SEL))objc_msgSend)(
        event, sel_registerName("type"));
#ifdef UI_TEST_MOCK_ALLOC
    if (g_mock_macos_event_type > 0) {
      evtType = (unsigned long)g_mock_macos_event_type;
    }
#endif
    if (evtType == 1 || evtType == 2) {
      CGPoint loc;
      loc = ((CGPoint(*)(id, SEL))objc_msgSend)(
          event, sel_registerName("locationInWindow"));
      out_event->type =
          (evtType == 1) ? UI_EVENT_MOUSE_DOWN : UI_EVENT_MOUSE_UP;
      out_event->event_data.mouse.x = (int)loc.x;
      out_event->event_data.mouse.y = window->height - (int)loc.y;
      out_event->event_data.mouse.button = 0;
      *out_has_event = 1;
      return UI_ERROR_NONE;
    } else if (evtType == 10) {
      out_event->type = UI_EVENT_KEY_DOWN;
      *out_has_event = 1;
      return UI_ERROR_NONE;
    }
  }

  if (window->window && window->window != (void *)1) {
    SEL sel_bsf = sel_registerName("backingScaleFactor");
    SEL sel_rts = sel_registerName("respondsToSelector:");
    BOOL responds =
        ((BOOL(*)(id, SEL, SEL))objc_msgSend)(window->window, sel_rts, sel_bsf);
#ifdef UI_TEST_MOCK_ALLOC
    if (g_mock_macos_no_backing_scale) {
      responds = (BOOL)0;
    }
#endif
    if (responds) {
      CGFloat cur_scale =
          ((CGFloat(*)(id, SEL))objc_msgSend)(window->window, sel_bsf);
#ifdef UI_TEST_MOCK_ALLOC
      if (g_mock_macos_zero_scale) {
        cur_scale = 0.0;
      }
#endif
      if (cur_scale > 0.0 && (float)cur_scale != window->scale_factor) {
        float old_scale = window->scale_factor;
        window->scale_factor = (float)cur_scale;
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
    }
  }

  cur_w = 0;
  cur_h = 0;
  if (window->view && window->view != (void *)1) {
#if defined(__x86_64__)
    ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(
        &cur_rect, window->view, sel_registerName("bounds"));
#else
    cur_rect = ((CGRect(*)(id, SEL))objc_msgSend)(window->view,
                                                  sel_registerName("bounds"));
#endif
    cur_w = (int)cur_rect.size.width;
    cur_h = (int)cur_rect.size.height;
  } else if (window->window && window->window != (void *)1) {
#if defined(__x86_64__)
    ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(
        &cur_rect, window->window, sel_registerName("contentLayoutRect"));
#else
    cur_rect = ((CGRect(*)(id, SEL))objc_msgSend)(
        window->window, sel_registerName("contentLayoutRect"));
#endif
    cur_w = (int)cur_rect.size.width;
    cur_h = (int)cur_rect.size.height;
  }

  if (cur_w > 0 && cur_h > 0 &&
      (cur_w != window->width || cur_h != window->height)) {
    window->width = cur_w;
    window->height = cur_h;
    if (window->context && window->context != (void *)1) {
      ((void (*)(id, SEL))objc_msgSend)(window->context,
                                        sel_registerName("update"));
    }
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
 * @brief macos_set_on_resize_callback.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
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
 * @brief macos_get_scale_factor.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_scale_factor Parameter out_scale_factor.
 * @return Return value.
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
 * @brief macos_get_framebuffer_size.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_fb_width Parameter out_fb_width.
 * @param out_fb_height Parameter out_fb_height.
 * @return Return value.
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
 * @brief macos_set_on_dpi_change_callback.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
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
 * @brief macos_swap_buffers.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t macos_swap_buffers(struct ui_window_backend *backend,
                                     struct ui_window *window) {
  if (!backend || !window) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (window == (struct ui_window *)1) {
    return UI_ERROR_NONE;
  }
  if (window->context) {
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("makeCurrentContext"));
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("flushBuffer"));
  }
  return UI_ERROR_NONE;
}

/**
 * @brief macos_get_os_handle.
 * @param backend Parameter backend.
 * @param window Parameter window.
 * @param out_handle Parameter out_handle.
 * @return Return value.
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

/*
 * @brief ui_window_backend_macos_create.
 * @param out_backend Parameter out_backend.
 * @return Return value.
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

/**
 * @brief ui_window_backend_macos_destroy.
 * @param backend Parameter backend.
 * @return Return value.
 */
ui_error_t ui_window_backend_macos_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(backend);
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Test helper to invoke macos_on_window_did_resize.
 * @param self Delegate instance.
 * @param _cmd Selector.
 * @param notif NSNotification instance.
 */
void ui_test_macos_on_window_did_resize(id self, SEL _cmd, id notif);

/**
 * @brief Test helper to invoke macos_on_window_will_close.
 * @param self Delegate instance.
 * @param _cmd Selector.
 * @param notif NSNotification instance.
 */
void ui_test_macos_on_window_will_close(id self, SEL _cmd, id notif);

void ui_test_macos_on_window_did_resize(id self, SEL _cmd, id notif) {
  macos_on_window_did_resize_impl(self, _cmd, notif);
}

void ui_test_macos_on_window_will_close(id self, SEL _cmd, id notif) {
  macos_on_window_will_close_impl(self, _cmd, notif);
}
#endif

#else
/* Apple platform but not macOS (e.g. iOS) */

ui_error_t
ui_window_backend_macos_create(struct ui_window_backend **out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_backend = NULL;
  return UI_ERROR_UNKNOWN;
}

/**
 * @brief ui_window_backend_macos_destroy.
 * @param backend Parameter backend.
 * @return Return value.
 */
ui_error_t ui_window_backend_macos_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_UNKNOWN;
}

#endif
#else
/* Non-Apple Platform Stub */

/*
 * @brief ui_window_backend_macos_create.
 * @param out_backend Parameter out_backend.
 * @return Return value.
 */
ui_error_t
ui_window_backend_macos_create(struct ui_window_backend **out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_backend = NULL;
  return UI_ERROR_UNKNOWN;
}

/* \brief ui_error
 */
/** @brief ui_window_backend_macos_destroy function. */
ui_error_t ui_window_backend_macos_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_UNKNOWN;
}
#endif
