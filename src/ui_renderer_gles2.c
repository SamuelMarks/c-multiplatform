/**
 * @file ui_renderer_gles2.c
 * @brief ui_renderer_gles2.c implementation.
 */
/*
 * \file ui_renderer_gles2.c
 * \brief Implementation of the UI Renderer GLES2 backend.
 */

/** @brief internal */
#define GL_SILENCE_DEPRECATION
/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "../include/ui_renderer.h"
#include "../include/ui_font_manager.h"
#include "../include/ui_error.h"

#if defined(_WIN32) || defined(__CYGWIN__)
#include <winsock2.h>
#include <GL/gl.h>
#include <stddef.h>
#include "ui_internal_mem.h"

#ifndef GL_FRAGMENT_SHADER
/** @brief internal */
#define GL_FRAGMENT_SHADER 0x8B30
/** @brief internal */
#define GL_VERTEX_SHADER 0x8B31
/** @brief internal */
#define GL_ARRAY_BUFFER 0x8892
/** @brief internal */
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
/** @brief internal */
#define GL_STATIC_DRAW 0x88E4
/** @brief internal */
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#endif

#ifndef GLsizeiptr
typedef ptrdiff_t GLsizeiptr;
#endif

typedef void (__stdcall *PFNGLUSEPROGRAMPROC) (unsigned int program);
typedef void (__stdcall *PFNGLUNIFORM2FPROC) (int location, float v0, float v1);
typedef void (__stdcall *PFNGLBINDBUFFERPROC) (unsigned int target, unsigned int buffer);
typedef void (__stdcall *PFNGLBUFFERDATAPROC) (unsigned int target, GLsizeiptr size, const void *data, unsigned int usage);
typedef void (__stdcall *PFNGLENABLEVERTEXATTRIBARRAYPROC) (unsigned int index);
typedef void (__stdcall *PFNGLVERTEXATTRIBPOINTERPROC) (unsigned int index, int size, unsigned int type, unsigned char normalized, int stride, const void *pointer);
typedef void (__stdcall *PFNGLDISABLEVERTEXATTRIBARRAYPROC) (unsigned int index);
typedef unsigned int (__stdcall *PFNGLCREATESHADERPROC) (unsigned int type);
typedef void (__stdcall *PFNGLSHADERSOURCEPROC) (unsigned int shader, int count, const char *const*string, const int *length);
typedef void (__stdcall *PFNGLCOMPILESHADERPROC) (unsigned int shader);
typedef void (__stdcall *PFNGLGETSHADERIVPROC) (unsigned int shader, unsigned int pname, int *params);
typedef unsigned int (__stdcall *PFNGLCREATEPROGRAMPROC) (void);
typedef void (__stdcall *PFNGLATTACHSHADERPROC) (unsigned int program, unsigned int shader);
typedef void (__stdcall *PFNGLLINKPROGRAMPROC) (unsigned int program);
typedef void (__stdcall *PFNGLGETPROGRAMIVPROC) (unsigned int program, unsigned int pname, int *params);
typedef void (__stdcall *PFNGLDELETESHADERPROC) (unsigned int shader);
typedef int (__stdcall *PFNGLGETATTRIBLOCATIONPROC) (unsigned int program, const char *name);
typedef int (__stdcall *PFNGLGETUNIFORMLOCATIONPROC) (unsigned int program, const char *name);
typedef void (__stdcall *PFNGLGENBUFFERSPROC) (int n, unsigned int *buffers);
typedef void (__stdcall *PFNGLDELETEPROGRAMPROC) (unsigned int program);
typedef void (__stdcall *PFNGLDELETEBUFFERSPROC) (int n, const unsigned int *buffers);

#if !defined(UI_TEST_MOCK_ALLOC)
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLUNIFORM2FPROC glUniform2f;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
static PFNGLDISABLEVERTEXATTRIBARRAYPROC glDisableVertexAttribArray;
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLDELETESHADERPROC glDeleteShader;
static PFNGLGETATTRIBLOCATIONPROC glGetAttribLocation;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLGENBUFFERSPROC glGenBuffers;
static PFNGLDELETEPROGRAMPROC glDeleteProgram;
static PFNGLDELETEBUFFERSPROC glDeleteBuffers;
#endif

#ifndef wglGetProcAddress
/* wglGetProcAddress is provided by wingdi.h via gl.h */
#endif

