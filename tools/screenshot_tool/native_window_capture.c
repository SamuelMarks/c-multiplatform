/**
 * @file native_window_capture.c
 * @brief Real native OS window OpenGL framebuffer capture, CSS layout solver
 * bridge, anti-aliased polygon/squircle renderer, and GIF/WebP recorder.
 */

/* clang-format off */
#include "native_window_capture.h"
#include "cupertino/cupertino_squircle.h"
#include "rasterizer_internal.h"
#include "ui_css_parser.h"
#include "ui_dom_node.h"
#include "ui_event.h"
#include "ui_layout.h"
#include "ui_renderer_gles2.h"
#include "ui_test_visual.h"
#include "../../src/ui_internal_mem.h"

#if defined(__APPLE__) && defined(__MACH__)
#include "ui_window_backend_macos.h"
#elif defined(_WIN32)
#include "ui_window_backend_win32.h"
#elif defined(__linux__) || defined(__unix__)
#include "ui_window_backend_linux.h"
#elif defined(__EMSCRIPTEN__)
#include "ui_window_backend_web.h"
#endif

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Power-of-two hardware tile dimension compatible with OpenGL 1.1+. */
#define NATIVE_CAPTURE_TILE_DIM 512

/**
 * @struct native_capture_session
 * @brief Live native OS window, GLES2 context, and scratch readback buffers.
 */
struct native_capture_session {
  struct ui_window_backend *backend;    /**< Active OS window backend */
  struct ui_window *window;             /**< Active OS window handle */
  struct ui_renderer_backend *renderer; /**< Active GLES2 GPU renderer */
  struct ui_font_manager *font_mgr;     /**< Font manager owning TTF face */
  struct ui_font *font;                 /**< Loaded system TrueType font */
  void *tex_handle;                     /**< Reusable 512x512 GPU texture */
  unsigned char *tile_staging;          /**< 512x512 RGBA8 upload buffer */
  unsigned char *gl_bottom_up;          /**< 512x512 bottom-up GL readback */
  int max_width;                        /**< Maximum framebuffer width */
  int max_height;                       /**< Maximum framebuffer height */
  int is_headless_fallback;             /**< Non-zero only in headless tests */
};

/**
 * @brief Destroys the active host OS window backend instance.
 * @param backend Active window backend.
 * @return UI_ERROR_NONE on success, or backend error code.
 */
static ui_error_t
platform_window_backend_destroy(struct ui_window_backend *backend) {
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#if defined(__APPLE__) && defined(__MACH__)
  return ui_window_backend_macos_destroy(backend);
#elif defined(_WIN32)
  return ui_window_backend_win32_destroy(backend);
#elif defined(__linux__) || defined(__unix__)
  return ui_window_backend_linux_destroy(backend);
#elif defined(__EMSCRIPTEN__)
  return ui_window_backend_web_destroy(backend);
#else
  return UI_ERROR_UNSUPPORTED;
#endif
}

/**
 * @brief Destroys the GPU texture handle on `sess->renderer`.
 * @param sess Active session.
 * @return UI_ERROR_NONE on success, or renderer error code.
 */
static ui_error_t
session_tex_handle_destroy(struct native_capture_session *sess) {
  return sess->renderer->destroy_texture(sess->renderer, sess->tex_handle);
}

/**
 * @brief Destroys the OS window handle on `sess->backend`.
 * @param sess Active session.
 * @return UI_ERROR_NONE on success, or backend error code.
 */
static ui_error_t session_window_destroy(struct native_capture_session *sess) {
  return sess->backend->destroy_window(sess->backend, sess->window);
}

