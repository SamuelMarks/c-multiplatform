/**
 * @file ui_renderer_gles2_internal.h
 * @brief Internal shared OpenGL ES 2.0 / WebGL 1.0 renderer declarations.
 */

#ifndef UI_RENDERER_GLES2_INTERNAL_H
#define UI_RENDERER_GLES2_INTERNAL_H

#ifndef GL_SILENCE_DEPRECATION
/** @brief Silences Apple OpenGL deprecation warnings. */
#define GL_SILENCE_DEPRECATION
#endif

#if (defined(__linux__) || defined(__unix__)) && !defined(__APPLE__) &&        \
    !defined(__EMSCRIPTEN__) && !defined(_WIN32) && !defined(__CYGWIN__) &&    \
    !defined(HAVE_GLES2) && defined(HAVE_OPENGL)
#ifndef GL_GLEXT_PROTOTYPES
/** @brief Exposes OpenGL 2.0 extension prototypes from `<GL/glext.h>`. */
#define GL_GLEXT_PROTOTYPES 1
#endif
#endif

/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "../include/ui_error.h"
#include "../include/ui_font_manager.h"
#include "../include/ui_renderer.h"
#include "../include/ui_renderer_gles2.h"
#include "../include/ui_window_backend.h"
#include "ui_font_manager_internal.h"
#include "ui_internal_mem.h"
#if defined(_WIN32) || defined(__CYGWIN__)
#include <winsock2.h>
#include <wingdi.h>
#include <GL/gl.h>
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
#include <GL/gl.h>
#include <GL/glext.h>
#endif
#endif
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#if defined(_WIN32) || defined(__CYGWIN__)
#ifndef GL_FRAGMENT_SHADER
/** @brief OpenGL fragment shader type token. */
#define GL_FRAGMENT_SHADER 0x8B30
/** @brief OpenGL vertex shader type token. */
#define GL_VERTEX_SHADER 0x8B31
/** @brief OpenGL array buffer target token. */
#define GL_ARRAY_BUFFER 0x8892
/** @brief OpenGL element array buffer target token. */
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
/** @brief OpenGL static draw usage hint. */
#define GL_STATIC_DRAW 0x88E4
/** @brief OpenGL dynamic draw usage hint. */
#define GL_DYNAMIC_DRAW 0x88E8
/** @brief OpenGL shader compile status query token. */
#define GL_COMPILE_STATUS 0x8B81
/** @brief OpenGL program link status query token. */
#define GL_LINK_STATUS 0x8B82
#endif

#ifndef GLsizeiptr
/** @brief Pointer-sized signed integer for OpenGL buffer byte counts. */
typedef ptrdiff_t GLsizeiptr;
#endif

/** @brief Win32 OpenGL extension pointer for `glUseProgram`. */
typedef void(__stdcall *PFNGLUSEPROGRAMPROC)(unsigned int program);
/** @brief Win32 OpenGL extension pointer for `glUniform2f`. */
typedef void(__stdcall *PFNGLUNIFORM2FPROC)(int location, float v0, float v1);
/** @brief Win32 OpenGL extension pointer for `glUniform1i`. */
typedef void(__stdcall *PFNGLUNIFORM1IPROC)(int location, int v0);
/** @brief Win32 OpenGL extension pointer for `glUniform1f`. */
typedef void(__stdcall *PFNGLUNIFORM1FPROC)(int location, float v0);
/** @brief Win32 OpenGL extension pointer for `glBindBuffer`. */
typedef void(__stdcall *PFNGLBINDBUFFERPROC)(unsigned int target,
                                             unsigned int buffer);
/** @brief Win32 OpenGL extension pointer for `glBufferData`. */
typedef void(__stdcall *PFNGLBUFFERDATAPROC)(unsigned int target,
                                             GLsizeiptr size, const void *data,
                                             unsigned int usage);
/** @brief Win32 OpenGL extension pointer for `glEnableVertexAttribArray`. */
typedef void(__stdcall *PFNGLENABLEVERTEXATTRIBARRAYPROC)(unsigned int index);
/** @brief Win32 OpenGL extension pointer for `glVertexAttribPointer`. */
typedef void(__stdcall *PFNGLVERTEXATTRIBPOINTERPROC)(
    unsigned int index, int size, unsigned int type, unsigned char normalized,
    int stride, const void *pointer);