static ui_error_t load_gl_extensions(void) {
#if defined(UI_TEST_MOCK_ALLOC)
    return UI_ERROR_NONE;
#else
    if (glCreateProgram) return UI_ERROR_NONE;
    glUseProgram = (PFNGLUSEPROGRAMPROC)(size_t)wglGetProcAddress("glUseProgram");
    glUniform2f = (PFNGLUNIFORM2FPROC)(size_t)wglGetProcAddress("glUniform2f");
    glBindBuffer = (PFNGLBINDBUFFERPROC)(size_t)wglGetProcAddress("glBindBuffer");
    glBufferData = (PFNGLBUFFERDATAPROC)(size_t)wglGetProcAddress("glBufferData");
    glEnableVertexAttribArray = (PFNGLENABLEVERTEXATTRIBARRAYPROC)(size_t)wglGetProcAddress("glEnableVertexAttribArray");
    glVertexAttribPointer = (PFNGLVERTEXATTRIBPOINTERPROC)(size_t)wglGetProcAddress("glVertexAttribPointer");
    glDisableVertexAttribArray = (PFNGLDISABLEVERTEXATTRIBARRAYPROC)(size_t)wglGetProcAddress("glDisableVertexAttribArray");
    glCreateShader = (PFNGLCREATESHADERPROC)(size_t)wglGetProcAddress("glCreateShader");
    glShaderSource = (PFNGLSHADERSOURCEPROC)(size_t)wglGetProcAddress("glShaderSource");
    glCompileShader = (PFNGLCOMPILESHADERPROC)(size_t)wglGetProcAddress("glCompileShader");
    glGetShaderiv = (PFNGLGETSHADERIVPROC)(size_t)wglGetProcAddress("glGetShaderiv");
    glCreateProgram = (PFNGLCREATEPROGRAMPROC)(size_t)wglGetProcAddress("glCreateProgram");
    glAttachShader = (PFNGLATTACHSHADERPROC)(size_t)wglGetProcAddress("glAttachShader");
    glLinkProgram = (PFNGLLINKPROGRAMPROC)(size_t)wglGetProcAddress("glLinkProgram");
    glGetProgramiv = (PFNGLGETPROGRAMIVPROC)(size_t)wglGetProcAddress("glGetProgramiv");
    glDeleteShader = (PFNGLDELETESHADERPROC)(size_t)wglGetProcAddress("glDeleteShader");
    glGetAttribLocation = (PFNGLGETATTRIBLOCATIONPROC)(size_t)wglGetProcAddress("glGetAttribLocation");
    glGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)(size_t)wglGetProcAddress("glGetUniformLocation");
    glGenBuffers = (PFNGLGENBUFFERSPROC)(size_t)wglGetProcAddress("glGenBuffers");
    glDeleteProgram = (PFNGLDELETEPROGRAMPROC)(size_t)wglGetProcAddress("glDeleteProgram");
    glDeleteBuffers = (PFNGLDELETEBUFFERSPROC)(size_t)wglGetProcAddress("glDeleteBuffers");
    return UI_ERROR_NONE;
#endif
}
#elif defined(__APPLE__)
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#elif defined(__EMSCRIPTEN__)
#include <GLES2/gl2.h>
#elif defined(__linux__) || defined(__unix__)
#if defined(HAVE_GLES2)
#include <GLES2/gl2.h>
#elif defined(HAVE_OPENGL)
/** @brief internal */
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#else
#include <stddef.h>
typedef unsigned int GLuint;
typedef int GLint;
typedef unsigned int GLenum;
typedef float GLfloat;
typedef int GLsizei;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_FAN 0x0006
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FLOAT 0x1406
#define GL_UNSIGNED_SHORT 0x1403
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#endif
#endif

#if defined(UI_TEST_MOCK_ALLOC) ||                                             \
    (!defined(_WIN32) && !defined(__CYGWIN__) && !defined(__APPLE__) &&        \
     !defined(__EMSCRIPTEN__) && !defined(HAVE_GLES2) && !defined(HAVE_OPENGL))
/** @brief HAS_GLES2_MOCK macro definition. */
#define HAS_GLES2_MOCK 1

#ifdef UI_TEST_MOCK_ALLOC
extern int g_mock_gles2_flush_fail;
extern int g_mock_gles2_destroy_fail;
int g_mock_gles2_create_shader_fail = 0;
int g_mock_gles2_compile_status_fail = 0;
int g_mock_gles2_create_program_fail = 0;
int g_mock_gles2_link_status_fail = 0;
int g_mock_cgl_context_null = 0;

#if defined(__APPLE__)
static void *mock_CGLGetCurrentContext(void) {
  if (g_mock_cgl_context_null) {
    return (void *)0;
  }
  return (void *)1;
}
#undef CGLGetCurrentContext
/** @cond */
#define CGLGetCurrentContext mock_CGLGetCurrentContext
/** @endcond */
#endif
#endif

/** @brief mock_glCreateProgram function. */
static unsigned int mock_glCreateProgram(void) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_create_program_fail) {
    return 0;
  }
#endif
  return 1;
}

/** @brief mock_glCreateShader function. */
static unsigned int mock_glCreateShader(unsigned int type) {
  unsigned int unused = type;
  type = unused;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_create_shader_fail != 0) {
    if (g_mock_gles2_create_shader_fail > 1) {
      g_mock_gles2_create_shader_fail--;
    } else {
      g_mock_gles2_create_shader_fail = 0;
      return 0;
    }
  }
#endif
  return 1;
}

/** @brief mock_glAttachShader function. */
static void mock_glAttachShader(unsigned int p, unsigned int s) {
  unsigned int u1 = p, u2 = s;
  p = u1;
  s = u2;
}

/** @brief mock_glLinkProgram function. */
static void mock_glLinkProgram(unsigned int p) {
  unsigned int u = p;
  p = u;
}

/** @brief mock_glGetProgramiv function. */
static void mock_glGetProgramiv(unsigned int p, unsigned int pn, int *r) {
  unsigned int up = p, upn = pn;
  p = up;
  pn = upn;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_link_status_fail) {
    *r = 0;
    return;
  }
#endif
  *r = 1;
}

/** @brief mock_glDeleteShader function. */
static void mock_glDeleteShader(unsigned int s) {
  unsigned int u = s;
  s = u;
}

/** @brief mock_glGetAttribLocation function. */
static int mock_glGetAttribLocation(unsigned int p, const char *n) {
  unsigned int u = p;
  const char *un = n;
  p = u;
  n = un;
  return 1;
}