/**
 * @brief Probes whether a font file path is readable on disk.
 * @param path Candidate font file path.
 * @param out_exists Receives `1` when readable on disk, or `0` otherwise.
 * @return UI_ERROR_NONE on completion, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t probe_font_file_exists(const char *path, int *out_exists) {
  FILE *fp = NULL;

  if (!path || !out_exists) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_exists = 0;
#if defined(_MSC_VER)
  if (fopen_s(&fp, path, "rb") != 0 || !fp) {
    return UI_ERROR_NONE;
  }
#else
  fp = fopen(path, "rb");
  if (!fp) {
    return UI_ERROR_NONE;
  }
#endif
  fclose(fp);
  *out_exists = 1;
  return UI_ERROR_NONE;
}

ui_error_t native_capture_load_system_font(struct ui_font_manager *font_mgr,
                                           struct ui_font **out_font) {
  static const char *const candidates[] = {
      /* macOS crisp UI sans-serif TrueType faces */
      "/System/Library/Fonts/Supplemental/Arial.ttf",
      "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/SFNS.ttf",
      "/System/Library/Fonts/Supplemental/Verdana.ttf",
      /* Windows 11 / Win32 Segoe UI & Arial TrueType faces */
      "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf",
      "C:/Windows/Fonts/tahoma.ttf",
      /* Linux Debian / Rocky / Alpine TrueType faces */
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
      "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
      /* Repository bundled test fallback */
      "tests/minimal.ttf", "../tests/minimal.ttf", NULL};
  size_t i;
  ui_error_t rc;

  if (out_font) {
    *out_font = NULL;
  }

  for (i = 0; candidates[i] != NULL; ++i) {
    int exists = 0;
    rc = probe_font_file_exists(candidates[i], &exists);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (exists) {
      rc = rasterizer_load_font(candidates[i]);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      if (font_mgr && out_font) {
        return ui_font_manager_load_font_file(font_mgr, candidates[i],
                                              out_font);
      }
      return UI_ERROR_NONE;
    }
  }
  return UI_ERROR_NOT_FOUND;
}

/**
 * @brief Initializes the host OS window and OpenGL ES 2.0 renderer on `sess`.
 * @param sess Session struct.
 * @param title Window title.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
native_capture_init_gpu_surface(struct native_capture_session *sess,
                                const char *title) {
  ui_error_t rc;
#if defined(__APPLE__) && defined(__MACH__)
  rc = ui_window_backend_macos_create(&sess->backend);
#elif defined(_WIN32)
  rc = ui_window_backend_win32_create(&sess->backend);
#elif defined(__linux__) || defined(__unix__)
  rc = ui_window_backend_linux_create(&sess->backend);
#elif defined(__EMSCRIPTEN__)
  rc = ui_window_backend_web_create(&sess->backend);
#else
  rc = UI_ERROR_UNSUPPORTED;
#endif
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  /* 640x600 outer window comfortably fits 512x512 client viewport on 1024x768
   */
  rc = sess->backend->create_window(sess->backend, title, 640, 600,
                                    &sess->window);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = sess->backend->show_window(sess->backend, sess->window);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_renderer_gles2_create(&sess->renderer);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = sess->renderer->init(sess->renderer, sess->backend, sess->window);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = sess->renderer->create_texture(sess->renderer, NATIVE_CAPTURE_TILE_DIM,
                                      NATIVE_CAPTURE_TILE_DIM,
                                      &sess->tex_handle);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  /* Drain window-map events & execute warm-up swap so X11/Win32 drawables map
   */
  {
    struct ui_event ev;
    struct ui_color warm_col;
    int pump_i, has_ev = 0;
    warm_col.r = 0.0f;
    warm_col.g = 0.0f;
    warm_col.b = 0.0f;
    warm_col.a = 1.0f;
    for (pump_i = 0; pump_i < 16; ++pump_i) {
      if (sess->backend->poll_events) {
        rc = sess->backend->poll_events(sess->backend, sess->window, &ev,
                                        &has_ev);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
      rc = sess->renderer->clear(sess->renderer, warm_col);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      if (sess->backend->swap_buffers) {
        rc = sess->backend->swap_buffers(sess->backend, sess->window);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Releases all resources owned by `sess` (destructor naming convention).
 * @param sess Capture session to destroy.
 * @return UI_ERROR_NONE on success, or coalesced destructor error.
 */
static ui_error_t
native_capture_session_destroy(struct native_capture_session *sess) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!sess) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (sess->renderer && sess->tex_handle) {
    rc = ui_error_coalesce_destroy(rc, session_tex_handle_destroy(sess));
    sess->tex_handle = NULL;
  }
  if (sess->renderer) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_renderer_gles2_destroy(sess->renderer));
    sess->renderer = NULL;
  }
  if (sess->backend && sess->window) {
    rc = ui_error_coalesce_destroy(rc, session_window_destroy(sess));
    sess->window = NULL;
  }
  if (sess->backend) {
    rc = ui_error_coalesce_destroy(
        rc, platform_window_backend_destroy(sess->backend));
    sess->backend = NULL;
  }
  if (sess->font_mgr) {
    rc = ui_error_coalesce_destroy(rc, ui_font_manager_destroy(sess->font_mgr));
    sess->font_mgr = NULL;
  }
  if (sess->tile_staging) {
    C_MULTIPLATFORM_FREE(sess->tile_staging);
    sess->tile_staging = NULL;
  }
  if (sess->gl_bottom_up) {
    C_MULTIPLATFORM_FREE(sess->gl_bottom_up);
    sess->gl_bottom_up = NULL;
  }
  C_MULTIPLATFORM_FREE(sess);
  return rc;
}

