/**
 * @file ui_renderer_gles2_textures.c
 * @brief GLES2 texture upload, TrueType glyph atlas caching, textured text
 * drawing, and framebuffer pixel readback.
 */

/* clang-format off */
#include "ui_renderer_gles2_internal.h"
#include <math.h>
/* clang-format on */

#if defined(HAS_GLES2_MOCK)
#ifdef UI_TEST_MOCK_ALLOC
int g_mock_gles2_gen_tex_zero = 0;
#endif

/**
 * @brief Mock OpenGL entry point `mock_glGenTextures`.
 * @param[in] n Number of textures.
 * @param[out] textures Receives synthetic texture handles.
 */
static void mock_glGenTextures(int n, unsigned int *textures) {
  int i;
  for (i = 0; i < n; ++i) {
#ifdef UI_TEST_MOCK_ALLOC
    if (g_mock_gles2_gen_tex_zero) {
      textures[i] = 0;
      continue;
    }
#endif
    textures[i] = (unsigned int)(i + 1);
  }
}

/**
 * @brief Mock OpenGL entry point `mock_glDeleteTextures`.
 * @param[in] n Number of textures.
 * @param[in] textures Texture ID array.
 */
static void mock_glDeleteTextures(int n, const unsigned int *textures) {
  int un = n;
  const unsigned int *ut = textures;
  n = un;
  textures = ut;
}

/**
 * @brief Mock OpenGL entry point `mock_glBindTexture`.
 * @param[in] target Texture target.
 * @param[in] texture Texture ID.
 */
static void mock_glBindTexture(unsigned int target, unsigned int texture) {
  unsigned int ut = target, u = texture;
  target = ut;
  texture = u;
}

/**
 * @brief Mock OpenGL entry point `mock_glTexParameteri`.
 * @param[in] target Texture target.
 * @param[in] pname Parameter token.
 * @param[in] param Parameter value.
 */
static void mock_glTexParameteri(unsigned int target, unsigned int pname,
                                 int param) {
  unsigned int ut = target, up = pname;
  int upar = param;
  target = ut;
  pname = up;
  param = upar;
}

/**
 * @brief Mock OpenGL entry point `mock_glPixelStorei`.
 * @param[in] pname Storage parameter token.
 * @param[in] param Storage parameter value.
 */
static void mock_glPixelStorei(unsigned int pname, int param) {
  unsigned int up = pname;
  int upar = param;
  pname = up;
  param = upar;
}

/**
 * @brief Mock OpenGL entry point `mock_glTexImage2D`.
 * @param[in] target Texture target.
 * @param[in] level Mipmap level.
 * @param[in] internalformat Internal format token.
 * @param[in] width Texture width.
 * @param[in] height Texture height.
 * @param[in] border Border width.
 * @param[in] format Pixel format token.
 * @param[in] type Component type token.
 * @param[in] pixels Pixel buffer pointer.
 */
static void mock_glTexImage2D(unsigned int target, int level,
                              int internalformat, int width, int height,
                              int border, unsigned int format,
                              unsigned int type, const void *pixels) {
  unsigned int ut = target, uf = format, uty = type;
  int ul = level, uif = internalformat, uw = width, uh = height, ub = border;
  const void *up = pixels;
  target = ut;
  format = uf;
  type = uty;
  level = ul;
  internalformat = uif;
  width = uw;
  height = uh;
  border = ub;
  pixels = up;
}

/**
 * @brief Mock OpenGL entry point `mock_glReadPixels`.
 * @param[in] x Region X origin.
 * @param[in] y Region Y origin.
 * @param[in] w Region width.
 * @param[in] h Region height.
 * @param[in] f Pixel format token.
 * @param[in] t Pixel component type token.
 * @param[out] d Output pixel buffer.
 */
static void mock_glReadPixels(int x, int y, int w, int h, unsigned int f,
                              unsigned int t, void *d) {
  int ux = x, uy = y, uw = w, uh = h;
  unsigned int uf = f, ut = t;
  void *ud = d;
  x = ux;
  y = uy;
  w = uw;
  h = uh;
  f = uf;
  t = ut;
  d = ud;
}
#undef glGenTextures
#undef glDeleteTextures
#undef glBindTexture
#undef glTexParameteri
#undef glPixelStorei
#undef glTexImage2D
#undef glReadPixels
/** @cond */
#define glGenTextures mock_glGenTextures
#define glDeleteTextures mock_glDeleteTextures
#define glBindTexture mock_glBindTexture
#define glTexParameteri mock_glTexParameteri
#define glPixelStorei mock_glPixelStorei
#define glTexImage2D mock_glTexImage2D
#define glReadPixels mock_glReadPixels
/** @endcond */
#endif

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_gles2_glyph_box = 0;
int g_mock_gles2_glyph_metrics_fail = 0;