/** @brief Win32 OpenGL extension pointer for `glDisableVertexAttribArray`. */
typedef void(__stdcall *PFNGLDISABLEVERTEXATTRIBARRAYPROC)(unsigned int index);
/** @brief Win32 OpenGL extension pointer for `glCreateShader`. */
typedef unsigned int(__stdcall *PFNGLCREATESHADERPROC)(unsigned int type);
/** @brief Win32 OpenGL extension pointer for `glShaderSource`. */
typedef void(__stdcall *PFNGLSHADERSOURCEPROC)(unsigned int shader, int count,
                                               const char *const *string,
                                               const int *length);
/** @brief Win32 OpenGL extension pointer for `glCompileShader`. */
typedef void(__stdcall *PFNGLCOMPILESHADERPROC)(unsigned int shader);
/** @brief Win32 OpenGL extension pointer for `glGetShaderiv`. */
typedef void(__stdcall *PFNGLGETSHADERIVPROC)(unsigned int shader,
                                              unsigned int pname, int *params);
/** @brief Win32 OpenGL extension pointer for `glCreateProgram`. */
typedef unsigned int(__stdcall *PFNGLCREATEPROGRAMPROC)(void);
/** @brief Win32 OpenGL extension pointer for `glAttachShader`. */
typedef void(__stdcall *PFNGLATTACHSHADERPROC)(unsigned int program,
                                               unsigned int shader);
/** @brief Win32 OpenGL extension pointer for `glLinkProgram`. */
typedef void(__stdcall *PFNGLLINKPROGRAMPROC)(unsigned int program);
/** @brief Win32 OpenGL extension pointer for `glGetProgramiv`. */
typedef void(__stdcall *PFNGLGETPROGRAMIVPROC)(unsigned int program,
                                               unsigned int pname, int *params);
/** @brief Win32 OpenGL extension pointer for `glDeleteShader`. */
typedef void(__stdcall *PFNGLDELETESHADERPROC)(unsigned int shader);
/** @brief Win32 OpenGL extension pointer for `glGetAttribLocation`. */
typedef int(__stdcall *PFNGLGETATTRIBLOCATIONPROC)(unsigned int program,
                                                   const char *name);
/** @brief Win32 OpenGL extension pointer for `glGetUniformLocation`. */
typedef int(__stdcall *PFNGLGETUNIFORMLOCATIONPROC)(unsigned int program,
                                                    const char *name);
/** @brief Win32 OpenGL extension pointer for `glGenBuffers`. */
typedef void(__stdcall *PFNGLGENBUFFERSPROC)(int n, unsigned int *buffers);
/** @brief Win32 OpenGL extension pointer for `glDeleteProgram`. */
typedef void(__stdcall *PFNGLDELETEPROGRAMPROC)(unsigned int program);
/** @brief Win32 OpenGL extension pointer for `glDeleteBuffers`. */
typedef void(__stdcall *PFNGLDELETEBUFFERSPROC)(int n,
                                                const unsigned int *buffers);