ui_error_t native_capture_open(const char *title, int max_width, int max_height,
                               int allow_headless_fallback,
                               struct native_capture_session **out_session) {
  struct native_capture_session *sess;
  ui_error_t rc;

  if (!title || max_width <= 0 || max_height <= 0 || !out_session) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  sess = (struct native_capture_session *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct native_capture_session));
  if (!sess) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(sess, 0, sizeof(struct native_capture_session));
  sess->max_width = max_width;
  sess->max_height = max_height;

  sess->tile_staging = (unsigned char *)C_MULTIPLATFORM_MALLOC(
      (size_t)NATIVE_CAPTURE_TILE_DIM * (size_t)NATIVE_CAPTURE_TILE_DIM * 4);
  if (!sess->tile_staging) {
    C_MULTIPLATFORM_FREE(sess);
    return UI_ERROR_OUT_OF_MEMORY;
  }

  sess->gl_bottom_up = (unsigned char *)C_MULTIPLATFORM_MALLOC(
      (size_t)NATIVE_CAPTURE_TILE_DIM * (size_t)NATIVE_CAPTURE_TILE_DIM * 4);
  if (!sess->gl_bottom_up) {
    C_MULTIPLATFORM_FREE(sess->tile_staging);
    C_MULTIPLATFORM_FREE(sess);
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = ui_font_manager_create(&sess->font_mgr);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(sess->gl_bottom_up);
    C_MULTIPLATFORM_FREE(sess->tile_staging);
    C_MULTIPLATFORM_FREE(sess);
    return rc;
  }
  rc = native_capture_load_system_font(sess->font_mgr, &sess->font);
  if (rc != UI_ERROR_NONE && rc != UI_ERROR_NOT_FOUND) {
    return ui_error_coalesce_destroy(rc, native_capture_session_destroy(sess));
  }

  if (allow_headless_fallback) {
    sess->is_headless_fallback = 1;
    *out_session = sess;
    return UI_ERROR_NONE;
  }

  rc = native_capture_init_gpu_surface(sess, title);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_destroy(rc, native_capture_session_destroy(sess));
  }

  *out_session = sess;
  return UI_ERROR_NONE;
}

ui_error_t native_capture_close(struct native_capture_session *sess) {
  return native_capture_session_destroy(sess);
}

