/**
 * @file ui_renderer_gles2.c
 * @brief GLES 2.0 / WebGL 1.0 renderer backend context lifecycle and vtable.
 */

/* clang-format off */
#include "ui_renderer_gles2_internal.h"
/* clang-format on */

#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(UI_TEST_MOCK_ALLOC)
PFNGLUSEPROGRAMPROC ui_gles2_glUseProgram = NULL;
PFNGLUNIFORM2FPROC ui_gles2_glUniform2f = NULL;
PFNGLUNIFORM1IPROC ui_gles2_glUniform1i = NULL;
PFNGLUNIFORM1FPROC ui_gles2_glUniform1f = NULL;
PFNGLBINDBUFFERPROC ui_gles2_glBindBuffer = NULL;
PFNGLBUFFERDATAPROC ui_gles2_glBufferData = NULL;
PFNGLENABLEVERTEXATTRIBARRAYPROC ui_gles2_glEnableVertexAttribArray = NULL;
PFNGLVERTEXATTRIBPOINTERPROC ui_gles2_glVertexAttribPointer = NULL;
PFNGLDISABLEVERTEXATTRIBARRAYPROC ui_gles2_glDisableVertexAttribArray = NULL;
PFNGLCREATESHADERPROC ui_gles2_glCreateShader = NULL;
PFNGLSHADERSOURCEPROC ui_gles2_glShaderSource = NULL;
PFNGLCOMPILESHADERPROC ui_gles2_glCompileShader = NULL;
PFNGLGETSHADERIVPROC ui_gles2_glGetShaderiv = NULL;
PFNGLCREATEPROGRAMPROC ui_gles2_glCreateProgram = NULL;
PFNGLATTACHSHADERPROC ui_gles2_glAttachShader = NULL;
PFNGLLINKPROGRAMPROC ui_gles2_glLinkProgram = NULL;
PFNGLGETPROGRAMIVPROC ui_gles2_glGetProgramiv = NULL;
PFNGLDELETESHADERPROC ui_gles2_glDeleteShader = NULL;
PFNGLGETATTRIBLOCATIONPROC ui_gles2_glGetAttribLocation = NULL;
PFNGLGETUNIFORMLOCATIONPROC ui_gles2_glGetUniformLocation = NULL;
PFNGLGENBUFFERSPROC ui_gles2_glGenBuffers = NULL;
PFNGLDELETEPROGRAMPROC ui_gles2_glDeleteProgram = NULL;
PFNGLDELETEBUFFERSPROC ui_gles2_glDeleteBuffers = NULL;
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
/**
 * @brief Resolves OpenGL 2.0 entry points dynamically via `wglGetProcAddress`.
 * @return `UI_ERROR_NONE`.
 */