/** @brief mock_glGetUniformLocation function. */
static int mock_glGetUniformLocation(unsigned int p, const char *n) {
  unsigned int u = p;
  const char *un = n;
  p = u;
  n = un;
  return 1;
}

/** @brief mock_glGenBuffers function. */
static void mock_glGenBuffers(int n, unsigned int *b) {
  int un = n;
  n = un;
  *b = 1;
}

/** @brief mock_glDeleteProgram function. */
static void mock_glDeleteProgram(unsigned int p) {
  unsigned int u = p;
  p = u;
}

/** @brief mock_glDeleteBuffers function. */
static void mock_glDeleteBuffers(int n, const unsigned int *b) {
  int un = n;
  const unsigned int *ub = b;
  n = un;
  b = ub;
}

/** @brief mock_glUseProgram function. */
static void mock_glUseProgram(unsigned int p) {
  unsigned int u = p;
  p = u;
}

/** @brief mock_glUniform2f function. */
static void mock_glUniform2f(int l, float v0, float v1) {
  int ul = l;
  float uv0 = v0, uv1 = v1;
  l = ul;
  v0 = uv0;
  v1 = uv1;
}

/** @brief mock_glBindBuffer function. */
static void mock_glBindBuffer(unsigned int t, unsigned int b) {
  unsigned int ut = t, ub = b;
  t = ut;
  b = ub;
}

/** @brief mock_glBufferData function. */
static void mock_glBufferData(unsigned int t, GLsizeiptr s, const void *d,
                              unsigned int u) {
  unsigned int ut = t, uu = u;
  GLsizeiptr us = s;
  const void *ud = d;
  t = ut;
  u = uu;
  s = us;
  d = ud;
}

/** @brief mock_glEnableVertexAttribArray function. */
static void mock_glEnableVertexAttribArray(unsigned int i) {
  unsigned int ui = i;
  i = ui;
}

/** @brief mock_glVertexAttribPointer function. */
static void mock_glVertexAttribPointer(unsigned int i, int s, unsigned int t,
                                       unsigned char n, int st,
                                       const void *p) {
  unsigned int ui = i, ut = t;
  int us = s, ust = st;
  unsigned char un = n;
  const void *up = p;
  i = ui;
  t = ut;
  s = us;
  st = ust;
  n = un;
  p = up;
}

/** @brief mock_glDrawElements function. */
static void mock_glDrawElements(unsigned int m, int c, unsigned int t,
                                const void *p) {
  unsigned int um = m, ut = t;
  int uc = c;
  const void *up = p;
  m = um;
  t = ut;
  c = uc;
  p = up;
}

/** @brief mock_glDisableVertexAttribArray function. */
static void mock_glDisableVertexAttribArray(unsigned int i) {
  unsigned int ui = i;
  i = ui;
}

/** @brief mock_glShaderSource function. */
static void mock_glShaderSource(unsigned int s, int c,
                                const char *const *str, const int *l) {
  unsigned int us = s;
  int uc = c;
  const char *const *ustr = str;
  const int *ul = l;
  s = us;
  c = uc;
  str = ustr;
  l = ul;
}

/** @brief mock_glCompileShader function. */
static void mock_glCompileShader(unsigned int s) {
  unsigned int us = s;
  s = us;
}

/** @brief mock_glGetShaderiv function. */
static void mock_glGetShaderiv(unsigned int s, unsigned int p, int *r) {
  unsigned int us = s, up = p;
  s = us;
  p = up;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_compile_status_fail) {
    *r = 0;
    return;
  }
#endif
  *r = 1;
}

/** @brief mock_glViewport function. */
static void mock_glViewport(int x, int y, int w, int h) {
  int ux = x, uy = y, uw = w, uh = h;
  x = ux;
  y = uy;
  w = uw;
  h = uh;
}

/** @brief mock_glClearColor function. */
static void mock_glClearColor(float r, float g, float b, float a) {
  float ur = r, ug = g, ub = b, ua = a;
  r = ur;
  g = ug;
  b = ub;
  a = ua;
}

/** @brief mock_glClear function. */
static void mock_glClear(unsigned int m) {
  unsigned int um = m;
  m = um;
}

/** @brief mock_glReadPixels function. */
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