ui_error_t
native_capture_present_and_read_rgba(struct native_capture_session *sess,
                                     const struct canvas *c,
                                     unsigned char *out_rgba) {
  struct ui_color clear_col;
  struct ui_event ev;
  int has_ev = 0;
  int tx, ty, ry, rx;
  size_t row_bytes;
  size_t tile_row_bytes = (size_t)NATIVE_CAPTURE_TILE_DIM * 4;
  ui_error_t rc;

  if (!sess || !c || !c->pixels || !out_rgba || c->width <= 0 ||
      c->height <= 0 || c->width > sess->max_width ||
      c->height > sess->max_height) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  row_bytes = (size_t)c->width * 4;
  if (sess->is_headless_fallback) {
    memcpy(out_rgba, c->pixels, row_bytes * (size_t)c->height);
    return UI_ERROR_NONE;
  }

  if (sess->backend && sess->backend->poll_events) {
    rc = sess->backend->poll_events(sess->backend, sess->window, &ev, &has_ev);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  clear_col.r = 0.0f;
  clear_col.g = 0.0f;
  clear_col.b = 0.0f;
  clear_col.a = 1.0f;

  for (ty = 0; ty < c->height; ty += NATIVE_CAPTURE_TILE_DIM) {
    int th = (c->height - ty < NATIVE_CAPTURE_TILE_DIM)
                 ? (c->height - ty)
                 : NATIVE_CAPTURE_TILE_DIM;
    for (tx = 0; tx < c->width; tx += NATIVE_CAPTURE_TILE_DIM) {
      int tw = (c->width - tx < NATIVE_CAPTURE_TILE_DIM)
                   ? (c->width - tx)
                   : NATIVE_CAPTURE_TILE_DIM;

      memset(sess->tile_staging, 0,
             tile_row_bytes * (size_t)NATIVE_CAPTURE_TILE_DIM);
      for (ry = 0; ry < th; ++ry) {
        memcpy(sess->tile_staging + (size_t)ry * tile_row_bytes,
               c->pixels +
                   ((size_t)(ty + ry) * (size_t)c->width + (size_t)tx) * 4,
               (size_t)tw * 4);
      }

      rc = sess->renderer->set_viewport(sess->renderer, 0, 0,
                                        NATIVE_CAPTURE_TILE_DIM,
                                        NATIVE_CAPTURE_TILE_DIM);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = sess->renderer->clear(sess->renderer, clear_col);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = ui_renderer_gles2_upload_texture_rgba(
          sess->renderer, sess->tex_handle, NATIVE_CAPTURE_TILE_DIM,
          NATIVE_CAPTURE_TILE_DIM, sess->tile_staging);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = sess->renderer->draw_texture(sess->renderer, sess->tex_handle, 0.0f,
                                        0.0f, (float)NATIVE_CAPTURE_TILE_DIM,
                                        (float)NATIVE_CAPTURE_TILE_DIM, 1.0f);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      rc = sess->renderer->flush(sess->renderer);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      memset(sess->gl_bottom_up, 0,
             tile_row_bytes * (size_t)NATIVE_CAPTURE_TILE_DIM);
      rc = sess->renderer->read_pixels(sess->renderer, NATIVE_CAPTURE_TILE_DIM,
                                       NATIVE_CAPTURE_TILE_DIM,
                                       sess->gl_bottom_up);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      for (ry = 0; ry < th; ++ry) {
        const unsigned char *src_row =
            sess->gl_bottom_up +
            (size_t)(NATIVE_CAPTURE_TILE_DIM - 1 - ry) * tile_row_bytes;
        unsigned char *dst_row =
            out_rgba + ((size_t)(ty + ry) * (size_t)c->width + (size_t)tx) * 4;
        memcpy(dst_row, src_row, (size_t)tw * 4);
        for (rx = 0; rx < tw; ++rx) {
          dst_row[rx * 4 + 3] = 255;
        }
      }
    }
  }

  return sess->backend->swap_buffers(sess->backend, sess->window);
}

ui_error_t native_capture_save_png(struct native_capture_session *sess,
                                   const struct canvas *c,
                                   const char *png_path) {
  unsigned char *captured = NULL;
  ui_error_t rc;

  if (!sess || !c || !png_path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  captured = (unsigned char *)C_MULTIPLATFORM_MALLOC((size_t)c->width *
                                                     (size_t)c->height * 4);
  if (!captured) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = native_capture_present_and_read_rgba(sess, c, captured);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(captured);
    return rc;
  }

  rc = ui_visual_write_heatmap_to_disk(png_path, captured, c->width, c->height);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(captured);
    return rc;
  }
  C_MULTIPLATFORM_FREE(captured);
  return UI_ERROR_NONE;
}

/**
 * @brief Destructor helper wrapping `gif_encoder_close` for error-path cleanup.
 * @param gif Active GIF encoder.
 * @return UI_ERROR_NONE or close error.
 */
static ui_error_t gif_stream_destroy(struct gif_encoder *gif) {
  return gif_encoder_close(gif);
}

/**
 * @brief Converts a sequence of temporary frame PNGs into a lossless 32-bit
 * animated `.webp` sibling when `img2webp` is installed on the host OS.
 * @param gif_path Path ending in `.gif`.
 * @param frame_count Number of temporary frame PNGs (`0 .. frame_count - 1`).
 * @param delay_cs Delay in centiseconds.
 * @return UI_ERROR_NONE.
 */