static ui_error_t load_gl_extensions(void) {
#if !defined(UI_TEST_MOCK_ALLOC)
  if (glCreateProgram) {
    return UI_ERROR_NONE;
  }
  glUseProgram = (PFNGLUSEPROGRAMPROC)(size_t)wglGetProcAddress("glUseProgram");
  glUniform2f = (PFNGLUNIFORM2FPROC)(size_t)wglGetProcAddress("glUniform2f");
  glUniform1i = (PFNGLUNIFORM1IPROC)(size_t)wglGetProcAddress("glUniform1i");
  glUniform1f = (PFNGLUNIFORM1FPROC)(size_t)wglGetProcAddress("glUniform1f");
  glBindBuffer = (PFNGLBINDBUFFERPROC)(size_t)wglGetProcAddress("glBindBuffer");
  glBufferData = (PFNGLBUFFERDATAPROC)(size_t)wglGetProcAddress("glBufferData");
  glEnableVertexAttribArray =
      (PFNGLENABLEVERTEXATTRIBARRAYPROC)(size_t)wglGetProcAddress(
          "glEnableVertexAttribArray");
  glVertexAttribPointer =
      (PFNGLVERTEXATTRIBPOINTERPROC)(size_t)wglGetProcAddress(
          "glVertexAttribPointer");
  glDisableVertexAttribArray =
      (PFNGLDISABLEVERTEXATTRIBARRAYPROC)(size_t)wglGetProcAddress(
          "glDisableVertexAttribArray");
  glCreateShader =
      (PFNGLCREATESHADERPROC)(size_t)wglGetProcAddress("glCreateShader");
  glShaderSource =
      (PFNGLSHADERSOURCEPROC)(size_t)wglGetProcAddress("glShaderSource");
  glCompileShader =
      (PFNGLCOMPILESHADERPROC)(size_t)wglGetProcAddress("glCompileShader");
  glGetShaderiv =
      (PFNGLGETSHADERIVPROC)(size_t)wglGetProcAddress("glGetShaderiv");
  glCreateProgram =
      (PFNGLCREATEPROGRAMPROC)(size_t)wglGetProcAddress("glCreateProgram");
  glAttachShader =
      (PFNGLATTACHSHADERPROC)(size_t)wglGetProcAddress("glAttachShader");
  glLinkProgram =
      (PFNGLLINKPROGRAMPROC)(size_t)wglGetProcAddress("glLinkProgram");
  glGetProgramiv =
      (PFNGLGETPROGRAMIVPROC)(size_t)wglGetProcAddress("glGetProgramiv");
  glDeleteShader =
      (PFNGLDELETESHADERPROC)(size_t)wglGetProcAddress("glDeleteShader");
  glGetAttribLocation = (PFNGLGETATTRIBLOCATIONPROC)(size_t)wglGetProcAddress(
      "glGetAttribLocation");
  glGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)(size_t)wglGetProcAddress(
      "glGetUniformLocation");
  glGenBuffers = (PFNGLGENBUFFERSPROC)(size_t)wglGetProcAddress("glGenBuffers");
  glDeleteProgram =
      (PFNGLDELETEPROGRAMPROC)(size_t)wglGetProcAddress("glDeleteProgram");
  glDeleteBuffers =
      (PFNGLDELETEBUFFERSPROC)(size_t)wglGetProcAddress("glDeleteBuffers");
#endif
  return UI_ERROR_NONE;
}
#endif

#if defined(HAS_GLES2_MOCK)
/**
 * @brief Mock OpenGL entry point `mock_glViewport`.
 * @param[in] x Viewport X origin.
 * @param[in] y Viewport Y origin.
 * @param[in] w Viewport width.
 * @param[in] h Viewport height.
 */
static void mock_glViewport(int x, int y, int w, int h) {
  int ux = x, uy = y, uw = w, uh = h;
  x = ux;
  y = uy;
  w = uw;
  h = uh;
}

/**
 * @brief Mock OpenGL entry point `mock_glClearColor`.
 * @param[in] r Red component.
 * @param[in] g Green component.
 * @param[in] b Blue component.
 * @param[in] a Alpha component.
 */
static void mock_glClearColor(float r, float g, float b, float a) {
  float ur = r, ug = g, ub = b, ua = a;
  r = ur;
  g = ug;
  b = ub;
  a = ua;
}

/**
 * @brief Mock OpenGL entry point `mock_glClear`.
 * @param[in] m Buffer bitmask.
 */
static void mock_glClear(unsigned int m) {
  unsigned int um = m;
  m = um;
}

#undef glViewport
#undef glClearColor
#undef glClear
/** @cond */
#define glViewport mock_glViewport
#define glClearColor mock_glClearColor
#define glClear mock_glClear
/** @endcond */
#endif /* HAS_GLES2_MOCK */