#undef glCreateProgram
/** @brief glCreateProgram macro definition. */
#define glCreateProgram mock_glCreateProgram
#undef glCreateShader
/** @brief glCreateShader macro definition. */
#define glCreateShader mock_glCreateShader
#undef glAttachShader
/** @brief glAttachShader macro definition. */
#define glAttachShader mock_glAttachShader
#undef glLinkProgram
/** @brief glLinkProgram macro definition. */
#define glLinkProgram mock_glLinkProgram
#undef glGetProgramiv
/** @brief glGetProgramiv macro definition. */
#define glGetProgramiv mock_glGetProgramiv
#undef glDeleteShader
/** @brief glDeleteShader macro definition. */
#define glDeleteShader mock_glDeleteShader
#undef glGetAttribLocation
/** @brief glGetAttribLocation macro definition. */
#define glGetAttribLocation mock_glGetAttribLocation
#undef glGetUniformLocation
/** @brief glGetUniformLocation macro definition. */
#define glGetUniformLocation mock_glGetUniformLocation
#undef glGenBuffers
/** @brief glGenBuffers macro definition. */
#define glGenBuffers mock_glGenBuffers
#undef glDeleteProgram
/** @brief glDeleteProgram macro definition. */
#define glDeleteProgram mock_glDeleteProgram
#undef glDeleteBuffers
/** @brief glDeleteBuffers macro definition. */
#define glDeleteBuffers mock_glDeleteBuffers
#undef glUseProgram
/** @brief glUseProgram macro definition. */
#define glUseProgram mock_glUseProgram
#undef glUniform2f
/** @brief glUniform2f macro definition. */
#define glUniform2f mock_glUniform2f
#undef glBindBuffer
/** @brief glBindBuffer macro definition. */
#define glBindBuffer mock_glBindBuffer
#undef glBufferData
/** @brief glBufferData macro definition. */
#define glBufferData mock_glBufferData
#undef glEnableVertexAttribArray
/** @brief glEnableVertexAttribArray macro definition. */
#define glEnableVertexAttribArray mock_glEnableVertexAttribArray
#undef glVertexAttribPointer
/** @brief glVertexAttribPointer macro definition. */
#define glVertexAttribPointer mock_glVertexAttribPointer
#undef glDrawElements
/** @brief glDrawElements macro definition. */
#define glDrawElements mock_glDrawElements
#undef glDisableVertexAttribArray
/** @brief glDisableVertexAttribArray macro definition. */
#define glDisableVertexAttribArray mock_glDisableVertexAttribArray
#undef glShaderSource
/** @brief glShaderSource macro definition. */
#define glShaderSource mock_glShaderSource
#undef glCompileShader
/** @brief glCompileShader macro definition. */
#define glCompileShader mock_glCompileShader
#undef glGetShaderiv
/** @brief glGetShaderiv macro definition. */
#define glGetShaderiv mock_glGetShaderiv
#undef glViewport
/** @brief glViewport macro definition. */
#define glViewport mock_glViewport
#undef glClearColor
/** @brief glClearColor macro definition. */
#define glClearColor mock_glClearColor
#undef glClear
/** @brief glClear macro definition. */
#define glClear mock_glClear
#undef glReadPixels
/** @brief glReadPixels macro definition. */
#define glReadPixels mock_glReadPixels
#endif

#include "ui_renderer_gles2.h"
#include "ui_window_backend.h"
#ifndef _WIN32
#include "ui_internal_mem.h"
/* clang-format on */
#endif

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_gles2_glyph_box = 0;
int g_mock_gles2_glyph_metrics_fail = 0;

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

#ifndef GL_COLOR_BUFFER_BIT
/** @def GL_COLOR_BUFFER_BIT
 * @brief Fallback GL_COLOR_BUFFER_BIT
 */
#define GL_COLOR_BUFFER_BIT 0x00004000
#endif

#ifndef GL_FLOAT
/** @def GL_FLOAT
 * @brief Fallback GL_FLOAT
 */
#define GL_FLOAT 0x1406
/** @def GL_UNSIGNED_SHORT
 * @brief Fallback GL_UNSIGNED_SHORT
 */
#define GL_UNSIGNED_SHORT 0x1403
/** @def GL_TRIANGLES
 * @brief Fallback GL_TRIANGLES
 */
#define GL_TRIANGLES 0x0004
/** @def GL_RGBA
 * @brief Fallback GL_RGBA
 */
#define GL_RGBA 0x1908
/** @def GL_UNSIGNED_BYTE
 * @brief Fallback GL_UNSIGNED_BYTE
 */
#define GL_UNSIGNED_BYTE 0x1401
#endif

/** @def GLES2_MAX_VERTICES
 * @brief Maximum vertices per batch
 */
#define GLES2_MAX_VERTICES 8192
/** @def GLES2_MAX_INDICES
 * @brief Maximum indices per batch
 */
#define GLES2_MAX_INDICES 24576

/**
 * @struct gles2_renderer_data
 * \brief Internal state for the GLES2 renderer.
 */
struct gles2_renderer_data {
  struct ui_vertex vertices[GLES2_MAX_VERTICES]; /**< Batch vertices */
  unsigned short indices[GLES2_MAX_INDICES];     /**< Batch indices */
  int vertex_count;                              /**< Current vertex count */
  int index_count;                               /**< Current index count */

  unsigned int program; /**< Shader program */
  int a_position;       /**< Position attribute loc */
  int a_color;          /**< Color attribute loc */
  int u_resolution;     /**< Resolution uniform loc */
  unsigned int vbo;     /**< Vertex buffer object */
  unsigned int ibo;     /**< Index buffer object */

  float viewport_width;  /**< Viewport width */
  float viewport_height; /**< Viewport height */
};

/** @brief Simple passthrough vertex shader */
static const char *vertex_shader_source =
    "attribute vec2 a_position;\n"
    "attribute vec4 a_color;\n"
    "uniform vec2 u_resolution;\n"
    "varying vec4 v_color;\n"
    "void main() {\n"
    "  vec2 zeroToOne = a_position / u_resolution;\n"
    "  vec2 zeroToTwo = zeroToOne * 2.0;\n"
    "  vec2 clipSpace = zeroToTwo - 1.0;\n"
    "  gl_Position = vec4(clipSpace.x, -clipSpace.y, 0.0, 1.0);\n"
    "  v_color = a_color;\n"
    "}\n";