#if !defined(UI_TEST_MOCK_ALLOC)
/** @brief Shared Win32 `glUseProgram` dispatch pointer. */
extern PFNGLUSEPROGRAMPROC ui_gles2_glUseProgram;
/** @brief Shared Win32 `glUniform2f` dispatch pointer. */
extern PFNGLUNIFORM2FPROC ui_gles2_glUniform2f;
/** @brief Shared Win32 `glUniform1i` dispatch pointer. */
extern PFNGLUNIFORM1IPROC ui_gles2_glUniform1i;
/** @brief Shared Win32 `glUniform1f` dispatch pointer. */
extern PFNGLUNIFORM1FPROC ui_gles2_glUniform1f;
/** @brief Shared Win32 `glBindBuffer` dispatch pointer. */
extern PFNGLBINDBUFFERPROC ui_gles2_glBindBuffer;
/** @brief Shared Win32 `glBufferData` dispatch pointer. */
extern PFNGLBUFFERDATAPROC ui_gles2_glBufferData;
/** @brief Shared Win32 `glEnableVertexAttribArray` dispatch pointer. */
extern PFNGLENABLEVERTEXATTRIBARRAYPROC ui_gles2_glEnableVertexAttribArray;
/** @brief Shared Win32 `glVertexAttribPointer` dispatch pointer. */
extern PFNGLVERTEXATTRIBPOINTERPROC ui_gles2_glVertexAttribPointer;
/** @brief Shared Win32 `glDisableVertexAttribArray` dispatch pointer. */
extern PFNGLDISABLEVERTEXATTRIBARRAYPROC ui_gles2_glDisableVertexAttribArray;
/** @brief Shared Win32 `glCreateShader` dispatch pointer. */
extern PFNGLCREATESHADERPROC ui_gles2_glCreateShader;
/** @brief Shared Win32 `glShaderSource` dispatch pointer. */
extern PFNGLSHADERSOURCEPROC ui_gles2_glShaderSource;
/** @brief Shared Win32 `glCompileShader` dispatch pointer. */
extern PFNGLCOMPILESHADERPROC ui_gles2_glCompileShader;
/** @brief Shared Win32 `glGetShaderiv` dispatch pointer. */
extern PFNGLGETSHADERIVPROC ui_gles2_glGetShaderiv;
/** @brief Shared Win32 `glCreateProgram` dispatch pointer. */
extern PFNGLCREATEPROGRAMPROC ui_gles2_glCreateProgram;
/** @brief Shared Win32 `glAttachShader` dispatch pointer. */
extern PFNGLATTACHSHADERPROC ui_gles2_glAttachShader;
/** @brief Shared Win32 `glLinkProgram` dispatch pointer. */
extern PFNGLLINKPROGRAMPROC ui_gles2_glLinkProgram;
/** @brief Shared Win32 `glGetProgramiv` dispatch pointer. */
extern PFNGLGETPROGRAMIVPROC ui_gles2_glGetProgramiv;
/** @brief Shared Win32 `glDeleteShader` dispatch pointer. */
extern PFNGLDELETESHADERPROC ui_gles2_glDeleteShader;
/** @brief Shared Win32 `glGetAttribLocation` dispatch pointer. */
extern PFNGLGETATTRIBLOCATIONPROC ui_gles2_glGetAttribLocation;
/** @brief Shared Win32 `glGetUniformLocation` dispatch pointer. */
extern PFNGLGETUNIFORMLOCATIONPROC ui_gles2_glGetUniformLocation;
/** @brief Shared Win32 `glGenBuffers` dispatch pointer. */
extern PFNGLGENBUFFERSPROC ui_gles2_glGenBuffers;
/** @brief Shared Win32 `glDeleteProgram` dispatch pointer. */
extern PFNGLDELETEPROGRAMPROC ui_gles2_glDeleteProgram;
/** @brief Shared Win32 `glDeleteBuffers` dispatch pointer. */
extern PFNGLDELETEBUFFERSPROC ui_gles2_glDeleteBuffers;

/** @cond */
#define glUseProgram ui_gles2_glUseProgram
#define glUniform2f ui_gles2_glUniform2f
#define glUniform1i ui_gles2_glUniform1i
#define glUniform1f ui_gles2_glUniform1f
#define glBindBuffer ui_gles2_glBindBuffer
#define glBufferData ui_gles2_glBufferData
#define glEnableVertexAttribArray ui_gles2_glEnableVertexAttribArray
#define glVertexAttribPointer ui_gles2_glVertexAttribPointer
#define glDisableVertexAttribArray ui_gles2_glDisableVertexAttribArray
#define glCreateShader ui_gles2_glCreateShader
#define glShaderSource ui_gles2_glShaderSource
#define glCompileShader ui_gles2_glCompileShader
#define glGetShaderiv ui_gles2_glGetShaderiv
#define glCreateProgram ui_gles2_glCreateProgram
#define glAttachShader ui_gles2_glAttachShader
#define glLinkProgram ui_gles2_glLinkProgram
#define glGetProgramiv ui_gles2_glGetProgramiv
#define glDeleteShader ui_gles2_glDeleteShader
#define glGetAttribLocation ui_gles2_glGetAttribLocation
#define glGetUniformLocation ui_gles2_glGetUniformLocation
#define glGenBuffers ui_gles2_glGenBuffers
#define glDeleteProgram ui_gles2_glDeleteProgram
#define glDeleteBuffers ui_gles2_glDeleteBuffers
/** @endcond */
#endif
#elif (defined(__linux__) || defined(__unix__)) && !defined(__APPLE__) &&      \
    !defined(__EMSCRIPTEN__) && !defined(HAVE_GLES2) && !defined(HAVE_OPENGL)