static ui_error_t export_lossless_webp_if_available(const char *gif_path,
                                                    int frame_count,
                                                    int delay_cs) {
#if !defined(_WIN32)
  char webp_path[512];
  char cmd[4096];
  size_t len;
  int i;
  int delay_ms = delay_cs * 10;

  len = strlen(gif_path);
  if (len < 5 || len >= sizeof(webp_path) - 8 ||
      strcmp(gif_path + len - 4, ".gif") != 0) {
    return UI_ERROR_NONE;
  }
  if (system("command -v img2webp >/dev/null 2>&1") != 0) {
    return UI_ERROR_NONE;
  }

  memcpy(webp_path, gif_path, len - 4);
  memcpy(webp_path + len - 4, ".webp", 6);

#if defined(_MSC_VER)
  sprintf_s(cmd, sizeof(cmd), "img2webp -loop 0 -lossless -d %d", delay_ms);
#else
  sprintf(cmd, "img2webp -loop 0 -lossless -d %d", delay_ms);
#endif
  for (i = 0; i < frame_count; ++i) {
    char part[600];
#if defined(_MSC_VER)
    sprintf_s(part, sizeof(part), " \"%s.f%03d.png\"", gif_path, i);
#else
    sprintf(part, " \"%s.f%03d.png\"", gif_path, i);
#endif
    if (strlen(cmd) + strlen(part) + strlen(webp_path) + 20 < sizeof(cmd)) {
      UI_STRCAT(cmd, sizeof(cmd), part);
    }
  }
  UI_STRCAT(cmd, sizeof(cmd), " -o \"");
  UI_STRCAT(cmd, sizeof(cmd), webp_path);
  UI_STRCAT(cmd, sizeof(cmd), "\" >/dev/null 2>&1");
  if (system(cmd) != 0) {
    return UI_ERROR_NONE;
  }
#else
  if (!gif_path || frame_count < 0 || delay_cs < 0) {
    return UI_ERROR_NONE;
  }
#endif
  return UI_ERROR_NONE;
}

ui_error_t native_capture_record_animation(struct native_capture_session *sess,
                                           int width, int height,
                                           int frame_count, int delay_cs,
                                           native_capture_frame_fn frame_cb,
                                           void *user_data,
                                           const char *gif_path) {
  struct canvas *frame_canvas = NULL;
  struct gif_encoder *gif = NULL;
  unsigned char *captured = NULL;
  int i;
  float dt_s;
  ui_error_t rc;

  if (!sess || width <= 0 || height <= 0 || frame_count <= 0 || delay_cs <= 0 ||
      !frame_cb || !gif_path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dt_s = (float)delay_cs * 0.01f;

  rc = canvas_create(width, height, &frame_canvas);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  captured = (unsigned char *)C_MULTIPLATFORM_MALLOC((size_t)width *
                                                     (size_t)height * 4);
  if (!captured) {
    rc = ui_error_coalesce_destroy(UI_ERROR_OUT_OF_MEMORY,
                                   canvas_destroy(frame_canvas));
    return rc;
  }

  rc = gif_encoder_open(gif_path, width, height, 0, &gif);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(captured);
    return ui_error_coalesce_destroy(rc, canvas_destroy(frame_canvas));
  }

  for (i = 0; i < frame_count; ++i) {
#if !defined(_WIN32)
    char tmp_png[576];
#endif
    rc = frame_cb(i, frame_count, (float)i * dt_s, frame_canvas, user_data);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = native_capture_present_and_read_rgba(sess, frame_canvas, captured);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = gif_encoder_add_frame(gif, captured, delay_cs);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
#if !defined(_WIN32)
    if (strlen(gif_path) < 500) {
#if defined(_MSC_VER)
      sprintf_s(tmp_png, sizeof(tmp_png), "%s.f%03d.png", gif_path, i);
#else
      sprintf(tmp_png, "%s.f%03d.png", gif_path, i);
#endif
      rc = ui_visual_write_heatmap_to_disk(tmp_png, captured, width, height);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
#endif
  }

  rc = gif_encoder_close(gif);
  if (rc != UI_ERROR_NONE) {
    gif = NULL;
    goto cleanup;
  }
  gif = NULL;

  rc = export_lossless_webp_if_available(gif_path, frame_count, delay_cs);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
#if !defined(_WIN32)
  if (strlen(gif_path) < 500) {
    for (i = 0; i < frame_count; ++i) {
      char tmp_png[576];
#if defined(_MSC_VER)
      sprintf_s(tmp_png, sizeof(tmp_png), "%s.f%03d.png", gif_path, i);
#else
      sprintf(tmp_png, "%s.f%03d.png", gif_path, i);
#endif
      remove(tmp_png);
    }
  }
#endif
  if (gif) {
    rc = ui_error_coalesce_destroy(rc, gif_stream_destroy(gif));
  }
  C_MULTIPLATFORM_FREE(captured);
  rc = ui_error_coalesce_destroy(rc, canvas_destroy(frame_canvas));
  return rc;
}

ui_error_t native_capture_solve_css_boxes(const char *css_text,
                                          const char *const *child_ids,
                                          size_t child_count, float viewport_w,
                                          float viewport_h,
                                          struct ui_dom_rect *out_rects) {
  struct ui_dom_node *root = NULL;
  struct ui_dom_node *pending_child = NULL;
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_layout_node *layout_root = NULL;
  struct ui_layout_node *ln;
  size_t i;
  ui_error_t rc;

  if (!css_text || !child_ids || child_count == 0 || viewport_w <= 0.0f ||
      viewport_h <= 0.0f || !out_rects) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_tag_name(root, "div");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_attribute(root, "id", "root");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  for (i = 0; i < child_count; ++i) {
    if (!child_ids[i]) {
      rc = UI_ERROR_INVALID_ARGUMENT;
      goto cleanup;
    }
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &pending_child);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_set_tag_name(pending_child, "div");
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_set_attribute(pending_child, "id", child_ids[i]);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_dom_node_append_child(root, pending_child);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    pending_child = NULL;
  }

  rc = ui_css_parse_stylesheet(css_text, &sheet);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_layout_tree_generate(root, sheet, &layout_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_layout_solve_viewport(layout_root, viewport_w, viewport_h);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  memset(out_rects, 0, sizeof(struct ui_dom_rect) * child_count);
  ln = layout_root->first_child;
  i = 0;
  while (ln && i < child_count) {
    rc = ui_cssom_view_get_bounding_client_rect(ln, &out_rects[i]);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    ln = ln->next_sibling;
    i++;
  }

cleanup:
  if (pending_child) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(pending_child));
  }
  if (layout_root) {
    rc = ui_error_coalesce_destroy(rc, ui_layout_tree_destroy(layout_root));
  }
  if (sheet) {
    rc = ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(sheet));
  }
  if (root) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root));
  }
  return rc;
}