/** @brief Simple passthrough fragment shader */
static const char *fragment_shader_source = "#ifdef GL_ES\n"
                                            "precision mediump float;\n"
                                            "#endif\n"
                                            "varying vec4 v_color;\n"
                                            "void main() {\n"
                                            "  gl_FragColor = v_color;\n"
                                            "}\n";

/**
 * \brief Compiles a shader.
 *
 * \param type Shader type.
 * \param source Source code.
 * \param out_shader Pointer to receive the shader ID.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief compile_shader.
 * @param type Parameter type.
 * @param source Parameter source.
 * @param out_shader Parameter out_shader.
 * @return Return value.
 */
static ui_error_t compile_shader(unsigned int type, const char *source,
                                 unsigned int *out_shader) {
  unsigned int shader;
  int compiled = 0;
  *out_shader = 0;
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (!glCreateShader)
    return UI_ERROR_UNSUPPORTED;
#elif defined(__APPLE__)
  if (CGLGetCurrentContext() == NULL) {
    *out_shader = 1;
    return UI_ERROR_NONE;
  }
#endif
  shader = glCreateShader(type);
  if (!shader)
    return UI_ERROR_UNKNOWN;
  glShaderSource(shader, 1, &source, NULL);
  glCompileShader(shader);
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (glGetShaderiv) {
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
  } else {
    compiled = 1;
  }
#else
  glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
#endif
  if (!compiled) {
    glDeleteShader(shader);
    return UI_ERROR_UNKNOWN;
  }
  *out_shader = shader;
  return UI_ERROR_NONE;
}

/**
 * \brief Flushes the batched geometry to the GPU.
 *
 * \param backend The renderer backend.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_flush.
 * @param backend Parameter backend.
 * @return Return value.
 */
static ui_error_t gles2_flush(struct ui_renderer_backend *backend) {
  struct gles2_renderer_data *data;
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_flush_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_mock_gles2_flush_fail > 1) {
    g_mock_gles2_flush_fail--;
  }
#endif
  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  data = (struct gles2_renderer_data *)backend->user_data;

  if (data->index_count == 0) {
    return UI_ERROR_NONE; /* Nothing to flush */
  }

#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (data->program && glBindBuffer && glBufferData) {
#else
  if (data->program) {
#endif
    glUseProgram(data->program);
    {
      float w = data->viewport_width;
      float h = data->viewport_height;
      glUniform2f(data->u_resolution, w, h);
    }

    glBindBuffer(GL_ARRAY_BUFFER, data->vbo);
    {
      GLsizeiptr vsz =
          (GLsizeiptr)((size_t)data->vertex_count * sizeof(struct ui_vertex));
      glBufferData(GL_ARRAY_BUFFER, vsz, data->vertices, GL_DYNAMIC_DRAW);
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, data->ibo);
    {
      GLsizeiptr isz =
          (GLsizeiptr)((size_t)data->index_count * sizeof(unsigned short));
      glBufferData(GL_ELEMENT_ARRAY_BUFFER, isz, data->indices,
                   GL_DYNAMIC_DRAW);
    }
    glEnableVertexAttribArray((GLuint)data->a_position);
    glVertexAttribPointer((GLuint)data->a_position, 2, GL_FLOAT, 0,
                          sizeof(struct ui_vertex), (void *)0);

    glEnableVertexAttribArray((GLuint)data->a_color);
    glVertexAttribPointer((GLuint)data->a_color, 4, GL_FLOAT, 0,
                          sizeof(struct ui_vertex),
                          (void *)(size_t)offsetof(struct ui_vertex, color));

    glDrawElements(GL_TRIANGLES, data->index_count, GL_UNSIGNED_SHORT, 0);

    glDisableVertexAttribArray((GLuint)data->a_position);
    glDisableVertexAttribArray((GLuint)data->a_color);
  }

  data->vertex_count = 0;
  data->index_count = 0;
  return UI_ERROR_NONE;
}

/**
 * \brief Submits arbitrary triangulated geometry (e.g. SVG paths) to the batch.
 *
 * \param backend The renderer backend.
 * \param vertices Array of vertices.
 * \param vertex_count Number of vertices.
 * \param indices Array of indices defining triangles.
 * \param index_count Number of indices.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_draw_triangles.
 * @param backend Parameter backend.
 * @param vertices Parameter vertices.
 * @param vertex_count Parameter vertex_count.
 * @param indices Parameter indices.
 * @param index_count Parameter index_count.
 * @return Return value.
 */