/** @brief Fallback unsigned integer GL handle type. */
typedef unsigned int GLuint;
/** @brief Fallback signed integer GL parameter type. */
typedef int GLint;
/** @brief Fallback unsigned integer GL enum type. */
typedef unsigned int GLenum;
/** @brief Fallback single-precision float GL type. */
typedef float GLfloat;
/** @brief Fallback signed size GL type. */
typedef int GLsizei;
/** @brief Fallback character GL type. */
typedef char GLchar;
/** @brief Fallback pointer-sized signed size GL type. */
typedef ptrdiff_t GLsizeiptr;
/** @brief Fallback pointer-sized signed offset GL type. */
typedef ptrdiff_t GLintptr;
/** @brief Fallback GL false constant. */
#define GL_FALSE 0
/** @brief Fallback GL true constant. */
#define GL_TRUE 1
/** @brief Fallback GL triangles primitive mode. */
#define GL_TRIANGLES 0x0004
/** @brief Fallback GL triangle fan primitive mode. */
#define GL_TRIANGLE_FAN 0x0006
/** @brief Fallback GL array buffer target. */
#define GL_ARRAY_BUFFER 0x8892
/** @brief Fallback GL element array buffer target. */
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
/** @brief Fallback GL static draw usage hint. */
#define GL_STATIC_DRAW 0x88E4
/** @brief Fallback GL dynamic draw usage hint. */
#define GL_DYNAMIC_DRAW 0x88E8
/** @brief Fallback GL float component type. */
#define GL_FLOAT 0x1406
/** @brief Fallback GL unsigned short index type. */
#define GL_UNSIGNED_SHORT 0x1403
/** @brief Fallback GL vertex shader type. */
#define GL_VERTEX_SHADER 0x8B31
/** @brief Fallback GL fragment shader type. */
#define GL_FRAGMENT_SHADER 0x8B30
/** @brief Fallback GL shader compile status query token. */
#define GL_COMPILE_STATUS 0x8B81
/** @brief Fallback GL program link status query token. */
#define GL_LINK_STATUS 0x8B82
/** @brief Fallback GL color buffer clear mask. */
#define GL_COLOR_BUFFER_BIT 0x00004000
/** @brief Fallback GL RGBA pixel format. */
#define GL_RGBA 0x1908
/** @brief Fallback GL unsigned byte pixel type. */
#define GL_UNSIGNED_BYTE 0x1401
#endif

#if defined(UI_TEST_MOCK_ALLOC) ||                                             \
    (!defined(_WIN32) && !defined(__CYGWIN__) && !defined(__APPLE__) &&        \
     !defined(__EMSCRIPTEN__) && !defined(HAVE_GLES2) &&                       \
     !defined(HAVE_OPENGL))
/** @brief Enables headless mock OpenGL entry points for unit tests. */
#define HAS_GLES2_MOCK 1
#endif

#ifndef GL_COLOR_BUFFER_BIT
/** @brief Fallback `GL_COLOR_BUFFER_BIT`. */
#define GL_COLOR_BUFFER_BIT 0x00004000
#endif

#ifndef GL_FLOAT
/** @brief Fallback `GL_FLOAT`. */
#define GL_FLOAT 0x1406
/** @brief Fallback `GL_UNSIGNED_SHORT`. */
#define GL_UNSIGNED_SHORT 0x1403
/** @brief Fallback `GL_TRIANGLES`. */
#define GL_TRIANGLES 0x0004
/** @brief Fallback `GL_RGBA`. */
#define GL_RGBA 0x1908
/** @brief Fallback `GL_UNSIGNED_BYTE`. */
#define GL_UNSIGNED_BYTE 0x1401
#endif