/**
 * @brief Computes signed distance from `(px, py)` to a closed polygon
 * (`negative` inside, `positive` outside).
 * @param px Sample X.
 * @param py Sample Y.
 * @param pts_xy Interleaved vertex `(x, y)` coordinates.
 * @param pt_count Number of polygon vertices.
 * @return Signed Euclidean distance in pixels.
 */
static float calc_polygon_sdf(float px, float py, const float *pts_xy,
                              size_t pt_count) {
  float min_d2 = 1e30f;
  int inside = 0;
  size_t i, j;

  for (i = 0, j = pt_count - 1; i < pt_count; j = i++) {
    float vx = pts_xy[j * 2 + 0];
    float vy = pts_xy[j * 2 + 1];
    float wx = pts_xy[i * 2 + 0];
    float wy = pts_xy[i * 2 + 1];
    float ex = wx - vx;
    float ey = wy - vy;
    float wx_p = px - vx;
    float wy_p = py - vy;
    float denom = ex * ex + ey * ey;
    float t = (denom > 1e-6f) ? ((wx_p * ex + wy_p * ey) / denom) : 0.0f;
    float dx, dy, d2;

    if (t < 0.0f) {
      t = 0.0f;
    } else if (t > 1.0f) {
      t = 1.0f;
    }
    dx = wx_p - ex * t;
    dy = wy_p - ey * t;
    d2 = dx * dx + dy * dy;
    if (d2 < min_d2) {
      min_d2 = d2;
    }

    if (((vy > py) != (wy > py)) &&
        (px < (wx - vx) * (py - vy) / (wy - vy) + vx)) {
      inside = !inside;
    }
  }

  return (inside ? -1.0f : 1.0f) * (float)sqrt((double)min_d2);
}

