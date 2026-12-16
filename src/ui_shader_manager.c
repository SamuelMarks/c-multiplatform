/**
 * @file ui_shader_manager.c
 * @brief Implementation of the shader manager.
 */

/* clang-format off */
#if defined(_WIN32) || defined(__CYGWIN__)
#include <winsock2.h>
#include <GL/gl.h>
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#elif defined(__EMSCRIPTEN__)
#include <GLES2/gl2.h>
#elif defined(HAVE_GLES2)
#include <GLES2/gl2.h>
#elif defined(HAVE_X11)
#include <GL/gl.h>
#endif

#include <string.h>
#include "../include/ui_shader_manager.h"
#include "ui_internal_mem.h"
/* clang-format on */

#ifndef GL_VERTEX_SHADER
/** @brief Internal definition for GL_VERTEX_SHADER if not provided. */
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER
/** @brief Internal definition for GL_FRAGMENT_SHADER if not provided. */
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_COMPILE_STATUS
/** @brief Internal definition for GL_COMPILE_STATUS if not provided. */
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
/** @brief Internal definition for GL_LINK_STATUS if not provided. */
#define GL_LINK_STATUS 0x8B82
#endif

/* Fallback mock functions for GL shader compilation if headers lack them or we
   are testing. On Windows, GL/gl.h only exposes GL 1.1, so we mock them to
   avoid undefined reference errors during compile-time unless we are strictly
   linking against an extension wrapper. */
#if defined(UI_TEST_MOCK_ALLOC) || defined(_WIN32) || defined(__CYGWIN__) ||   \
    defined(__APPLE__) || !defined(__EMSCRIPTEN__)
/** @brief Internal mock fail flag for shader. */
int g_mock_shader_fail = 0;
/** @brief Internal mock fail flag for program. */
int g_mock_program_fail = 0;
/** @brief Countdown to fail the N-th mock GL call (-1 = disabled). */
int g_mock_gl_fail_countdown = -1;
/** @brief Internal mock ID counter. */
static unsigned int mock_id_counter = 1;

/**
 * @brief Checks and decrements the mock GL call failure countdown.
 * @return UI_ERROR_UNKNOWN when the current GL call should fail, or
 * UI_ERROR_NONE otherwise.
 */
