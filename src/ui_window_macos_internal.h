/**
 * @file ui_window_macos_internal.h
 * @brief Internal shared structures and Objective-C runtime bridge declarations
 * for the macOS window backend.
 */

#ifndef UI_WINDOW_MACOS_INTERNAL_H
#define UI_WINDOW_MACOS_INTERNAL_H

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

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#if defined(__APPLE__) && defined(__MACH__)
#if TARGET_OS_MAC && !TARGET_OS_IPHONE

/**
 * @struct ui_window
 * @brief Internal macOS window instance holding AppKit/NSOpenGL handles and
 * callbacks.
 */
struct ui_window {
  id window;            /**< AppKit NSWindow object handle. */
  id view;              /**< Content NSView / NSOpenGLView handle. */
  id context;           /**< NSOpenGLContext handle. */
  int width;            /**< Current logical content width. */
  int height;           /**< Current logical content height. */
  int is_shown;         /**< Non-zero after window has been shown. */
  int is_closing;       /**< Non-zero when windowWillClose: fired. */
  int has_resize_event; /**< Non-zero when a resize event is pending. */
  float scale_factor;   /**< Current backing scale factor (DPI). */
  ui_error_t (*on_resize_callback)(void *, int,
                                   int); /**< Optional resize callback. */
  void *on_resize_user_data;             /**< Resize callback user data. */
  ui_error_t (*on_dpi_change_callback)(
      void *, float, float);     /**< Optional DPI change callback. */
  void *on_dpi_change_user_data; /**< DPI change callback user data. */
};

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global flag to simulate absence of NSOpenGLView. */
extern int g_mock_macos_no_nsopenglview;
/** @brief Global flag to simulate specific Cocoa event types. */
extern int g_mock_macos_event_type;
/** @brief Global flag to simulate delegate creation failure. */
extern int g_mock_macos_fail_delegate;
/** @brief Global flag to simulate window with no content view. */
extern int g_mock_macos_no_view;
/** @brief Global flag to simulate failure allocating delegate class pair. */
extern int g_mock_macos_fail_allocate_class;
/** @brief Global flag to simulate window creation returning nil. */
extern int g_mock_macos_no_window;
/** @brief Global flag to simulate backingScaleFactor not supported. */
extern int g_mock_macos_no_backing_scale;
/** @brief Global flag to simulate zero scale factor in window creation. */
extern int g_mock_macos_zero_scale;
/** @brief Global flag to simulate scale factor failure in framebuffer size. */
extern int g_mock_macos_fail_scale;

/**
 * @brief Test helper to invoke macos_on_window_did_resize_impl.
 * @param[in] self Delegate instance.
 * @param[in] _cmd Selector.
 * @param[in] notif NSNotification instance.
 */
void ui_test_macos_on_window_did_resize(id self, SEL _cmd, id notif);

/**
 * @brief Test helper to invoke macos_on_window_will_close_impl.
 * @param[in] self Delegate instance.
 * @param[in] _cmd Selector.
 * @param[in] notif NSNotification instance.
 */
void ui_test_macos_on_window_will_close(id self, SEL _cmd, id notif);
#endif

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
                                     struct ui_window **out_window);

/**
 * @brief Releases AppKit NSOpenGLContext, NSView, and NSWindow objects.
 * @param[in,out] window Window whose Objective-C handles should be released.
 */
void ui_macos_objc_window_handles_free(struct ui_window *window);

/**
 * @brief Shows and activates the NSWindow and updates its OpenGL context.
 * @param[in,out] window Target macOS window.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_show_window(struct ui_window *window);

/**
 * @brief Orders the NSWindow out of the screen list.
 * @param[in,out] window Target macOS window.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_hide_window(struct ui_window *window);

/**
 * @brief Dequeues and dispatches the next pending NSEvent from NSApplication.
 * @param[out] out_evt_type Receives the NSEventType when an event was dequeued.
 * @param[out] out_loc_x Receives the X coordinate in window space.
 * @param[out] out_loc_y Receives the Y coordinate in window space.
 * @param[out] out_has_cocoa_evt Receives 1 if an NSEvent was dequeued, else 0.
 */
void get_macos_objc_next_event(unsigned long *out_evt_type, int *out_loc_x,
                               int *out_loc_y, int *out_has_cocoa_evt);

/**
 * @brief Queries the NSWindow's current `backingScaleFactor` via ObjC
 * messaging.
 * @param[in] window Target macOS window.
 * @param[out] out_cur_scale Receives scale factor, or 0.0f if unavailable.
 */
void get_macos_objc_backing_scale(struct ui_window *window,
                                  float *out_cur_scale);

/**
 * @brief Queries the current view bounds or window contentLayoutRect size.
 * @param[in] window Target macOS window.
 * @param[out] out_w Receives content width.
 * @param[out] out_h Receives content height.
 */
void get_macos_objc_content_size(struct ui_window *window, int *out_w,
                                 int *out_h);

/**
 * @brief Sends `update` to the window's NSOpenGLContext if valid.
 * @param[in,out] window Target macOS window.
 */
void ui_macos_objc_context_update_free(struct ui_window *window);

/**
 * @brief Makes the window's NSOpenGLContext current and flushes its buffer.
 * @param[in,out] window Target macOS window.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t ui_macos_objc_swap_buffers(struct ui_window *window);

#endif
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_WINDOW_MACOS_INTERNAL_H */
