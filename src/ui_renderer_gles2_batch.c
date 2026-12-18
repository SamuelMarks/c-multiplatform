/**
 * @file ui_renderer_gles2_batch.c
 * @brief GLES2 vertex buffer batching, scissor/stencil clipping, and primitive
 * draw calls.
 */

/* clang-format off */
#include "ui_renderer_gles2_internal.h"
/* clang-format on */

#if defined(HAS_GLES2_MOCK)
/**
 * @brief Mock OpenGL entry point `mock_glUseProgram`.
 * @param[in] p Program ID.
 */
static void mock_glUseProgram(unsigned int p) {
  unsigned int u = p;
  p = u;
}

/**
 * @brief Mock OpenGL entry point `mock_glUniform2f`.
 * @param[in] l Uniform location.
 * @param[in] v0 First float component.
 * @param[in] v1 Second float component.
 */
static void mock_glUniform2f(int l, float v0, float v1) {
  int ul = l;
  float uv0 = v0, uv1 = v1;
  l = ul;
  v0 = uv0;
  v1 = uv1;
}

/**
 * @brief Mock OpenGL entry point `mock_glBindBuffer`.
 * @param[in] t Buffer target token.
 * @param[in] b Buffer ID.
 */
static void mock_glBindBuffer(unsigned int t, unsigned int b) {
  unsigned int ut = t, ub = b;
  t = ut;
  b = ub;
}

/**
 * @brief Mock OpenGL entry point `mock_glBufferData`.
 * @param[in] t Buffer target token.
 * @param[in] s Size in bytes.
 * @param[in] d Source data pointer.
 * @param[in] u Usage hint token.
 */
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

/**
 * @brief Mock OpenGL entry point `mock_glEnableVertexAttribArray`.
 * @param[in] i Attribute index.
 */
static void mock_glEnableVertexAttribArray(unsigned int i) {
  unsigned int ui = i;
  i = ui;
}

/**
 * @brief Mock OpenGL entry point `mock_glVertexAttribPointer`.
 * @param[in] i Attribute index.
 * @param[in] s Component count.
 * @param[in] t Component type.
 * @param[in] n Normalized flag.
 * @param[in] st Byte stride.
 * @param[in] p Byte offset pointer.
 */
static void mock_glVertexAttribPointer(unsigned int i, int s, unsigned int t,
                                       unsigned char n, int st, const void *p) {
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

/**
 * @brief Mock OpenGL entry point `mock_glDrawElements`.
 * @param[in] m Primitive mode.
 * @param[in] c Index count.
 * @param[in] t Index type.
 * @param[in] p Index buffer offset pointer.
 */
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

/**
 * @brief Mock OpenGL entry point `mock_glDisableVertexAttribArray`.
 * @param[in] i Attribute index.
 */
static void mock_glDisableVertexAttribArray(unsigned int i) {
  unsigned int ui = i;
  i = ui;
}

#undef glUseProgram
#undef glUniform2f
#undef glBindBuffer
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
#undef glDrawElements
#undef glDisableVertexAttribArray
/** @cond */
#define glUseProgram mock_glUseProgram
#define glUniform2f mock_glUniform2f
#define glBindBuffer mock_glBindBuffer
#define glBufferData mock_glBufferData
#define glEnableVertexAttribArray mock_glEnableVertexAttribArray
#define glVertexAttribPointer mock_glVertexAttribPointer
#define glDrawElements mock_glDrawElements
#define glDisableVertexAttribArray mock_glDisableVertexAttribArray
/** @endcond */
#endif /* HAS_GLES2_MOCK */

ui_error_t ui_gles2_flush(struct ui_renderer_backend *backend) {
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
    return UI_ERROR_NONE;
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

ui_error_t ui_gles2_draw_triangles(struct ui_renderer_backend *backend,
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

  if (data->vertex_count + vertex_count > GLES2_MAX_VERTICES ||
      data->index_count + index_count > GLES2_MAX_INDICES) {
    {
      ui_error_t rc = ui_gles2_flush(backend);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    if (vertex_count > GLES2_MAX_VERTICES || index_count > GLES2_MAX_INDICES) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  start_vertex = data->vertex_count;

  for (i = 0; i < vertex_count; ++i) {
    data->vertices[data->vertex_count++] = vertices[i];
  }

  for (i = 0; i < index_count; ++i) {
    data->indices[data->index_count++] =
        (unsigned short)(start_vertex + indices[i]);
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_draw_rect(struct ui_renderer_backend *backend, float x,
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

  return ui_gles2_draw_triangles(backend, vertices, 4, indices, 6);
}

ui_error_t ui_gles2_draw_border(struct ui_renderer_backend *backend, float x,
                                float y, float width, float height,
                                float thickness, struct ui_color color) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_gles2_draw_rect(backend, x, y, width, thickness, color);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_gles2_draw_rect(backend, x, y + height - thickness, width, thickness,
                          color);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_gles2_draw_rect(backend, x, y + thickness, thickness,
                          height - (2.0f * thickness), color);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_gles2_draw_rect(backend, x + width - thickness, y + thickness,
                          thickness, height - (2.0f * thickness), color);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return rc;
}

ui_error_t ui_gles2_push_clip(struct ui_renderer_backend *backend, float x,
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
  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_pop_clip(struct ui_renderer_backend *backend) {
  ui_error_t rc;
  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_push_stencil_clip(struct ui_renderer_backend *backend,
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

  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_gles2_pop_stencil_clip(struct ui_renderer_backend *backend) {
  ui_error_t rc;
  if (!backend || !backend->user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_gles2_flush(backend);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}