/**
 * @brief Initializes the GLES2 renderer state for the given window.
 * @param[in,out] backend Renderer backend handle.
 * @param[in] window_backend Window backend handle.
 * @param[in] window Window instance.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t gles2_init(struct ui_renderer_backend *backend,
                             struct ui_window_backend *window_backend,
                             struct ui_window *window) {
  struct gles2_renderer_data *data = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_window_backend *unused_wb;
  struct ui_window *unused_w;

  unused_wb = window_backend;
  unused_w = window;
  window_backend = unused_wb;
  window = unused_w;

  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_WIN32) || defined(__CYGWIN__)
  rc = load_gl_extensions();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
#endif

  data = (struct gles2_renderer_data *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct gles2_renderer_data));
  if (!data) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(data, 0, sizeof(struct gles2_renderer_data));
  data->viewport_width = 800.0f;
  data->viewport_height = 600.0f;
  data->a_position = -1;
  data->a_color = -1;
  data->a_texcoord = -1;
  data->u_resolution = -1;
  data->u_texture = -1;
  data->u_use_texture = -1;

  rc = ui_gles2_init_program_and_buffers(data);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(data);
    return rc;
  }

  backend->user_data = data;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys the GLES2 renderer backend internal state.
 * @param[in,out] backend Renderer backend handle.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t gles2_destroy(struct ui_renderer_backend *backend) {
  struct gles2_renderer_data *data;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_destroy_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (backend->user_data) {
    data = (struct gles2_renderer_data *)backend->user_data;
    backend->user_data = NULL;
    return ui_gles2_destroy_program_and_buffers(data);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Updates the active OpenGL viewport dimensions.
 * @param[in,out] backend Renderer backend handle.
 * @param[in] x Viewport X origin.
 * @param[in] y Viewport Y origin.
 * @param[in] width Viewport width.
 * @param[in] height Viewport height.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t gles2_set_viewport(struct ui_renderer_backend *backend, int x,
                                     int y, int width, int height) {
  struct gles2_renderer_data *data;
  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  data = (struct gles2_renderer_data *)backend->user_data;

  glViewport(x, y, width, height);
  data->viewport_width = (float)width;
  data->viewport_height = (float)height;

  return UI_ERROR_NONE;
}

/**
 * @brief Clears the active framebuffer color attachment.
 * @param[in,out] backend Renderer backend handle.
 * @param[in] color Clear RGBA color.
 * @return `UI_ERROR_NONE`.
 */
static ui_error_t gles2_clear(struct ui_renderer_backend *backend,
                              struct ui_color color) {
  struct ui_renderer_backend *unused_b;
  unused_b = backend;
  backend = unused_b;
  glClearColor(color.r, color.g, color.b, color.a);
  glClear(GL_COLOR_BUFFER_BIT);
  return UI_ERROR_NONE;
}

ui_error_t ui_renderer_gles2_create(struct ui_renderer_backend **out_backend) {
  struct ui_renderer_backend *backend;

  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  backend = (struct ui_renderer_backend *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_renderer_backend));
  if (!backend) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  backend->init = gles2_init;
  backend->destroy = gles2_destroy;
  backend->set_viewport = gles2_set_viewport;
  backend->clear = gles2_clear;
  backend->draw_rect = ui_gles2_draw_rect;
  backend->draw_border = ui_gles2_draw_border;
  backend->draw_triangles = ui_gles2_draw_triangles;
  backend->flush = ui_gles2_flush;
  backend->push_clip = ui_gles2_push_clip;
  backend->pop_clip = ui_gles2_pop_clip;
  backend->push_stencil_clip = ui_gles2_push_stencil_clip;
  backend->pop_stencil_clip = ui_gles2_pop_stencil_clip;
  backend->create_texture = ui_gles2_create_texture;
  backend->destroy_texture = ui_gles2_destroy_texture;
  backend->set_render_target = ui_gles2_set_render_target;
  backend->draw_texture = ui_gles2_draw_texture;
  backend->draw_text = ui_gles2_draw_text;
  backend->read_pixels = ui_gles2_read_pixels;
  backend->user_data = NULL;

  *out_backend = backend;
  return UI_ERROR_NONE;
}

ui_error_t ui_renderer_gles2_destroy(struct ui_renderer_backend *backend) {
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_destroy_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = gles2_destroy(backend);
  C_MULTIPLATFORM_FREE(backend);
  return rc;
}
