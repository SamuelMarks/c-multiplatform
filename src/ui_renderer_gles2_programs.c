/**
 * @file ui_renderer_gles2_programs.c
 * @brief GLES2 GLSL shader compilation, program linking, uniform caching, and
 * buffer lifecycle.
 */

/* clang-format off */
#include "ui_renderer_gles2_internal.h"
/* clang-format on */

#if defined(HAS_GLES2_MOCK)

#ifdef UI_TEST_MOCK_ALLOC
int g_mock_gles2_create_shader_fail = 0;
int g_mock_gles2_compile_status_fail = 0;
int g_mock_gles2_create_program_fail = 0;
int g_mock_gles2_link_status_fail = 0;
int g_mock_cgl_context_null = 0;

#if defined(__APPLE__)
/**
 * @brief Mock CGL context query allowing tests to simulate headless no-context.
 * @return Non-NULL synthetic context unless `g_mock_cgl_context_null` is set.
 */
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

/**
 * @brief Mock OpenGL entry point `mock_glCreateProgram`.
 * @return Mock GL program ID (`unsigned int`).
 */
static unsigned int mock_glCreateProgram(void) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_mock_gles2_create_program_fail) {
    return 0;
  }
#endif
  return 1;
}

/**
 * @brief Mock OpenGL entry point `mock_glCreateShader`.
 * @param[in] type Shader stage token.
 * @return Mock GL shader ID (`unsigned int`).
 */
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

/**
 * @brief Mock OpenGL entry point `mock_glShaderSource`.
 * @param[in] s Shader ID.
 * @param[in] c String count.
 * @param[in] str Source strings.
 * @param[in] l Optional string lengths.
 */
static void mock_glShaderSource(unsigned int s, int c, const char *const *str,
                                const int *l) {
  unsigned int us = s;
  int uc = c;
  const char *const *ustr = str;
  const int *ul = l;
  s = us;
  c = uc;
  str = ustr;
  l = ul;
}

/**
 * @brief Mock OpenGL entry point `mock_glCompileShader`.
 * @param[in] s Shader ID.
 */
static void mock_glCompileShader(unsigned int s) {
  unsigned int us = s;
  s = us;
}

/**
 * @brief Mock OpenGL entry point `mock_glGetShaderiv`.
 * @param[in] s Shader ID.
 * @param[in] p Parameter token.
 * @param[out] r Output integer parameter.
 */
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

/**
 * @brief Mock OpenGL entry point `mock_glAttachShader`.
 * @param[in] p Program ID.
 * @param[in] s Shader ID.
 */
static void mock_glAttachShader(unsigned int p, unsigned int s) {
  unsigned int u1 = p, u2 = s;
  p = u1;
  s = u2;
}

/**
 * @brief Mock OpenGL entry point `mock_glLinkProgram`.
 * @param[in] p Program ID.
 */
static void mock_glLinkProgram(unsigned int p) {
  unsigned int u = p;
  p = u;
}

/**
 * @brief Mock OpenGL entry point `mock_glGetProgramiv`.
 * @param[in] p Program ID.
 * @param[in] pn Parameter token.
 * @param[out] r Output integer parameter.
 */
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

/**
 * @brief Mock OpenGL entry point `mock_glDeleteShader`.
 * @param[in] s Shader ID.
 */
static void mock_glDeleteShader(unsigned int s) {
  unsigned int u = s;
  s = u;
}

/**
 * @brief Mock OpenGL entry point `mock_glGetAttribLocation`.
 * @param[in] p Program ID.
 * @param[in] n Attribute name.
 * @return Mock attribute location (`1`).
 */
static int mock_glGetAttribLocation(unsigned int p, const char *n) {
  unsigned int u = p;
  const char *un = n;
  p = u;
  n = un;
  return 1;
}

/**
 * @brief Mock OpenGL entry point `mock_glGetUniformLocation`.
 * @param[in] p Program ID.
 * @param[in] n Uniform name.
 * @return Mock uniform location (`1`).
 */
static int mock_glGetUniformLocation(unsigned int p, const char *n) {
  unsigned int u = p;
  const char *un = n;
  p = u;
  n = un;
  return 1;
}

/**
 * @brief Mock OpenGL entry point `mock_glGenBuffers`.
 * @param[in] n Number of buffers.
 * @param[out] b Output buffer IDs.
 */
static void mock_glGenBuffers(int n, unsigned int *b) {
  int un = n;
  n = un;
  *b = 1;
}

/**
 * @brief Mock OpenGL entry point `mock_glDeleteProgram`.
 * @param[in] p Program ID.
 */
static void mock_glDeleteProgram(unsigned int p) {
  unsigned int u = p;
  p = u;
}

/**
 * @brief Mock OpenGL entry point `mock_glDeleteBuffers`.
 * @param[in] n Number of buffers.
 * @param[in] b Buffer ID array.
 */
static void mock_glDeleteBuffers(int n, const unsigned int *b) {
  int un = n;
  const unsigned int *ub = b;
  n = un;
  b = ub;
}

/**
 * @brief Mock OpenGL entry point `mock_glDeleteTextures`.
 * @param[in] n Number of textures.
 * @param[in] t Texture ID array.
 */
static void mock_glDeleteTextures(int n, const unsigned int *t) {
  int un = n;
  const unsigned int *ut = t;
  n = un;
  t = ut;
}