#ifndef GL_BLEND
/** @brief Fallback `GL_BLEND` enable token. */
#define GL_BLEND 0x0BE2
#endif
#ifndef GL_SRC_ALPHA
/** @brief Fallback `GL_SRC_ALPHA` blend factor. */
#define GL_SRC_ALPHA 0x0302
#endif
#ifndef GL_ONE_MINUS_SRC_ALPHA
/** @brief Fallback `GL_ONE_MINUS_SRC_ALPHA` blend factor. */
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#endif
#ifndef GL_TEXTURE_2D
/** @brief Fallback `GL_TEXTURE_2D` target token. */
#define GL_TEXTURE_2D 0x0DE1
#endif
#ifndef GL_TEXTURE_MIN_FILTER
/** @brief Fallback `GL_TEXTURE_MIN_FILTER` parameter token. */
#define GL_TEXTURE_MIN_FILTER 0x2801
#endif
#ifndef GL_TEXTURE_MAG_FILTER
/** @brief Fallback `GL_TEXTURE_MAG_FILTER` parameter token. */
#define GL_TEXTURE_MAG_FILTER 0x2800
#endif
#ifndef GL_TEXTURE_WRAP_S
/** @brief Fallback `GL_TEXTURE_WRAP_S` parameter token. */
#define GL_TEXTURE_WRAP_S 0x2802
#endif
#ifndef GL_TEXTURE_WRAP_T
/** @brief Fallback `GL_TEXTURE_WRAP_T` parameter token. */
#define GL_TEXTURE_WRAP_T 0x2803
#endif
#ifndef GL_LINEAR
/** @brief Fallback `GL_LINEAR` filter mode token. */
#define GL_LINEAR 0x2601
#endif
#ifndef GL_CLAMP_TO_EDGE
/** @brief Fallback `GL_CLAMP_TO_EDGE` wrap mode token. */
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_UNPACK_ALIGNMENT
/** @brief Fallback `GL_UNPACK_ALIGNMENT` pixel store token. */
#define GL_UNPACK_ALIGNMENT 0x0CF5
#endif

/** @brief Maximum vertices accumulated per GLES2 draw batch. */
#define GLES2_MAX_VERTICES 8192
/** @brief Maximum triangle indices accumulated per GLES2 draw batch. */
#define GLES2_MAX_INDICES 24576
/** @brief Number of printable ASCII glyphs cached in the GLES2 glyph atlas. */
#define GLES2_GLYPH_COUNT 95
/** @brief Width and height in pixels of the cached GLES2 glyph atlas. */
#define GLES2_GLYPH_ATLAS_DIM 512

/**
 * @struct gles2_renderer_data
 * @brief Internal state for the GLES2 renderer backend.
 *
 * Note: Leading field order (`vertices`, `indices`, `vertex_count`,
 * `index_count`, `program`) is preserved for `test_ui_renderer_gles2`.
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

  int a_texcoord;             /**< Texture UV attribute loc */
  int u_texture;              /**< Texture sampler2D uniform loc */
  int u_use_texture;          /**< Texture enable float uniform loc */
  unsigned int active_tex_id; /**< Active GL texture ID for current batch */

  const struct ui_font *cached_font; /**< Cached glyph atlas font pointer */
  float cached_font_size;            /**< Cached glyph atlas pixel size */
  unsigned int glyph_tex_id;         /**< OpenGL texture ID for glyph atlas */
  stbtt_packedchar
      glyph_chars[GLES2_GLYPH_COUNT]; /**< Packed ASCII 32..126 UV quads */
};

/**
 * @struct gles2_texture
 * @brief Internal structure representing an offscreen/uploaded GLES2 texture.
 */
struct gles2_texture {
  unsigned int fbo_id;  /**< Framebuffer object ID */
  unsigned int tex_id;  /**< OpenGL 2D texture ID */
  int width;            /**< Texture width in pixels */
  int height;           /**< Texture height in pixels */
  int owns_gl_resource; /**< Non-zero if `tex_id` was allocated by
                           `glGenTextures` */
};

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection countdown for `ui_gles2_flush`. */
extern int g_mock_gles2_flush_fail;
/** @brief Fault-injection flag for `gles2_destroy` /
 * `ui_renderer_gles2_destroy`. */