#if defined(__APPLE__)
/**
 * @brief Mock CGL context query allowing tests to simulate headless no-context.
 * @return Non-NULL synthetic context unless `g_mock_cgl_context_null` is set.
 */
static void *mock_tex_CGLGetCurrentContext(void) {
  if (g_mock_cgl_context_null) {
    return (void *)0;
  }
  return (void *)1;
}
#undef CGLGetCurrentContext
/** @cond */
#define CGLGetCurrentContext mock_tex_CGLGetCurrentContext
/** @endcond */
#endif

/**
 * @brief Fault-injection wrapper around `ui_font_get_glyph_metrics`.
 * @param[in] font Loaded font face.
 * @param[in] codepoint Unicode codepoint.
 * @param[in] font_size Font size in pixels.
 * @param[out] out_metrics Output glyph metrics.
 * @return `UI_ERROR_NONE` on success, or mocked error code.
 */
static ui_error_t
mock_ui_font_get_glyph_metrics(struct ui_font *font, int codepoint,
                               float font_size,
                               struct ui_glyph_metrics *out_metrics) {
  if (g_mock_gles2_glyph_metrics_fail) {
    return UI_ERROR_NOT_FOUND;
  }
  if (g_mock_gles2_glyph_box) {
    out_metrics->width = 10;
    out_metrics->height = (codepoint == 'H') ? 0 : 10;
    out_metrics->bearing_x = 0;
    out_metrics->bearing_y = 10;
    out_metrics->advance = 12;
    return UI_ERROR_NONE;
  }
  return ui_font_get_glyph_metrics(font, codepoint, font_size, out_metrics);
}
#undef ui_font_get_glyph_metrics
/** @cond */
#define ui_font_get_glyph_metrics mock_ui_font_get_glyph_metrics
/** @endcond */
#endif

/**
 * @brief Checks whether `b` (non-NULL) holds an active OpenGL context and
 * linked shader program.
 * @param[in] b Non-NULL GLES2 renderer backend.
 * @return Non-zero when GL texture operations can execute, else `0`.
 */
static int is_gles2_gl_ctx_ready(const struct ui_renderer_backend *b) {
#if defined(__APPLE__)
  return b->user_data != NULL &&
         ((const struct gles2_renderer_data *)b->user_data)->program != 0 &&
         CGLGetCurrentContext() != NULL;
#elif (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  return b->user_data != NULL && wglGetCurrentContext() != NULL;
#else
  return b->user_data != NULL &&
         ((const struct gles2_renderer_data *)b->user_data)->program != 0;
#endif
}

/**
 * @brief Uploads RGBA8 pixels into an OpenGL 2D texture object with linear
 * filtering and clamp-to-edge wrapping.
 * @param[in] tex_id Target OpenGL texture ID.
 * @param[in] width Pixel width.
 * @param[in] height Pixel height.
 * @param[in] rgba_pixels RGBA8 byte buffer (`width * height * 4` bytes).
 * @return `UI_ERROR_NONE`.
 */
static ui_error_t gles2_upload_gl_texture_2d(unsigned int tex_id, int width,
                                             int height,
                                             const unsigned char *rgba_pixels) {
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  GLint filter_mode = glCreateProgram ? GL_LINEAR : GL_NEAREST;
  GLint wrap_mode = glCreateProgram ? GL_CLAMP_TO_EDGE : GL_CLAMP;
#else
  GLint filter_mode = GL_LINEAR;
  GLint wrap_mode = GL_CLAMP_TO_EDGE;
#endif
  glBindTexture(GL_TEXTURE_2D, tex_id);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter_mode);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter_mode);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_mode);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_mode);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, rgba_pixels);
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_create_texture(struct ui_renderer_backend *backend,
                                   int width, int height,
                                   void **out_texture_handle) {
  struct gles2_texture *tex;

  if (!backend || !out_texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tex = (struct gles2_texture *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct gles2_texture));
  if (!tex) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  tex->fbo_id = 1;
  tex->tex_id = 1;
  tex->width = width;
  tex->height = height;
  tex->owns_gl_resource = 0;

  if (is_gles2_gl_ctx_ready(backend) && width > 0 && height > 0) {
    unsigned int gen_id = 0;
    glGenTextures(1, &gen_id);
    if (gen_id != 0) {
      tex->tex_id = gen_id;
      tex->owns_gl_resource = 1;
    }
  }

  *out_texture_handle = tex;
  return UI_ERROR_NONE;
}