#undef glCreateProgram
#undef glCreateShader
#undef glShaderSource
#undef glCompileShader
#undef glGetShaderiv
#undef glAttachShader
#undef glLinkProgram
#undef glGetProgramiv
#undef glDeleteShader
#undef glGetAttribLocation
#undef glGetUniformLocation
#undef glGenBuffers
#undef glDeleteProgram
#undef glDeleteBuffers
#undef glDeleteTextures
/** @cond */
#define glCreateProgram mock_glCreateProgram
#define glCreateShader mock_glCreateShader
#define glShaderSource mock_glShaderSource
#define glCompileShader mock_glCompileShader
#define glGetShaderiv mock_glGetShaderiv
#define glAttachShader mock_glAttachShader
#define glLinkProgram mock_glLinkProgram
#define glGetProgramiv mock_glGetProgramiv
#define glDeleteShader mock_glDeleteShader
#define glGetAttribLocation mock_glGetAttribLocation
#define glGetUniformLocation mock_glGetUniformLocation
#define glGenBuffers mock_glGenBuffers
#define glDeleteProgram mock_glDeleteProgram
#define glDeleteBuffers mock_glDeleteBuffers
#define glDeleteTextures mock_glDeleteTextures
/** @endcond */
#endif /* HAS_GLES2_MOCK */

/** @brief 2D clip-space vertex shader supporting vertex color and UVs. */
static const char *g_vertex_shader_source =
    "attribute vec2 a_position;\n"
    "attribute vec2 a_texcoord;\n"
    "attribute vec4 a_color;\n"
    "uniform vec2 u_resolution;\n"
    "varying vec4 v_color;\n"
    "varying vec2 v_texcoord;\n"
    "void main() {\n"
    "  vec2 zeroToOne = a_position / u_resolution;\n"
    "  vec2 zeroToTwo = zeroToOne * 2.0;\n"
    "  vec2 clipSpace = zeroToTwo - 1.0;\n"
    "  gl_Position = vec4(clipSpace.x, -clipSpace.y, 0.0, 1.0);\n"
    "  v_color = a_color;\n"
    "  v_texcoord = a_texcoord;\n"
    "}\n";

/** @brief Fragment shader supporting untextured color and RGBA/glyph sampling.
 */
static const char *g_fragment_shader_source =
    "#ifdef GL_ES\n"
    "precision mediump float;\n"
    "#endif\n"
    "varying vec4 v_color;\n"
    "varying vec2 v_texcoord;\n"
    "uniform sampler2D u_texture;\n"
    "uniform float u_use_texture;\n"
    "void main() {\n"
    "  if (u_use_texture > 0.5) {\n"
    "    gl_FragColor = v_color * texture2D(u_texture, v_texcoord);\n"
    "  } else {\n"
    "    gl_FragColor = v_color;\n"
    "  }\n"
    "}\n";

ui_error_t ui_gles2_compile_shader(unsigned int type, const char *source,
                                   unsigned int *out_shader) {
  unsigned int shader;
  int compiled = 0;

  *out_shader = 0;
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (!glCreateShader) {
    return UI_ERROR_UNSUPPORTED;
  }
#elif defined(__APPLE__)
  if (CGLGetCurrentContext() == NULL) {
    *out_shader = 1;
    return UI_ERROR_NONE;
  }
#endif
  shader = glCreateShader(type);
  if (!shader) {
    return UI_ERROR_UNKNOWN;
  }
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

ui_error_t ui_gles2_init_program_and_buffers(struct gles2_renderer_data *data) {
  unsigned int vs = 0;
  unsigned int fs = 0;
  int link_status = 0;
  ui_error_t rc = UI_ERROR_NONE;

#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (glCreateProgram) {
#elif defined(__APPLE__)
  if (CGLGetCurrentContext() != NULL) {
#else
  {
#endif
    rc = ui_gles2_compile_shader(GL_VERTEX_SHADER, g_vertex_shader_source, &vs);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_gles2_compile_shader(GL_FRAGMENT_SHADER, g_fragment_shader_source,
                                 &fs);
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
    data->a_texcoord = glGetAttribLocation(data->program, "a_texcoord");
    data->a_color = glGetAttribLocation(data->program, "a_color");
    data->u_resolution = glGetUniformLocation(data->program, "u_resolution");
    data->u_texture = glGetUniformLocation(data->program, "u_texture");
    data->u_use_texture = glGetUniformLocation(data->program, "u_use_texture");

    glDeleteShader(vs);
    vs = 0;
    glDeleteShader(fs);
    fs = 0;

    glGenBuffers(1, &data->vbo);
    glGenBuffers(1, &data->ibo);
  }

  return UI_ERROR_NONE;

cleanup:
  if (vs) {
    glDeleteShader(vs);
  }
  if (fs) {
    glDeleteShader(fs);
  }
  if (data->program) {
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
    if (glDeleteProgram) {
      glDeleteProgram(data->program);
    }
#else
    glDeleteProgram(data->program);
#endif
    data->program = 0;
  }
  return rc;
}

ui_error_t
ui_gles2_destroy_program_and_buffers(struct gles2_renderer_data *data) {
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  if (data->glyph_tex_id && data->program) {
    glDeleteTextures(1, &data->glyph_tex_id);
    data->glyph_tex_id = 0;
  }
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
  if (data->glyph_tex_id) {
#if defined(__APPLE__)
    if (CGLGetCurrentContext() != NULL) {
      glDeleteTextures(1, &data->glyph_tex_id);
    }
#else
    glDeleteTextures(1, &data->glyph_tex_id);
#endif
    data->glyph_tex_id = 0;
  }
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
  C_MULTIPLATFORM_FREE(data);
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t ui_test_gles2_compile_shader(unsigned int type, const char *source,
                                        unsigned int *out_shader) {
  return ui_gles2_compile_shader(type, source, out_shader);
}
#endif