extern int g_mock_gles2_destroy_fail;
/** @brief Fault-injection countdown for `glCreateShader`. */
extern int g_mock_gles2_create_shader_fail;
/** @brief Fault-injection flag for `GL_COMPILE_STATUS`. */
extern int g_mock_gles2_compile_status_fail;
/** @brief Fault-injection flag for `glCreateProgram`. */
extern int g_mock_gles2_create_program_fail;
/** @brief Fault-injection flag for `GL_LINK_STATUS`. */
extern int g_mock_gles2_link_status_fail;
/** @brief Fault-injection flag simulating `CGLGetCurrentContext() == NULL`. */
extern int g_mock_cgl_context_null;
/** @brief Fault-injection flag returning synthetic non-zero glyph metrics. */
extern int g_mock_gles2_glyph_box;
/** @brief Fault-injection flag failing `ui_font_get_glyph_metrics`. */
extern int g_mock_gles2_glyph_metrics_fail;
/** @brief Fault-injection flag making `mock_glGenTextures` emit ID `0`. */
extern int g_mock_gles2_gen_tex_zero;

/**
 * @brief Test entry point exposing `ui_gles2_compile_shader`.
 * @param[in] type OpenGL shader stage (`GL_VERTEX_SHADER` or
 * `GL_FRAGMENT_SHADER`).
 * @param[in] source Null-terminated GLSL source code.
 * @param[out] out_shader Receives compiled shader object ID.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_test_gles2_compile_shader(unsigned int type, const char *source,
                                        unsigned int *out_shader);
#endif /* UI_TEST_MOCK_ALLOC */