ui_error_t native_capture_draw_polygon_aa(struct canvas *c, const float *pts_xy,
                                          size_t pt_count,
                                          ui_color_t fill_color,
                                          float stroke_width,
                                          ui_color_t stroke_color) {
  float min_xf = 1e30f, min_yf = 1e30f, max_xf = -1e30f, max_yf = -1e30f;
  float pad;
  int min_x, min_y, max_x, max_y, px, py;
  size_t i;
  float fill_a, stroke_a;
  unsigned char fr, fg, fb, sr, sg, sb;
  ui_error_t rc;

  if (!c || !c->pixels || !pts_xy || pt_count < 3) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < pt_count; ++i) {
    float x = pts_xy[i * 2 + 0];
    float y = pts_xy[i * 2 + 1];
    if (x < min_xf) {
      min_xf = x;
    }
    if (x > max_xf) {
      max_xf = x;
    }
    if (y < min_yf) {
      min_yf = y;
    }
    if (y > max_yf) {
      max_yf = y;
    }
  }

  pad = (stroke_width > 0.0f ? stroke_width : 0.0f) + 2.0f;
  min_x = (int)floor((double)(min_xf - pad));
  max_x = (int)ceil((double)(max_xf + pad));
  min_y = (int)floor((double)(min_yf - pad));
  max_y = (int)ceil((double)(max_yf + pad));
  if (min_x < 0) {
    min_x = 0;
  }
  if (min_y < 0) {
    min_y = 0;
  }
  if (max_x > c->width) {
    max_x = c->width;
  }
  if (max_y > c->height) {
    max_y = c->height;
  }

  fill_a = (float)UI_COLOR_ALPHA(fill_color) / 255.0f;
  fr = (unsigned char)UI_COLOR_RED(fill_color);
  fg = (unsigned char)UI_COLOR_GREEN(fill_color);
  fb = (unsigned char)UI_COLOR_BLUE(fill_color);

  stroke_a = (stroke_width > 0.0f)
                 ? ((float)UI_COLOR_ALPHA(stroke_color) / 255.0f)
                 : 0.0f;
  sr = (unsigned char)UI_COLOR_RED(stroke_color);
  sg = (unsigned char)UI_COLOR_GREEN(stroke_color);
  sb = (unsigned char)UI_COLOR_BLUE(stroke_color);

  for (py = min_y; py < max_y; ++py) {
    for (px = min_x; px < max_x; ++px) {
      float sdf = calc_polygon_sdf((float)px + 0.5f, (float)py + 0.5f, pts_xy,
                                   pt_count);
      if (fill_a > 0.0f) {
        float cov = 0.5f - sdf;
        if (cov > 1.0f) {
          cov = 1.0f;
        }
        if (cov > 0.0f) {
          rc = rasterizer_blend_pixel(c, px, py, fr, fg, fb, cov, fill_a);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        }
      }
      if (stroke_a > 0.0f) {
        float ds = (float)fabs((double)sdf) - stroke_width * 0.5f;
        float scov = 0.5f - ds;
        if (scov > 1.0f) {
          scov = 1.0f;
        }
        if (scov > 0.0f) {
          rc = rasterizer_blend_pixel(c, px, py, sr, sg, sb, scov, stroke_a);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        }
      }
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t native_capture_draw_squircle(struct canvas *c, float x, float y,
                                        float w, float h, float corner_radius,
                                        ui_color_t fill_color,
                                        float stroke_width,
                                        ui_color_t stroke_color) {
  float pts[64 * 2];
  float r = corner_radius;
  float hw, hh;
  int q, s, idx = 0;
  ui_error_t rc;

  if (!c || w <= 0.0f || h <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  hw = w * 0.5f;
  hh = h * 0.5f;
  if (r > hw) {
    r = hw;
  }
  if (r > hh) {
    r = hh;
  }
  if (r < 1.0f) {
    r = 1.0f;
  }

  /* Sample 16 Lamé superellipse points per corner via cupertino_squircle */
  for (q = 0; q < 4; ++q) {
    float cx = (q == 0 || q == 3) ? (x + w - r) : (x + r);
    float cy = (q == 0 || q == 1) ? (y + h - r) : (y + r);
    float start_ang = (float)q * 1.57079632679f;
    for (s = 0; s < 16; ++s) {
      float theta = start_ang + ((float)s / 15.0f) * 1.57079632679f;
      float lx = 0.0f, ly = 0.0f;
      rc = cupertino_squircle_point_at(r, r, CUPERTINO_SQUIRCLE_DEFAULT_N,
                                       theta, &lx, &ly);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      pts[idx * 2 + 0] = cx + lx;
      pts[idx * 2 + 1] = cy + ly;
      idx++;
    }
  }

  return native_capture_draw_polygon_aa(c, pts, 64, fill_color, stroke_width,
                                        stroke_color);
}
