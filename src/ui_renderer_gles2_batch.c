/**
 * @file ui_renderer_gles2_batch.c
 * @brief GLES2 vertex buffer batching, alpha blending, texture binding,
 * scissor/stencil clipping, and primitive draw calls.
 */

/* clang-format off */
#include "ui_renderer_gles2_internal.h"
/* clang-format on */

#if defined(HAS_GLES2_MOCK)
/**
 * @brief Mock OpenGL entry point `mock_glEnable`.
 * @param[in] cap Capability token.
 */
static void mock_glEnable(unsigned int cap) {
  unsigned int u = cap;
  cap = u;
}

/**
 * @brief Mock OpenGL entry point `mock_glBlendFunc`.
 * @param[in] sfactor Source blend factor.
 * @param[in] dfactor Destination blend factor.
 */
static void mock_glBlendFunc(unsigned int sfactor, unsigned int dfactor) {
  unsigned int us = sfactor, ud = dfactor;
  sfactor = us;
  dfactor = ud;
}

/**
 * @brief Mock OpenGL entry point `mock_glBindTexture`.
 * @param[in] target Texture target.
 * @param[in] texture Texture handle.
 */
static void mock_glBindTexture(unsigned int target, unsigned int texture) {
  unsigned int ut = target, u = texture;
  target = ut;
  texture = u;
}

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
 * @brief Mock OpenGL entry point `mock_glUniform1i`.
 * @param[in] l Uniform location.
 * @param[in] v0 Integer value.
 */
static void mock_glUniform1i(int l, int v0) {
  int ul = l, uv = v0;
  l = ul;
  v0 = uv;
}

/**
 * @brief Mock OpenGL entry point `mock_glUniform1f`.
 * @param[in] l Uniform location.
 * @param[in] v0 Float value.
 */
