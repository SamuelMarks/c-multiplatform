/**
 * @file ui_window_macos_objc.c
 * @brief Objective-C runtime selector messaging, AppKit delegate registration,
 * and backend teardown for the macOS window backend.
 */

/* clang-format off */
#include "ui_window_macos_internal.h"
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
int g_mock_macos_no_nsopenglview = 0;
int g_mock_macos_event_type = 0;
int g_mock_macos_fail_delegate = 0;
int g_mock_macos_no_view = 0;
int g_mock_macos_fail_allocate_class = 0;
int g_mock_macos_no_window = 0;
int g_mock_macos_no_backing_scale = 0;
int g_mock_macos_zero_scale = 0;
int g_mock_macos_fail_scale = 0;

/**
 * @brief Fault-injection wrapper around objc_getClass for unit tests.
 * @param[in] name Objective-C class name.
 * @return Class handle or nil when mocked absent.
 */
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
 * @brief Invokes a registered window resize callback from the Objective-C
 * notification delegate.
 * @param[in,out] w Window instance.
 * @param[in] cur_w New content width.
 * @param[in] cur_h New content height.
 * @return Callback status code.
 */
static ui_error_t macos_resize_callback_free(struct ui_window *w, int cur_w,
                                             int cur_h) {
  return w->on_resize_callback(w->on_resize_user_data, cur_w, cur_h);
}

/**
 * @brief Maps a missing delegate class status to UI_ERROR_NONE during window
 * creation.
 * @param[in] del_rc Delegate lookup error code.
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
 * @param[in] self The delegate instance.
 * @param[in] _cmd The selector.
 * @param[in] notif The NSNotification object.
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
 * @param[in] self The delegate instance.
 * @param[in] _cmd The selector.
 * @param[in] notif The NSNotification object.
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
 * @brief Ensures the dynamic UIWindowDelegate class is registered.
 * @param[out] out_cls Output pointer to receive the delegate Class object.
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
 * @brief Initializes NSApplication, NSWindow, NSOpenGLContext, and delegate
 * attachments via the Objective-C runtime.
 * @param[in,out] w Allocated window struct to populate.
 * @param[in] title UTF-8 window title.
 * @param[in] width Initial logical width.
 * @param[in] height Initial logical height.
 * @param[out] out_window Receives `w` on completion.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_init_window(struct ui_window *w, const char *title,
                                     int width, int height,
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
  unsigned int attrs[7];
  ui_error_t del_rc;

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

  attrs[0] = 73;
  attrs[1] = 8;
  attrs[2] = 24;
  attrs[3] = 5;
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
 * @brief Releases AppKit NSOpenGLContext, NSView, and NSWindow objects.
 * @param[in,out] window Window whose Objective-C handles should be released.
 */
void ui_macos_objc_window_handles_free(struct ui_window *window) {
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
}

/**
 * @brief Shows and activates the NSWindow and updates its OpenGL context.
 * @param[in,out] window Target macOS window.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_show_window(struct ui_window *window) {
  id appCls;
  id app;
  id strCls;
  id modeStr;
  id dateCls;
  id date;
  id event;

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
 * @brief Orders the NSWindow out of the screen list.
 * @param[in,out] window Target macOS window.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_hide_window(struct ui_window *window) {
  if (window->window) {
    ((void (*)(id, SEL, id))objc_msgSend)(window->window,
                                          sel_registerName("orderOut:"), (id)0);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Dequeues and dispatches the next pending NSEvent from NSApplication.
 * @param[out] out_evt_type Receives the NSEventType when an event was dequeued.
 * @param[out] out_loc_x Receives the X coordinate in window space.
 * @param[out] out_loc_y Receives the Y coordinate in window space.
 * @param[out] out_has_cocoa_evt Receives 1 if an NSEvent was dequeued, else 0.
 */