ui_error_t ui_renderer_gles2_upload_texture_rgba(
    struct ui_renderer_backend *backend, void *texture_handle, int width,
    int height, const unsigned char *rgba_pixels) {
  struct gles2_texture *tex;

  if (!backend || !texture_handle || width <= 0 || height <= 0 ||
      !rgba_pixels) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tex = (struct gles2_texture *)texture_handle;
  tex->width = width;
  tex->height = height;

  if (is_gles2_gl_ctx_ready(backend)) {
    if (!tex->owns_gl_resource) {
      unsigned int gen_id = 0;
      glGenTextures(1, &gen_id);
      if (gen_id != 0) {
        tex->tex_id = gen_id;
        tex->owns_gl_resource = 1;
      }
    }
    return gles2_upload_gl_texture_2d(tex->tex_id, width, height, rgba_pixels);
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_destroy_texture(struct ui_renderer_backend *backend,
                                    void *texture_handle) {
  struct gles2_texture *tex;

  if (!backend || !texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tex = (struct gles2_texture *)texture_handle;
  if (tex->owns_gl_resource && tex->tex_id != 0 &&
      is_gles2_gl_ctx_ready(backend)) {
    glDeleteTextures(1, &tex->tex_id);
  }
  C_MULTIPLATFORM_FREE(texture_handle);
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_set_render_target(struct ui_renderer_backend *backend,
                                      void *texture_handle) {
  void *unused_tex;
  unused_tex = texture_handle;
  texture_handle = unused_tex;
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_draw_texture(struct ui_renderer_backend *backend,
                                 void *texture_handle, float x, float y,
                                 float width, float height, float opacity) {
  struct gles2_texture *tex;
  struct ui_color color;
  ui_error_t rc;

  if (!backend || !texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  tex = (struct gles2_texture *)texture_handle;
  color.r = 1.0f;
  color.g = 1.0f;
  color.b = 1.0f;
  color.a = opacity;
  return ui_gles2_draw_textured_quad(backend, tex->tex_id, x, y, x + width,
                                     y + height, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

/**
 * @brief Ensures a `512x512` TrueType RGBA glyph atlas is packed and uploaded
 * for `(f, font_size)` when `f` holds a real TrueType font buffer.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] f Font face handle.
 * @param[in] font_size Requested pixel height.
 * @param[out] out_ready Receives `1` if the textured glyph atlas is ready, else
 * `0`.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
static ui_error_t gles2_ensure_glyph_atlas(struct ui_renderer_backend *backend,
                                           const struct ui_font *f,
                                           float font_size, int *out_ready) {
  struct gles2_renderer_data *data;
  unsigned char *alpha_buf = NULL;
  unsigned char *rgba_buf = NULL;
  stbtt_pack_context spc;
  int i;
  int total_px;

  *out_ready = 0;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_glyph_box || g_mock_gles2_glyph_metrics_fail) {
    return UI_ERROR_NONE;
  }
#endif
  data = (struct gles2_renderer_data *)backend->user_data;
  if (!f->data || f->size <= 320 || !is_gles2_gl_ctx_ready(backend)) {
    return UI_ERROR_NONE;
  }

  if (data->glyph_tex_id != 0 && data->cached_font == f &&
      fabs((double)(data->cached_font_size - font_size)) < 0.05) {
    *out_ready = 1;
    return UI_ERROR_NONE;
  }

  total_px = GLES2_GLYPH_ATLAS_DIM * GLES2_GLYPH_ATLAS_DIM;
  alpha_buf = (unsigned char *)C_MULTIPLATFORM_MALLOC((size_t)total_px);
  if (!alpha_buf) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  rgba_buf = (unsigned char *)C_MULTIPLATFORM_MALLOC((size_t)total_px * 4);
  if (!rgba_buf) {
    C_MULTIPLATFORM_FREE(alpha_buf);
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(alpha_buf, 0, (size_t)total_px);

  if (!stbtt_PackBegin(&spc, alpha_buf, GLES2_GLYPH_ATLAS_DIM,
                       GLES2_GLYPH_ATLAS_DIM, 0, 1, NULL)) {
    C_MULTIPLATFORM_FREE(rgba_buf);
    C_MULTIPLATFORM_FREE(alpha_buf);
    return UI_ERROR_NONE;
  }
  stbtt_PackSetOversampling(&spc, 2, 2);
  if (!stbtt_PackFontRange(&spc, f->data, 0, font_size, 32, GLES2_GLYPH_COUNT,
                           data->glyph_chars)) {
    stbtt_PackEnd(&spc);
    C_MULTIPLATFORM_FREE(rgba_buf);
    C_MULTIPLATFORM_FREE(alpha_buf);
    return UI_ERROR_NONE;
  }
  stbtt_PackEnd(&spc);

  for (i = 0; i < total_px; ++i) {
    rgba_buf[i * 4 + 0] = 255;
    rgba_buf[i * 4 + 1] = 255;
    rgba_buf[i * 4 + 2] = 255;
    rgba_buf[i * 4 + 3] = alpha_buf[i];
  }
  C_MULTIPLATFORM_FREE(alpha_buf);

  if (data->glyph_tex_id == 0) {
    glGenTextures(1, &data->glyph_tex_id);
  }
  glBindTexture(GL_TEXTURE_2D, data->glyph_tex_id);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  {
    GLint wrap_mode = glCreateProgram ? GL_CLAMP_TO_EDGE : GL_CLAMP;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_mode);
  }
#else
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#endif
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, GLES2_GLYPH_ATLAS_DIM,
               GLES2_GLYPH_ATLAS_DIM, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba_buf);
  C_MULTIPLATFORM_FREE(rgba_buf);

  data->cached_font = f;
  data->cached_font_size = font_size;
  *out_ready = 1;
  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_draw_text(struct ui_renderer_backend *backend,
                              const char *text, const struct ui_font *f,
                              float x, float y, float font_size,
                              struct ui_color color) {
  struct gles2_renderer_data *data;
  float cur_x = x;
  float cur_y = y;
  const char *p;
  int atlas_ready = 0;
  ui_error_t rc;

  if (!backend || !backend->user_data || !text || !f || font_size <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = gles2_ensure_glyph_atlas(backend, f, font_size, &atlas_ready);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (atlas_ready) {
    float f_scale = stbtt_ScaleForPixelHeight(&f->info, font_size);
    data = (struct gles2_renderer_data *)backend->user_data;
    for (p = text; *p; ++p) {
      int ch = (int)(unsigned char)*p;
      if (ch >= 32 && ch < 32 + GLES2_GLYPH_COUNT) {
        stbtt_aligned_quad q;
        stbtt_GetPackedQuad(data->glyph_chars, GLES2_GLYPH_ATLAS_DIM,
                            GLES2_GLYPH_ATLAS_DIM, ch - 32, &cur_x, &cur_y, &q,
                            0);
        if (q.x1 > q.x0 && q.y1 > q.y0) {
          rc = ui_gles2_draw_textured_quad(backend, data->glyph_tex_id, q.x0,
                                           q.y0, q.x1, q.y1, q.s0, q.t0, q.s1,
                                           q.t1, color);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        }
        if (*(p + 1)) {
          int kern_adv = stbtt_GetCodepointKernAdvance(
              &f->info, ch, (int)(unsigned char)*(p + 1));
          cur_x += (float)kern_adv * f_scale;
        }
      }
    }
    return UI_ERROR_NONE;
  }

  for (p = text; *p; ++p) {
    int codepoint = (int)(unsigned char)*p;
    struct ui_glyph_metrics metrics;

    rc = ui_font_get_glyph_metrics((struct ui_font *)f, codepoint, font_size,
                                   &metrics);
    if (rc != UI_ERROR_NONE) {
      goto next_glyph;
    }

    if (metrics.width > 0 && metrics.height > 0) {
      float gx = cur_x + (float)metrics.bearing_x;
      float gy = y - (float)metrics.bearing_y;
      rc = ui_gles2_draw_rect(backend, gx, gy, (float)metrics.width,
                              (float)metrics.height, color);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    cur_x += (float)metrics.advance;
  next_glyph:;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_read_pixels(struct ui_renderer_backend *backend, int width,
                                int height, unsigned char *out_rgba_buffer) {
  if (!backend || !out_rgba_buffer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, out_rgba_buffer);
  return UI_ERROR_NONE;
}