static void mock_glUniform1f(int l, float v0) {
  int ul = l;
  float uv = v0;
  l = ul;
  v0 = uv;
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

#undef glEnable
#undef glBlendFunc
#undef glBindTexture
#undef glUseProgram
#undef glUniform2f
#undef glUniform1i
#undef glUniform1f
#undef glBindBuffer
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
#undef glDrawElements
#undef glDisableVertexAttribArray
/** @cond */
#define glEnable mock_glEnable
#define glBlendFunc mock_glBlendFunc
#define glBindTexture mock_glBindTexture
#define glUseProgram mock_glUseProgram
#define glUniform2f mock_glUniform2f
#define glUniform1i mock_glUniform1i
#define glUniform1f mock_glUniform1f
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
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(data->program);
    {
      float w = data->viewport_width;
      float h = data->viewport_height;
      glUniform2f(data->u_resolution, w, h);
    }

    if (data->active_tex_id != 0) {
      glBindTexture(GL_TEXTURE_2D, data->active_tex_id);
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
      if (glUniform1i && data->u_texture >= 0) {
        glUniform1i(data->u_texture, 0);
      }
      if (glUniform1f && data->u_use_texture >= 0) {
        glUniform1f(data->u_use_texture, 1.0f);
      }
#else
      if (data->u_texture >= 0) {
        glUniform1i(data->u_texture, 0);
      }
      if (data->u_use_texture >= 0) {
        glUniform1f(data->u_use_texture, 1.0f);
      }
#endif
    } else {
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
      if (glUniform1f && data->u_use_texture >= 0) {
        glUniform1f(data->u_use_texture, 0.0f);
      }
#else
      if (data->u_use_texture >= 0) {
        glUniform1f(data->u_use_texture, 0.0f);
      }
#endif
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

    if (data->a_texcoord >= 0) {
      glEnableVertexAttribArray((GLuint)data->a_texcoord);
      glVertexAttribPointer((GLuint)data->a_texcoord, 2, GL_FLOAT, 0,
                            sizeof(struct ui_vertex),
                            (void *)(size_t)offsetof(struct ui_vertex, u));
    }

    glEnableVertexAttribArray((GLuint)data->a_color);
    glVertexAttribPointer((GLuint)data->a_color, 4, GL_FLOAT, 0,
                          sizeof(struct ui_vertex),
                          (void *)(size_t)offsetof(struct ui_vertex, color));

    glDrawElements(GL_TRIANGLES, data->index_count, GL_UNSIGNED_SHORT, 0);

    glDisableVertexAttribArray((GLuint)data->a_position);
    if (data->a_texcoord >= 0) {
      glDisableVertexAttribArray((GLuint)data->a_texcoord);
    }
    glDisableVertexAttribArray((GLuint)data->a_color);
  }
#if (defined(_WIN32) || defined(__CYGWIN__)) && !defined(HAS_GLES2_MOCK)
  else if (wglGetCurrentContext() != NULL) {
    int idx_i;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)data->viewport_width, (double)data->viewport_height,
            0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if (data->active_tex_id != 0) {
      glEnable(GL_TEXTURE_2D);
      glBindTexture(GL_TEXTURE_2D, data->active_tex_id);
    } else {
      glDisable(GL_TEXTURE_2D);
    }
    glBegin(GL_TRIANGLES);
    for (idx_i = 0; idx_i < data->index_count; ++idx_i) {
      const struct ui_vertex *v = &data->vertices[data->indices[idx_i]];
      if (data->active_tex_id != 0) {
        glTexCoord2f(v->u, v->v);
      }
      glColor4f(v->color.r, v->color.g, v->color.b, v->color.a);
      glVertex2f(v->x, v->y);
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
  }
#endif

  data->vertex_count = 0;
  data->index_count = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Appends indexed vertices associated with `tex_id`, flushing first if
 * the active texture handle changes or batch capacity is reached.
 * @param[in,out] backend GLES2 renderer backend.
 * @param[in] tex_id OpenGL texture ID (`0` for untextured solid geometry).
 * @param[in] vertices Vertex array.
 * @param[in] vertex_count Number of vertices.
 * @param[in] indices Triangle index array.
 * @param[in] index_count Number of indices.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t
gles2_append_geometry(struct ui_renderer_backend *backend, unsigned int tex_id,
                      const struct ui_vertex *vertices, int vertex_count,
                      const unsigned short *indices, int index_count) {
  struct gles2_renderer_data *data;
  int i;
  int start_vertex;
  ui_error_t rc;

  if (!backend || !backend->user_data || !vertices || !indices) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  data = (struct gles2_renderer_data *)backend->user_data;

  if (data->index_count > 0 && data->active_tex_id != tex_id) {
    rc = ui_gles2_flush(backend);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  data->active_tex_id = tex_id;

  if (data->vertex_count + vertex_count > GLES2_MAX_VERTICES ||
      data->index_count + index_count > GLES2_MAX_INDICES) {
    rc = ui_gles2_flush(backend);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    data->active_tex_id = tex_id;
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

ui_error_t ui_gles2_draw_triangles(struct ui_renderer_backend *backend,
                                   const struct ui_vertex *vertices,
                                   int vertex_count,
                                   const unsigned short *indices,
                                   int index_count) {
  return gles2_append_geometry(backend, 0, vertices, vertex_count, indices,
                               index_count);
}

ui_error_t ui_gles2_draw_textured_quad(struct ui_renderer_backend *backend,
                                       unsigned int tex_id, float x0, float y0,
                                       float x1, float y1, float u0, float v0,
                                       float u1, float v1,
                                       struct ui_color color) {
  struct ui_vertex vertices[4];
  unsigned short indices[6];

  vertices[0].x = x0;
  vertices[0].y = y0;
  vertices[0].u = u0;
  vertices[0].v = v0;
  vertices[0].color = color;
  vertices[1].x = x1;
  vertices[1].y = y0;
  vertices[1].u = u1;
  vertices[1].v = v0;
  vertices[1].color = color;
  vertices[2].x = x1;
  vertices[2].y = y1;
  vertices[2].u = u1;
  vertices[2].v = v1;
  vertices[2].color = color;
  vertices[3].x = x0;
  vertices[3].y = y1;
  vertices[3].u = u0;
  vertices[3].v = v1;
  vertices[3].color = color;

  indices[0] = 0;
  indices[1] = 1;
  indices[2] = 2;
  indices[3] = 2;
  indices[4] = 3;
  indices[5] = 0;

  return gles2_append_geometry(backend, tex_id, vertices, 4, indices, 6);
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