void get_macos_objc_next_event(unsigned long *out_evt_type, int *out_loc_x,
                               int *out_loc_y, int *out_has_cocoa_evt) {
  id appCls;
  id app;
  id strCls;
  id modeStr;
  id dateCls;
  id date;
  id event;
  unsigned long evtType;

  *out_evt_type = 0;
  *out_loc_x = 0;
  *out_loc_y = 0;
  *out_has_cocoa_evt = 0;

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
    *out_evt_type = evtType;
    *out_has_cocoa_evt = 1;
    if (evtType == 1 || evtType == 2) {
      CGPoint loc;
      loc = ((CGPoint(*)(id, SEL))objc_msgSend)(
          event, sel_registerName("locationInWindow"));
      *out_loc_x = (int)loc.x;
      *out_loc_y = (int)loc.y;
    }
  }
}

/**
 * @brief Queries the NSWindow's current `backingScaleFactor` via ObjC
 * messaging.
 * @param[in] window Target macOS window.
 * @param[out] out_cur_scale Receives scale factor, or 0.0f if unavailable.
 */
void get_macos_objc_backing_scale(struct ui_window *window,
                                  float *out_cur_scale) {
  *out_cur_scale = 0.0f;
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
      *out_cur_scale = (float)cur_scale;
    }
  }
}

/**
 * @brief Queries the current view bounds or window contentLayoutRect size.
 * @param[in] window Target macOS window.
 * @param[out] out_w Receives content width.
 * @param[out] out_h Receives content height.
 */
void get_macos_objc_content_size(struct ui_window *window, int *out_w,
                                 int *out_h) {
  CGRect cur_rect;
  *out_w = 0;
  *out_h = 0;

  if (window->view && window->view != (void *)1) {
#if defined(__x86_64__)
    ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(
        &cur_rect, window->view, sel_registerName("bounds"));
#else
    cur_rect = ((CGRect(*)(id, SEL))objc_msgSend)(window->view,
                                                  sel_registerName("bounds"));
#endif
    *out_w = (int)cur_rect.size.width;
    *out_h = (int)cur_rect.size.height;
  } else if (window->window && window->window != (void *)1) {
#if defined(__x86_64__)
    ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(
        &cur_rect, window->window, sel_registerName("contentLayoutRect"));
#else
    cur_rect = ((CGRect(*)(id, SEL))objc_msgSend)(
        window->window, sel_registerName("contentLayoutRect"));
#endif
    *out_w = (int)cur_rect.size.width;
    *out_h = (int)cur_rect.size.height;
  }
}

/**
 * @brief Sends `update` to the window's NSOpenGLContext if valid.
 * @param[in,out] window Target macOS window.
 */
void ui_macos_objc_context_update_free(struct ui_window *window) {
  if (window->context && window->context != (void *)1) {
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("update"));
  }
}

/**
 * @brief Makes the window's NSOpenGLContext current and flushes its buffer.
 * @param[in,out] window Target macOS window.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_swap_buffers(struct ui_window *window) {
  if (window->context) {
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("makeCurrentContext"));
    ((void (*)(id, SEL))objc_msgSend)(window->context,
                                      sel_registerName("flushBuffer"));
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a macOS window backend instance.
 * @param[in,out] backend Backend instance to free.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT` if NULL.
 */
ui_error_t ui_window_backend_macos_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(backend);
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
void ui_test_macos_on_window_did_resize(id self, SEL _cmd, id notif) {
  macos_on_window_did_resize_impl(self, _cmd, notif);
}

void ui_test_macos_on_window_will_close(id self, SEL _cmd, id notif) {
  macos_on_window_will_close_impl(self, _cmd, notif);
}
#endif

#else
/* Apple platform other than macOS (e.g. iOS) */

/**
 * @brief Stub teardown for non-macOS Apple targets.
 * @param[in,out] backend Backend pointer.
 * @return `UI_ERROR_INVALID_ARGUMENT` if NULL, else `UI_ERROR_UNKNOWN`.
 */
ui_error_t ui_window_backend_macos_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_UNKNOWN;
}

#endif
#else
/* Non-Apple platform stub */

/**
 * @brief Stub teardown for non-Apple targets.
 * @param[in,out] backend Backend pointer.
 * @return `UI_ERROR_INVALID_ARGUMENT` if NULL, else `UI_ERROR_UNKNOWN`.
 */
ui_error_t ui_window_backend_macos_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_UNKNOWN;
}
#endif