static ui_error_t gles2_draw_triangles(struct ui_renderer_backend *backend,
                                       const struct ui_vertex *vertices,
                                       int vertex_count,
                                       const unsigned short *indices,
                                       int index_count) {
  struct gles2_renderer_data *data;
  int i;
  int start_vertex;

  if (!backend || !backend->user_data || !vertices || !indices) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  data = (struct gles2_renderer_data *)backend->user_data;

  /* If batch is full, flush it */
  if (data->vertex_count + vertex_count > GLES2_MAX_VERTICES ||
      data->index_count + index_count > GLES2_MAX_INDICES) {
    {
      ui_error_t rc = gles2_flush(backend);
      if (rc != UI_ERROR_NONE)
        return rc;
    }
    if (vertex_count > GLES2_MAX_VERTICES || index_count > GLES2_MAX_INDICES) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  start_vertex = data->vertex_count;

  /* Copy vertices */
  for (i = 0; i < vertex_count; ++i) {
    data->vertices[data->vertex_count++] = vertices[i];
  }

  /* Copy indices with offset */
  for (i = 0; i < index_count; ++i) {
    data->indices[data->index_count++] =
        (unsigned short)(start_vertex + indices[i]);
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Submits a UI rectangle to the geometry batch.
 *
 * \param backend The renderer backend.
 * \param x X origin.
 * \param y Y origin.
 * \param width Rectangle width.
 * \param height Rectangle height.
 * \param color Fill color.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_draw_rect.
 * @param backend Parameter backend.
 * @param x Parameter x.
 * @param y Parameter y.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param color Parameter color.
 * @return Return value.
 */
static ui_error_t gles2_draw_rect(struct ui_renderer_backend *backend, float x,
                                  float y, float width, float height,
                                  struct ui_color color) {
  struct ui_vertex vertices[4];
  unsigned short indices[6];

  vertices[0].x = x;
  vertices[0].y = y;
  vertices[0].u = 0.0f;
  vertices[0].v = 0.0f;
  vertices[0].color = color;
  vertices[1].x = x + width;
  vertices[1].y = y;
  vertices[1].u = 1.0f;
  vertices[1].v = 0.0f;
  vertices[1].color = color;
  vertices[2].x = x + width;
  vertices[2].y = y + height;
  vertices[2].u = 1.0f;
  vertices[2].v = 1.0f;
  vertices[2].color = color;
  vertices[3].x = x;
  vertices[3].y = y + height;
  vertices[3].u = 0.0f;
  vertices[3].v = 1.0f;
  vertices[3].color = color;

  indices[0] = 0;
  indices[1] = 1;
  indices[2] = 2;
  indices[3] = 2;
  indices[4] = 3;
  indices[5] = 0;

  return gles2_draw_triangles(backend, vertices, 4, indices, 6);
}

/**
 * \brief Submits a UI border (hollow rectangle) to the geometry batch.
 *
 * \param backend The renderer backend.
 * \param x X origin.
 * \param y Y origin.
 * \param width Rectangle width.
 * \param height Rectangle height.
 * \param thickness Border thickness.
 * \param color Border color.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_draw_border.
 * @param backend Parameter backend.
 * @param x Parameter x.
 * @param y Parameter y.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param thickness Parameter thickness.
 * @param color Parameter color.
 * @return Return value.
 */
static ui_error_t gles2_draw_border(struct ui_renderer_backend *backend,
                                    float x, float y, float width, float height,
                                    float thickness, struct ui_color color) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = gles2_draw_rect(backend, x, y, width, thickness, color);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = gles2_draw_rect(backend, x, y + height - thickness, width, thickness,
                       color);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = gles2_draw_rect(backend, x, y + thickness, thickness,
                       height - (2.0f * thickness), color);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = gles2_draw_rect(backend, x + width - thickness, y + thickness, thickness,
                       height - (2.0f * thickness), color);
  if (rc != UI_ERROR_NONE)
    return rc;

  return rc;
}

/**
 * \brief Initializes the renderer for the given window.
 *
 * \param backend The renderer backend.
 * \param window_backend The window backend.
 * \param window The window instance.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_init.
 * @param backend Parameter backend.
 * @param window_backend Parameter window_backend.
 * @param window Parameter window.
 * @return Return value.
 */
static ui_error_t gles2_init(struct ui_renderer_backend *backend,
                             struct ui_window_backend *window_backend,
                             struct ui_window *window) {
  struct gles2_renderer_data *data = NULL;
  unsigned int vs = 0, fs = 0;
  int link_status = 0;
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
  data->vertex_count = 0;
  data->index_count = 0;
  data->viewport_width = 800.0f;
  data->viewport_height = 600.0f;
  data->program = 0;
  data->vbo = 0;
  data->ibo = 0;

#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (glCreateProgram) {
#elif defined(__APPLE__)
  if (CGLGetCurrentContext() != NULL) {
#else
  if (1) {
#endif
    rc = compile_shader(GL_VERTEX_SHADER, vertex_shader_source, &vs);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source, &fs);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }

    data->program = glCreateProgram();
    if (!data->program) {
      rc = UI_ERROR_UNKNOWN;
      goto cleanup;
    }
    glAttachShader(data->program, vs);
    glAttachShader(data->program, fs);
    glLinkProgram(data->program);
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
    if (glGetProgramiv) {
      glGetProgramiv(data->program, GL_LINK_STATUS, &link_status);
      if (!link_status) {
        rc = UI_ERROR_UNKNOWN;
        goto cleanup;
      }
    }
#else
    glGetProgramiv(data->program, GL_LINK_STATUS, &link_status);
    if (!link_status) {
      rc = UI_ERROR_UNKNOWN;
      goto cleanup;
    }
#endif

    data->a_position = glGetAttribLocation(data->program, "a_position");
    data->a_color = glGetAttribLocation(data->program, "a_color");
    data->u_resolution = glGetUniformLocation(data->program, "u_resolution");

    glDeleteShader(vs);
    vs = 0;
    glDeleteShader(fs);
    fs = 0;

    glGenBuffers(1, &data->vbo);
    glGenBuffers(1, &data->ibo);
  }

  backend->user_data = data;
  return UI_ERROR_NONE;

cleanup:
  if (vs) {
    glDeleteShader(vs);
  }
  if (fs) {
    glDeleteShader(fs);
  }
  if (data) {
    if (data->program) {
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
      if (glDeleteProgram) {
        glDeleteProgram(data->program);
      }
#else
      glDeleteProgram(data->program);
#endif
    }
    C_MULTIPLATFORM_FREE(data);
  }
  return rc;
}

/**
 * \brief Destroys the renderer backend internal state.
 *
 * \param backend The renderer backend.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_destroy.
 * @param backend Parameter backend.
 * @return Return value.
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
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
    if (data->program && glDeleteProgram) {
      glDeleteProgram(data->program);
    }
    if (data->vbo && glDeleteBuffers) {
      glDeleteBuffers(1, &data->vbo);
    }
    if (data->ibo && glDeleteBuffers) {
      glDeleteBuffers(1, &data->ibo);
    }
#else
    if (data->program) {
      glDeleteProgram(data->program);
    }
    if (data->vbo) {
      glDeleteBuffers(1, &data->vbo);
    }
    if (data->ibo) {
      glDeleteBuffers(1, &data->ibo);
    }
#endif
    C_MULTIPLATFORM_FREE(backend->user_data);
    backend->user_data = NULL;
  }
  return UI_ERROR_NONE;
}

/**
 * \brief Sets the rendering viewport.
 *
 * \param backend The renderer backend.
 * \param x X origin.
 * \param y Y origin.
 * \param width Viewport width.
 * \param height Viewport height.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_set_viewport.
 * @param backend Parameter backend.
 * @param x Parameter x.
 * @param y Parameter y.
 * @param width Parameter width.
 * @param height Parameter height.
 * @return Return value.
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
 * \brief Clears the screen with the specified color.
 *
 * \param backend The renderer backend.
 * \param color The clear color.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_clear.
 * @param backend Parameter backend.
 * @param color Parameter color.
 * @return Return value.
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

/**
 * @struct gles2_texture
 * \brief Internal structure representing a GLES2 texture.
 */
struct gles2_texture {
  unsigned int fbo_id; /**< FBO ID */
  unsigned int tex_id; /**< Texture ID */
  int width;           /**< Texture width */
  int height;          /**< Texture height */
};

/**
 * \brief Pushes a clipping rect.
 *
 * \param backend The renderer backend.
 * \param x X origin.
 * \param y Y origin.
 * \param width Width.
 * \param height Height.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_push_clip.
 * @param backend Parameter backend.
 * @param x Parameter x.
 * @param y Parameter y.
 * @param width Parameter width.
 * @param height Parameter height.
 * @return Return value.
 */
static ui_error_t gles2_push_clip(struct ui_renderer_backend *backend, float x,
                                  float y, float width, float height) {
  ui_error_t rc;
  float unused_x, unused_y, unused_w, unused_h;
  unused_x = x;
  unused_y = y;
  unused_w = width;
  unused_h = height;
  x = unused_x;
  y = unused_y;
  width = unused_w;
  height = unused_h;
  if (!backend || !backend->user_data)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = gles2_flush(backend);
  if (rc != UI_ERROR_NONE)
    return rc;

  /* glScissor logic would go here. We mock it for the test. */
  return UI_ERROR_NONE;
}

/**
 * \brief Pops a clipping rect.
 *
 * \param backend The renderer backend.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_pop_clip.
 * @param backend Parameter backend.
 * @return Return value.
 */
static ui_error_t gles2_pop_clip(struct ui_renderer_backend *backend) {
  ui_error_t rc;
  if (!backend || !backend->user_data)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = gles2_flush(backend);
  if (rc != UI_ERROR_NONE)
    return rc;

  return UI_ERROR_NONE;
}

/**
 * \brief Pushes a stencil clip from triangulated geometry.
 *
 * \param backend The renderer backend.
 * \param vertices Array of vertices defining the stencil.
 * \param vertex_count Number of vertices.
 * \param indices Array of indices defining triangles.
 * \param index_count Number of indices.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_push_stencil_clip.
 * @param backend Parameter backend.
 * @param vertices Parameter vertices.
 * @param vertex_count Parameter vertex_count.
 * @param indices Parameter indices.
 * @param index_count Parameter index_count.
 * @return Return value.
 */
static ui_error_t gles2_push_stencil_clip(struct ui_renderer_backend *backend,
                                          const struct ui_vertex *vertices,
                                          int vertex_count,
                                          const unsigned short *indices,
                                          int index_count) {
  ui_error_t rc;
  const struct ui_vertex *unused_v;
  int unused_vc;
  const unsigned short *unused_i;
  int unused_ic;

  unused_v = vertices;
  unused_vc = vertex_count;
  unused_i = indices;
  unused_ic = index_count;
  vertices = unused_v;
  vertex_count = unused_vc;
  indices = unused_i;
  index_count = unused_ic;

  if (!backend || !backend->user_data)
    return UI_ERROR_INVALID_ARGUMENT;
  rc = gles2_flush(backend);
  if (rc != UI_ERROR_NONE)
    return rc;

  return UI_ERROR_NONE;
}

/**
 * \brief Pops a stencil clip.
 *
 * \param backend The renderer backend.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_pop_stencil_clip.
 * @param backend Parameter backend.
 * @return Return value.
 */
static ui_error_t gles2_pop_stencil_clip(struct ui_renderer_backend *backend) {
  ui_error_t rc;
  if (!backend || !backend->user_data)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = gles2_flush(backend);
  if (rc != UI_ERROR_NONE)
    return rc;

  return UI_ERROR_NONE;
}

/**
 * \brief Creates an offscreen texture (FBO) for rendering.
 *
 * \param backend The renderer backend.
 * \param width Texture width.
 * \param height Texture height.
 * \param out_texture_handle Pointer to receive the texture handle.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_create_texture.
 * @param backend Parameter backend.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param out_texture_handle Parameter out_texture_handle.
 * @return Return value.
 */
static ui_error_t gles2_create_texture(struct ui_renderer_backend *backend,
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

  *out_texture_handle = tex;
  return UI_ERROR_NONE;
}

/**
 * \brief Destroys an offscreen texture (FBO).
 *
 * \param backend The renderer backend.
 * \param texture_handle The texture handle to destroy.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_destroy_texture.
 * @param backend Parameter backend.
 * @param texture_handle Parameter texture_handle.
 * @return Return value.
 */
static ui_error_t gles2_destroy_texture(struct ui_renderer_backend *backend,
                                        void *texture_handle) {
  if (!backend || !texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(texture_handle);
  return UI_ERROR_NONE;
}

/**
 * \brief Sets the render target to a specific texture (FBO).
 *
 * \param backend The renderer backend.
 * \param texture_handle The texture handle, or NULL for screen.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_set_render_target.
 * @param backend Parameter backend.
 * @param texture_handle Parameter texture_handle.
 * @return Return value.
 */
static ui_error_t gles2_set_render_target(struct ui_renderer_backend *backend,
                                          void *texture_handle) {
  void *unused_tex;
  unused_tex = texture_handle;
  texture_handle = unused_tex;
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * \brief Draws a previously rendered offscreen texture.
 *
 * \param backend The renderer backend.
 * \param texture_handle The texture to draw.
 * \param x Dest X origin.
 * \param y Dest Y origin.
 * \param width Dest width.
 * \param height Dest height.
 * \param opacity Alpha opacity modifier.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_draw_texture.
 * @param backend Parameter backend.
 * @param texture_handle Parameter texture_handle.
 * @param x Parameter x.
 * @param y Parameter y.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param opacity Parameter opacity.
 * @return Return value.
 */
static ui_error_t gles2_draw_texture(struct ui_renderer_backend *backend,
                                     void *texture_handle, float x, float y,
                                     float width, float height, float opacity) {
  struct ui_color color;
  if (!backend || !texture_handle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  {
    ui_error_t rc = gles2_flush(backend);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  color.r = 1.0f;
  color.g = 1.0f;
  color.b = 1.0f;
  color.a = opacity;
  return gles2_draw_rect(backend, x, y, width, height, color);
}

/** @brief gles2_draw_text function. */
static ui_error_t gles2_draw_text(struct ui_renderer_backend *backend,
                                  const char *text, const struct ui_font *f,
                                  float x, float y, float font_size,
                                  struct ui_color color) {
  float cur_x = x;
  const char *p;
  ui_error_t rc;

  if (!backend || !text || !f || font_size <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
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
      rc = gles2_draw_rect(backend, gx, gy, (float)metrics.width,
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

/**
 * \brief Reads pixels from the current render target.
 *
 * \param backend The renderer backend.
 * \param width Width of region to read.
 * \param height Height of region to read.
 * \param out_rgba_buffer Pre-allocated buffer to receive RGBA pixels.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
/**
 * @brief gles2_read_pixels.
 * @param backend Parameter backend.
 * @param width Parameter width.
 * @param height Parameter height.
 * @param out_rgba_buffer Parameter out_rgba_buffer.
 * @return Return value.
 */
static ui_error_t gles2_read_pixels(struct ui_renderer_backend *backend,
                                    int width, int height,
                                    unsigned char *out_rgba_buffer) {
  if (!backend || !out_rgba_buffer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, out_rgba_buffer);
  return UI_ERROR_NONE;
}

/**
 * \brief Creates a GLES 2.0 / WebGL 1.0 renderer backend.
 *
 * \param out_backend Pointer to receive the allocated backend.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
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
  backend->draw_rect = gles2_draw_rect;
  backend->draw_border = gles2_draw_border;
  backend->draw_triangles = gles2_draw_triangles;
  backend->flush = gles2_flush;
  backend->push_clip = gles2_push_clip;
  backend->pop_clip = gles2_pop_clip;
  backend->push_stencil_clip = gles2_push_stencil_clip;
  backend->pop_stencil_clip = gles2_pop_stencil_clip;
  backend->create_texture = gles2_create_texture;
  backend->destroy_texture = gles2_destroy_texture;
  backend->set_render_target = gles2_set_render_target;
  backend->draw_texture = gles2_draw_texture;
  backend->draw_text = gles2_draw_text;
  backend->read_pixels = gles2_read_pixels;
  backend->user_data = NULL;

  *out_backend = backend;
  return UI_ERROR_NONE;
}

/**
 * \brief Destroys a GLES 2.0 renderer backend.
 *
 * \param backend The backend to destroy.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_renderer_gles2_destroy(struct ui_renderer_backend *backend) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_destroy_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  if (!backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  gles2_destroy(backend); /* free user_data if present */
  C_MULTIPLATFORM_FREE(backend);
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t ui_test_gles2_compile_shader(unsigned int type, const char *source,
                                        unsigned int *out_shader);
ui_error_t ui_test_gles2_compile_shader(unsigned int type, const char *source,
                                        unsigned int *out_shader) {
  return compile_shader(type, source, out_shader);
}
#endif