/**
 * @brief Compiles a single GLSL shader stage.
 * @param[in] type OpenGL shader stage (`GL_VERTEX_SHADER` or
 * `GL_FRAGMENT_SHADER`).
 * @param[in] source Null-terminated GLSL source code.
 * @param[out] out_shader Receives compiled shader object ID.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_compile_shader(unsigned int type, const char *source,
                                   unsigned int *out_shader);

/**
 * @brief Compiles default shaders, links program, caches uniforms, and
 * allocates vertex/index buffers on `data`.
 * @param[in,out] data Allocated GLES2 renderer state.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_init_program_and_buffers(struct gles2_renderer_data *data);

/**
 * @brief Releases any allocated GL program, cached glyph atlas texture, and
 * vertex/index buffers on `data`.
 * @param[in,out] data GLES2 renderer state being destroyed.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
ui_error_t
ui_gles2_destroy_program_and_buffers(struct gles2_renderer_data *data);

/**
 * @brief Flushes accumulated vertices and indices to the GPU.
 * @param[in,out] backend GLES2 renderer backend.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_flush(struct ui_renderer_backend *backend);

/**
 * @brief Appends arbitrary indexed triangle geometry to the active batch.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] vertices Vertex array.
 * @param[in] vertex_count Number of vertices.
 * @param[in] indices Triangle index array.
 * @param[in] index_count Number of indices.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_draw_triangles(struct ui_renderer_backend *backend,
                                   const struct ui_vertex *vertices,
                                   int vertex_count,
                                   const unsigned short *indices,
                                   int index_count);

/**
 * @brief Appends a textured axis-aligned quad bound to `tex_id`.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] tex_id OpenGL 2D texture handle (must be > 0).
 * @param[in] x0 Left coordinate.
 * @param[in] y0 Top coordinate.
 * @param[in] x1 Right coordinate.
 * @param[in] y1 Bottom coordinate.
 * @param[in] u0 Left UV coordinate.
 * @param[in] v0 Top UV coordinate.
 * @param[in] u1 Right UV coordinate.
 * @param[in] v1 Bottom UV coordinate.
 * @param[in] color Vertex modulation color.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_draw_textured_quad(struct ui_renderer_backend *backend,
                                       unsigned int tex_id, float x0, float y0,
                                       float x1, float y1, float u0, float v0,
                                       float u1, float v1,
                                       struct ui_color color);

/**
 * @brief Appends an axis-aligned filled rectangle to the active batch.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] x Left coordinate.
 * @param[in] y Top coordinate.
 * @param[in] width Rectangle width.
 * @param[in] height Rectangle height.
 * @param[in] color Fill color.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_draw_rect(struct ui_renderer_backend *backend, float x,
                              float y, float width, float height,
                              struct ui_color color);

/**
 * @brief Appends a hollow 4-edge rectangle border to the active batch.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] x Left coordinate.
 * @param[in] y Top coordinate.
 * @param[in] width Outer width.
 * @param[in] height Outer height.
 * @param[in] thickness Border stroke thickness.
 * @param[in] color Border color.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_draw_border(struct ui_renderer_backend *backend, float x,
                                float y, float width, float height,
                                float thickness, struct ui_color color);

/**
 * @brief Flushes pending geometry and pushes a scissor clip rectangle.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] x Clip X origin.
 * @param[in] y Clip Y origin.
 * @param[in] width Clip width.
 * @param[in] height Clip height.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_push_clip(struct ui_renderer_backend *backend, float x,
                              float y, float width, float height);

/**
 * @brief Flushes pending geometry and pops the active scissor clip rectangle.
 * @param[in,out] backend GLES2 renderer backend.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_pop_clip(struct ui_renderer_backend *backend);

/**
 * @brief Flushes pending geometry and pushes a triangulated stencil clip mask.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] vertices Stencil polygon vertices.
 * @param[in] vertex_count Number of vertices.
 * @param[in] indices Stencil triangle indices.
 * @param[in] index_count Number of indices.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_push_stencil_clip(struct ui_renderer_backend *backend,
                                      const struct ui_vertex *vertices,
                                      int vertex_count,
                                      const unsigned short *indices,
                                      int index_count);

/**
 * @brief Flushes pending geometry and pops the active stencil clip mask.
 * @param[in,out] backend GLES2 renderer backend.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_pop_stencil_clip(struct ui_renderer_backend *backend);

/**
 * @brief Creates an offscreen/uploadable texture handle.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] width Texture width in pixels.
 * @param[in] height Texture height in pixels.
 * @param[out] out_texture_handle Receives allocated texture handle.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_create_texture(struct ui_renderer_backend *backend,
                                   int width, int height,
                                   void **out_texture_handle);

/**
 * @brief Destroys an offscreen/uploaded texture handle.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] texture_handle Texture handle to release.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_destroy_texture(struct ui_renderer_backend *backend,
                                    void *texture_handle);

/**
 * @brief Binds an offscreen FBO texture (or `NULL` for default framebuffer).
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] texture_handle Target texture handle or `NULL`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_set_render_target(struct ui_renderer_backend *backend,
                                      void *texture_handle);

/**
 * @brief Draws an uploaded texture quad with an opacity multiplier.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] texture_handle Texture handle to draw.
 * @param[in] x Destination X coordinate.
 * @param[in] y Destination Y coordinate.
 * @param[in] width Destination width.
 * @param[in] height Destination height.
 * @param[in] opacity Alpha multiplier in `[0, 1]`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_draw_texture(struct ui_renderer_backend *backend,
                                 void *texture_handle, float x, float y,
                                 float width, float height, float opacity);

/**
 * @brief Renders a UTF-8/ASCII text run using cached TrueType glyph atlas
 * textures or fallback glyph metrics from `f`.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] text Null-terminated text string.
 * @param[in] f Loaded font face.
 * @param[in] x Baseline X origin.
 * @param[in] y Baseline Y origin.
 * @param[in] font_size Font size in pixels.
 * @param[in] color Text fill color.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_draw_text(struct ui_renderer_backend *backend,
                              const char *text, const struct ui_font *f,
                              float x, float y, float font_size,
                              struct ui_color color);

/**
 * @brief Reads RGBA8 pixels from the active render target.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] width Region width in pixels.
 * @param[in] height Region height in pixels.
 * @param[out] out_rgba_buffer Pre-allocated RGBA byte buffer.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_gles2_read_pixels(struct ui_renderer_backend *backend, int width,
                                int height, unsigned char *out_rgba_buffer);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_RENDERER_GLES2_INTERNAL_H */