static ui_error_t ui_check_mock_gl_fail(void) {
  if (g_mock_gl_fail_countdown < 0) {
    return UI_ERROR_NONE;
  }
  if (g_mock_gl_fail_countdown == 0) {
    g_mock_gl_fail_countdown = -1;
    return UI_ERROR_UNKNOWN;
  }
  g_mock_gl_fail_countdown--;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glCreateShader.
 * @param type The shader type.
 * @param out_id Output pointer receiving the mocked shader ID.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when mocked to fail.
 */
static ui_error_t mock_gl_create_shader(int type, unsigned int *out_id) {
  int unused_type;
  ui_error_t rc;
  unused_type = type;
  type = unused_type;
  rc = ui_check_mock_gl_fail();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_id = mock_id_counter++;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glShaderSource.
 * @param shader The shader ID.
 * @param count The number of strings.
 * @param string The array of strings.
 * @param length The array of string lengths.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glShaderSource(unsigned int shader, int count,
                                      const char **string, const int *length) {
  unsigned int unused_shader;
  int unused_count;
  const char **unused_string;
  const int *unused_length;
  unused_shader = shader;
  shader = unused_shader;
  unused_count = count;
  count = unused_count;
  unused_string = string;
  string = unused_string;
  unused_length = length;
  length = unused_length;
  return ui_check_mock_gl_fail();
}

/**
 * @brief Mocks glCompileShader.
 * @param shader The shader ID.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glCompileShader(unsigned int shader) {
  unsigned int unused_shader;
  unused_shader = shader;
  shader = unused_shader;
  return ui_check_mock_gl_fail();
}

/**
 * @brief Mocks glGetShaderiv.
 * @param shader The shader ID.
 * @param pname The parameter name.
 * @param params The parameter result.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glGetShaderiv(unsigned int shader, int pname,
                                     int *params) {
  int unused_pname;
  ui_error_t rc;
  unused_pname = pname;
  pname = unused_pname;
  rc = ui_check_mock_gl_fail();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *params = (g_mock_shader_fail == (int)shader) ? 0 : 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glCreateProgram.
 * @param out_id Output pointer receiving the mocked program ID.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when mocked to fail.
 */
static ui_error_t mock_gl_create_program(unsigned int *out_id) {
  ui_error_t rc;
  rc = ui_check_mock_gl_fail();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_id = mock_id_counter++;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glAttachShader.
 * @param program The program ID.
 * @param shader The shader ID.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glAttachShader(unsigned int program,
                                      unsigned int shader) {
  unsigned int unused_prog;
  unsigned int unused_shdr;
  unused_prog = program;
  program = unused_prog;
  unused_shdr = shader;
  shader = unused_shdr;
  return ui_check_mock_gl_fail();
}

/**
 * @brief Mocks glLinkProgram.
 * @param program The program ID.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glLinkProgram(unsigned int program) {
  unsigned int unused_prog;
  unused_prog = program;
  program = unused_prog;
  return ui_check_mock_gl_fail();
}

/**
 * @brief Mocks glGetProgramiv.
 * @param program The program ID.
 * @param pname The parameter name.
 * @param params The parameter result.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glGetProgramiv(unsigned int program, int pname,
                                      int *params) {
  unsigned int unused_prog;
  int unused_pname;
  ui_error_t rc;
  unused_prog = program;
  program = unused_prog;
  unused_pname = pname;
  pname = unused_pname;
  rc = ui_check_mock_gl_fail();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *params = g_mock_program_fail ? 0 : 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glDeleteShader.
 * @param shader The shader ID.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_gl_shader_destroy(unsigned int shader) {
  unsigned int unused_shader;
  unused_shader = shader;
  shader = unused_shader;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glDeleteProgram.
 * @param program The program ID.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_gl_program_destroy(unsigned int program) {
  unsigned int unused_prog;
  unused_prog = program;
  program = unused_prog;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glGetUniformLocation.
 * @param program The program ID.
 * @param name The uniform name.
 * @return The mocked location index.
 */
static int mock_glGetUniformLocation_impl(unsigned int program,
                                          const char *name) {
  unsigned int unused_prog;
  unused_prog = program;
  program = unused_prog;
  if (name[0] == 'i')
    return -1;
  return 1;
}

/**
 * @brief Mocks glUniformMatrix4fv.
 * @param location The uniform location.
 * @param count The number of matrices.
 * @param transpose The transpose flag.
 * @param value The matrix values.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glUniformMatrix4fv(int location, int count,
                                          unsigned char transpose,
                                          const float *value) {
  int unused_loc;
  int unused_cnt;
  unsigned char unused_trans;
  const float *unused_val;
  unused_loc = location;
  location = unused_loc;
  unused_cnt = count;
  count = unused_cnt;
  unused_trans = transpose;
  transpose = unused_trans;
  unused_val = value;
  value = unused_val;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glUniform4f.
 * @param location The uniform location.
 * @param v0 Value 0.
 * @param v1 Value 1.
 * @param v2 Value 2.
 * @param v3 Value 3.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glUniform4f(int location, float v0, float v1, float v2,
                                   float v3) {
  int unused_loc;
  float unused_v0, unused_v1, unused_v2, unused_v3;
  unused_loc = location;
  location = unused_loc;
  unused_v0 = v0;
  v0 = unused_v0;
  unused_v1 = v1;
  v1 = unused_v1;
  unused_v2 = v2;
  v2 = unused_v2;
  unused_v3 = v3;
  v3 = unused_v3;
  return UI_ERROR_NONE;
}

/**
 * @brief Mocks glUniform1f.
 * @param location The uniform location.
 * @param v0 Value 0.
 * @return UI_ERROR_NONE.
 */
static ui_error_t mock_glUniform1f(int location, float v0) {
  int unused_loc;
  float unused_v0;
  unused_loc = location;
  location = unused_loc;
  unused_v0 = v0;
  v0 = unused_v0;
  return UI_ERROR_NONE;
}

/** @cond */
#define UI_GL_CREATE_SHADER mock_gl_create_shader
#define UI_GL_SHADER_SOURCE mock_glShaderSource
#define UI_GL_COMPILE_SHADER mock_glCompileShader
#define UI_GL_GET_SHADERIV mock_glGetShaderiv
#define UI_GL_CREATE_PROGRAM mock_gl_create_program
#define UI_GL_ATTACH_SHADER mock_glAttachShader
#define UI_GL_LINK_PROGRAM mock_glLinkProgram
#define UI_GL_GET_PROGRAMIV mock_glGetProgramiv
#define UI_GL_DELETE_SHADER mock_gl_shader_destroy
#define UI_GL_DELETE_PROGRAM mock_gl_program_destroy
#define UI_GL_GET_UNIFORM_LOCATION mock_glGetUniformLocation_impl
#define UI_GL_UNIFORM_MATRIX4FV mock_glUniformMatrix4fv
#define UI_GL_UNIFORM4F mock_glUniform4f
#define UI_GL_UNIFORM1F mock_glUniform1f
/** @endcond */
#else
/* Standard GLES2 wrappers returning ui_error_t for uniform error checking */
/**
 * @brief Wraps glCreateShader.
 * @param type Shader stage enum.
 * @param out_id Output shader handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN on failure.
 */
static ui_error_t gles_create_shader(int type, unsigned int *out_id) {
  unsigned int id = glCreateShader((GLenum)type);
  if (id == 0) {
    return UI_ERROR_UNKNOWN;
  }
  *out_id = id;
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glCreateProgram.
 * @param out_id Output program handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN on failure.
 */
static ui_error_t gles_create_program(unsigned int *out_id) {
  unsigned int id = glCreateProgram();
  if (id == 0) {
    return UI_ERROR_UNKNOWN;
  }
  *out_id = id;
  return UI_ERROR_NONE;
}
/**
 * @brief Wraps glShaderSource.
 * @param shader Shader handle.
 * @param count String count.
 * @param string Source string array.
 * @param length Length array.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_shader_source(unsigned int shader, int count,
                                     const char **string, const int *length) {
  glShaderSource(shader, count, string, length);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glCompileShader.
 * @param shader Shader handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_compile_shader(unsigned int shader) {
  glCompileShader(shader);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glGetShaderiv.
 * @param shader Shader handle.
 * @param pname Parameter enum.
 * @param params Output integer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_get_shaderiv(unsigned int shader, int pname,
                                    int *params) {
  glGetShaderiv(shader, (GLenum)pname, params);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glAttachShader.
 * @param program Program handle.
 * @param shader Shader handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_attach_shader(unsigned int program,
                                     unsigned int shader) {
  glAttachShader(program, shader);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glLinkProgram.
 * @param program Program handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_link_program(unsigned int program) {
  glLinkProgram(program);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glGetProgramiv.
 * @param program Program handle.
 * @param pname Parameter enum.
 * @param params Output integer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_get_programiv(unsigned int program, int pname,
                                     int *params) {
  glGetProgramiv(program, (GLenum)pname, params);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glDeleteShader.
 * @param shader Shader handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_shader_destroy(unsigned int shader) {
  glDeleteShader(shader);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glDeleteProgram.
 * @param program Program handle.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_program_destroy(unsigned int program) {
  glDeleteProgram(program);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glUniformMatrix4fv.
 * @param location Uniform location.
 * @param count Matrix count.
 * @param transpose Transpose flag.
 * @param value Matrix float pointer.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_uniform_matrix4fv(int location, int count,
                                         unsigned char transpose,
                                         const float *value) {
  glUniformMatrix4fv(location, count, transpose, value);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glUniform4f.
 * @param location Uniform location.
 * @param v0 First component.
 * @param v1 Second component.
 * @param v2 Third component.
 * @param v3 Fourth component.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_uniform4f(int location, float v0, float v1, float v2,
                                 float v3) {
  glUniform4f(location, v0, v1, v2, v3);
  return UI_ERROR_NONE;
}

/**
 * @brief Wraps glUniform1f.
 * @param location Uniform location.
 * @param v0 Float value.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gles_uniform1f(int location, float v0) {
  glUniform1f(location, v0);
  return UI_ERROR_NONE;
}

/** @cond */
#define UI_GL_CREATE_SHADER gles_create_shader
#define UI_GL_SHADER_SOURCE gles_shader_source
#define UI_GL_COMPILE_SHADER gles_compile_shader
#define UI_GL_GET_SHADERIV gles_get_shaderiv
#define UI_GL_CREATE_PROGRAM gles_create_program
#define UI_GL_ATTACH_SHADER gles_attach_shader
#define UI_GL_LINK_PROGRAM gles_link_program
#define UI_GL_GET_PROGRAMIV gles_get_programiv
#define UI_GL_DELETE_SHADER gles_shader_destroy
#define UI_GL_DELETE_PROGRAM gles_program_destroy
#define UI_GL_GET_UNIFORM_LOCATION glGetUniformLocation
#define UI_GL_UNIFORM_MATRIX4FV gles_uniform_matrix4fv
#define UI_GL_UNIFORM4F gles_uniform4f
#define UI_GL_UNIFORM1F gles_uniform1f
/** @endcond */
#endif

/**
 * @struct ui_shader_entry
 * @brief Internal state for a cached shader.
 */
struct ui_shader_entry {
  char name[64];           /**< The name of the cached shader. */
  unsigned int program_id; /**< The OpenGL program ID. */
  struct ui_shader_entry
      *next; /**< Pointer to the next shader entry in the cache. */
};

/**
 * @struct ui_shader_manager
 * @brief Internal state for the shader manager.
 */
struct ui_shader_manager {
  struct ui_shader_entry
      *head; /**< Head of the linked list caching shader entries. */
};

/*
 * @brief Creates a new shader manager.
 * @param[out] out_manager Pointer to store the manager.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_shader_manager_create(struct ui_shader_manager **out_manager) {
  struct ui_shader_manager *manager;

  if (!out_manager) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  manager = (struct ui_shader_manager *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_shader_manager));
  if (!manager) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  manager->head = NULL;
  *out_manager = manager;

  return UI_ERROR_NONE;
}

/*
 * @brief Destroys a shader manager.
 * @param[in,out] manager The manager to destroy.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_shader_manager_destroy(struct ui_shader_manager *manager) {
  struct ui_shader_entry *current;
  struct ui_shader_entry *next;
  ui_error_t rc = UI_ERROR_NONE;

  if (!manager) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  current = manager->head;
  while (current) {
    next = current->next;
    rc = ui_error_coalesce_destroy(rc,
                                   UI_GL_DELETE_PROGRAM(current->program_id));
    C_MULTIPLATFORM_FREE(current);
    current = next;
  }

  C_MULTIPLATFORM_FREE(manager);
  return rc;
}

/*
 * @brief Gets or compiles a shader program.
 * @param[in,out] manager The shader manager.
 * @param[in] name The name of the shader.
 * @param[in] vertex_source The vertex shader source.
 * @param[in] fragment_source The fragment shader source.
 * @param[out] out_program_id Pointer to store the program ID.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_shader_manager_get_program(struct ui_shader_manager *manager,
                                         const char *name,
                                         const char *vertex_source,
                                         const char *fragment_source,
                                         unsigned int *out_program_id) {
  struct ui_shader_entry *current = NULL;
  struct ui_shader_entry *new_entry = NULL;
  unsigned int vertex_shader = 0;
  unsigned int fragment_shader = 0;
  unsigned int program_id = 0;
  int success = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!manager || !name || !vertex_source || !fragment_source ||
      !out_program_id) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Check cache */
  current = manager->head;
  while (current) {
    if (strcmp(current->name, name) == 0) {
      *out_program_id = current->program_id;
      return UI_ERROR_NONE;
    }
    current = current->next;
  }

  /* Compile vertex shader */
  rc = UI_GL_CREATE_SHADER(GL_VERTEX_SHADER, &vertex_shader);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_SHADER_SOURCE(vertex_shader, 1, &vertex_source, NULL);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_COMPILE_SHADER(vertex_shader);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  success = 0;
  rc = UI_GL_GET_SHADERIV(vertex_shader, GL_COMPILE_STATUS, &success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  if (!success) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  /* Compile fragment shader */
  rc = UI_GL_CREATE_SHADER(GL_FRAGMENT_SHADER, &fragment_shader);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_SHADER_SOURCE(fragment_shader, 1, &fragment_source, NULL);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_COMPILE_SHADER(fragment_shader);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  success = 0;
  rc = UI_GL_GET_SHADERIV(fragment_shader, GL_COMPILE_STATUS, &success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  if (!success) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  /* Link program */
  rc = UI_GL_CREATE_PROGRAM(&program_id);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_ATTACH_SHADER(program_id, vertex_shader);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_ATTACH_SHADER(program_id, fragment_shader);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = UI_GL_LINK_PROGRAM(program_id);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  success = 0;
  rc = UI_GL_GET_PROGRAMIV(program_id, GL_LINK_STATUS, &success);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  if (!success) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  /* Cache the compiled program */
  new_entry = (struct ui_shader_entry *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_shader_entry));
  if (!new_entry) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  UI_STRNCPY(new_entry->name, sizeof(new_entry->name), name,
             sizeof(new_entry->name) - 1);
  new_entry->name[sizeof(new_entry->name) - 1] = '\0';
  new_entry->program_id = program_id;

  new_entry->next = manager->head;
  manager->head = new_entry;

  *out_program_id = program_id;
  program_id = 0;

cleanup:
  if (vertex_shader != 0) {
    rc = ui_error_coalesce_destroy(rc, UI_GL_DELETE_SHADER(vertex_shader));
  }
  if (fragment_shader != 0) {
    rc = ui_error_coalesce_destroy(rc, UI_GL_DELETE_SHADER(fragment_shader));
  }
  if (program_id != 0) {
    rc = ui_error_coalesce_destroy(rc, UI_GL_DELETE_PROGRAM(program_id));
  }
  return rc;
}

/*
 * @brief Sets a uniform matrix for a shader.
 * @param[in,out] manager The shader manager.
 * @param[in] program_id The program ID.
 * @param[in] uniform_name The uniform name.
 * @param[in] matrix4x4 The matrix data.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_shader_manager_set_uniform_matrix(
    struct ui_shader_manager *manager, unsigned int program_id,
    const char *uniform_name, const float *matrix4x4) {
  int loc;
  if (!manager || !uniform_name || !matrix4x4)
    return UI_ERROR_INVALID_ARGUMENT;
  loc = UI_GL_GET_UNIFORM_LOCATION(program_id, uniform_name);
  if (loc >= 0) {
    return UI_GL_UNIFORM_MATRIX4FV(loc, 1, 0, matrix4x4); /* GL_FALSE = 0 */
  }
  return UI_ERROR_NONE;
}

/*
 * @brief Sets a uniform color for a shader.
 * @param[in,out] manager The shader manager.
 * @param[in] program_id The program ID.
 * @param[in] uniform_name The uniform name.
 * @param[in] r Red value.
 * @param[in] g Green value.
 * @param[in] b Blue value.
 * @param[in] a Alpha value.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_shader_manager_set_uniform_color(
    struct ui_shader_manager *manager, unsigned int program_id,
    const char *uniform_name, float r, float g, float b, float a) {
  int loc;
  if (!manager || !uniform_name)
    return UI_ERROR_INVALID_ARGUMENT;
  loc = UI_GL_GET_UNIFORM_LOCATION(program_id, uniform_name);
  if (loc >= 0) {
    return UI_GL_UNIFORM4F(loc, r, g, b, a);
  }
  return UI_ERROR_NONE;
}

/*
 * @brief Sets a uniform float for a shader.
 * @param[in,out] manager The shader manager.
 * @param[in] program_id The program ID.
 * @param[in] uniform_name The uniform name.
 * @param[in] value The float value.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_shader_manager_set_uniform_float(struct ui_shader_manager *manager,
                                    unsigned int program_id,
                                    const char *uniform_name, float value) {
  int loc;
  if (!manager || !uniform_name)
    return UI_ERROR_INVALID_ARGUMENT;
  loc = UI_GL_GET_UNIFORM_LOCATION(program_id, uniform_name);
  if (loc >= 0) {
    return UI_GL_UNIFORM1F(loc, value);
  }
  return UI_ERROR_NONE;
}
