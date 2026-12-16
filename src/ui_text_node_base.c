/**
 * @file ui_text_node_base.c
 * @brief Implementation of the typography text node base component.
 */
/* clang-format off */
#include "ui_text_node_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_mock_font_fail;
int g_text_node_mock_fail = 0;

/**
 * @brief Mock ui_font_manager_find_font for unit tests.
 * @param m Font manager.
 * @param f Font family name.
 * @param w Font weight.
 * @param i Italic flag.
 * @param out Output font pointer.
 * @return Mocked error code.
 */
static ui_error_t mock_ui_font_manager_find_font(struct ui_font_manager *m,
                                                 const char *f, int w, int i,
                                                 struct ui_font **out) {
  struct ui_font_manager *unused_m = m;
  const char *unused_f = f;
  int unused_w = w;
  int unused_i = i;
  m = unused_m;
  f = unused_f;
  w = unused_w;
  i = unused_i;
  if (g_mock_font_fail == 1 && strcmp(f, "system-ui") != 0)
    return UI_ERROR_NOT_FOUND;
  if (g_mock_font_fail == 7)
    return UI_ERROR_NOT_FOUND;
  *out = (struct ui_font *)1; /* Fake font */
  return UI_ERROR_NONE;
}
/** @cond */
#define ui_font_manager_find_font mock_ui_font_manager_find_font
/** @endcond */
/**
 * @brief Mock ui_text_layout_shape for unit tests.
 * @param layout Text layout.
 * @param font Font handle.
 * @param size Font size.
 * @param text Text string.
 * @param max_width Maximum width.
 * @param dir Text direction.
 * @return Mocked error code.
 */
static ui_error_t mock_ui_text_layout_shape(struct ui_text_layout *layout,
                                            struct ui_font *font, float size,
                                            const char *text, float max_width,
                                            int dir) {
  struct ui_text_layout *unused_layout = layout;
  struct ui_font *unused_font = font;
  float unused_size = size;
  float unused_max = max_width;
  int unused_dir = dir;
  layout = unused_layout;
  font = unused_font;
  size = unused_size;
  max_width = unused_max;
  dir = unused_dir;
  if (g_mock_font_fail == 2)
    return UI_ERROR_UNKNOWN;
  if (g_mock_font_fail == 4 && strstr(text, "..."))
    return UI_ERROR_UNKNOWN; /* Fail specifically during ellipsis truncation */
  return UI_ERROR_NONE;
}
/** @cond */
#define ui_text_layout_shape mock_ui_text_layout_shape
/** @endcond */
/**
 * @brief Mock ui_text_layout_get_bounds for unit tests.
 * @param layout Text layout.
 * @param w Output width.
 * @param h Output height.
 * @return Mocked error code.
 */
static ui_error_t mock_ui_text_layout_get_bounds(struct ui_text_layout *layout,
                                                 float *w, float *h) {
  static int calls = 0;
  struct ui_text_layout *unused_layout = layout;
  layout = unused_layout;
  if (g_mock_font_fail == 3)
    return UI_ERROR_UNKNOWN;
  if (g_mock_font_fail == 5) {
    if (++calls == 2) {
      calls = 0;
      return UI_ERROR_UNKNOWN;
    }
  } else {
    calls = 0;
  }
  *w = 100.0f;
  *h = 50.0f; /* Make it large enough to trigger overflow (e.g. line height 10,
                 max lines 2 -> 20) */
  return UI_ERROR_NONE;
}
/** @cond */
#define ui_text_layout_get_bounds mock_ui_text_layout_get_bounds
/** @endcond */
/**
 * @brief Mock ui_font_get_vmetrics for unit tests.
 * @param font Font handle.
 * @param size Font size.
 * @param ascent Output ascent.
 * @param descent Output descent.
 * @param line_gap Output line gap.
 * @return Mocked error code.
 */
static ui_error_t mock_ui_font_get_vmetrics(struct ui_font *font, float size,
                                            float *ascent, float *descent,
                                            float *line_gap) {
  struct ui_font *unused_font = font;
  float unused_size = size;
  font = unused_font;
  size = unused_size;
  if (g_mock_font_fail == 6)
    return UI_ERROR_UNKNOWN;
  *ascent = 10.0f;
  *descent = 0.0f;
  *line_gap = 0.0f;
  return UI_ERROR_NONE;
}
/** @cond */
#define ui_font_get_vmetrics mock_ui_font_get_vmetrics
/** @endcond */
/**
 * @brief mock_text_node_dom_node_destroy.
 * @param node Node.
 * @return Return value.
 */
static ui_error_t mock_text_node_dom_node_destroy(struct ui_dom_node *node) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_text_node_mock_fail == 1 || g_text_node_mock_fail == 9 ||
      g_text_node_mock_fail == 11) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_dom_node_destroy)(node));
}
/** @cond */
#define ui_dom_node_destroy mock_text_node_dom_node_destroy
/** @endcond */
/**
 * @brief mock_text_node_component_destroy.
 * @param comp Component.
 * @return Return value.
 */
static ui_error_t mock_text_node_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_text_node_mock_fail == 2 || g_text_node_mock_fail == 10 ||
      g_text_node_mock_fail == 12) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
/** @cond */
#define ui_component_destroy mock_text_node_component_destroy
/** @endcond */
/**
 * @brief mock_text_node_text_layout_destroy.
 * @param layout Layout.
 * @return Return value.
 */
static ui_error_t
mock_text_node_text_layout_destroy(struct ui_text_layout *layout) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_text_node_mock_fail == 3) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_text_layout_destroy)(layout));
}
/** @cond */
#define ui_text_layout_destroy mock_text_node_text_layout_destroy
/** @endcond */
/**
 * @brief mock_text_node_text_layout_create.
 * @param out_layout Output pointer.
 * @return Return value.
 */
static ui_error_t
mock_text_node_text_layout_create(struct ui_text_layout **out_layout) {
  if (g_text_node_mock_fail == 4 || g_text_node_mock_fail == 9 ||
      g_text_node_mock_fail == 10) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_text_layout_create(out_layout);
}
/** @cond */
#define ui_text_layout_create mock_text_node_text_layout_create
/** @endcond */
/**
 * @brief mock_text_node_dom_node_set_tag_name.
 * @param node Node.
 * @param tag Tag.
 * @return Return value.
 */
static ui_error_t mock_text_node_dom_node_set_tag_name(struct ui_dom_node *node,
                                                       const char *tag) {
  if (g_text_node_mock_fail == 5 || g_text_node_mock_fail == 11 ||
      g_text_node_mock_fail == 12) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_set_tag_name(node, tag);
}
/** @cond */
#define ui_dom_node_set_tag_name mock_text_node_dom_node_set_tag_name
/** @endcond */
/**
 * @brief mock_text_node_dom_node_append_child.
 * @param parent Parent.
 * @param child Child.
 * @return Return value.
 */
static ui_error_t
mock_text_node_dom_node_append_child(struct ui_dom_node *parent,
                                     struct ui_dom_node *child) {
  if (g_text_node_mock_fail == 6) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_append_child(parent, child);
}
/** @cond */
#define ui_dom_node_append_child mock_text_node_dom_node_append_child
/** @endcond */
#endif

/**
 * @struct ui_text_node_base
 * @struct ui_text_node_base
 * @brief Internal implementation of the text node component.
 */
struct ui_text_node_base {
  /* @brief Underlying UI component. */
  struct ui_component *component; /**< component */
  /* @brief Text layout object. */
  struct ui_text_layout *layout; /**< layout */
  /* @brief Font manager. */
  struct ui_font_manager *font_manager; /**< font_manager */

  /* @brief Text string. */
  char *text; /**< text */
  /* @brief Font family string. */
  char *font_family; /**< font_family */
  /* @brief Font size. */
  float font_size; /**< font_size */
  /* @brief Maximum width. */
  float max_width; /**< max_width */
  /* @brief Maximum lines. */
  int max_lines; /**< max_lines */
  /* @brief Overflow behavior. */
  enum ui_text_node_overflow overflow; /**< overflow */

  /* @brief Computed layout width. */
  float computed_width; /**< computed_width */
  /* @brief Computed layout height. */
  float computed_height; /**< computed_height */
  /* @brief Signal for text binding. */
  struct ui_signal *text_signal; /**< text_signal */
};

/** @brief ui_text_node_base_create function. */
ui_error_t ui_text_node_base_create(struct ui_text_node_base **out_node) {
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_text_node_base *node = NULL;
  struct ui_dom_node *dom_node = NULL;

  if (!out_node)
    return UI_ERROR_INVALID_ARGUMENT;

  node = (struct ui_text_node_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_text_node_base));
  if (!node)
    return UI_ERROR_OUT_OF_MEMORY;

  memset(node, 0, sizeof(struct ui_text_node_base));
  node->font_size = 16.0f;
  node->max_width = 0.0f;
  node->max_lines = 0;
  node->overflow = UI_TEXT_NODE_OVERFLOW_CLIP;

  rc = ui_component_create(&node->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dom_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_tag_name(dom_node, "span");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_text_layout_create(&node->layout);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  node->component->shadow_root = dom_node;
  dom_node = NULL;

  *out_node = node;
  return UI_ERROR_NONE;

cleanup:
  if (dom_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(dom_node));
  }
  if (node->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(node->component));
  }
  C_MULTIPLATFORM_FREE(node);
  return rc;
}

/** @brief ui_text_node_base_destroy function. */
ui_error_t ui_text_node_base_destroy(struct ui_text_node_base *node) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!node)
    return UI_ERROR_NONE;

  node->font_manager = NULL;
  node->text_signal = NULL;

  if (node->layout) {
    rc = ui_error_coalesce_destroy(rc, ui_text_layout_destroy(node->layout));
  }
  if (node->text)
    C_MULTIPLATFORM_FREE(node->text);
  if (node->font_family)
    C_MULTIPLATFORM_FREE(node->font_family);
  if (node->component) {
    if (node->component->shadow_root) {
      struct ui_dom_node *sr = node->component->shadow_root;
      node->component->shadow_root = NULL;
      rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(sr));
    }
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(node->component));
  }
  C_MULTIPLATFORM_FREE(node);
  return rc;
}

/** @brief ui_text_node_base_set_text function. */
ui_error_t ui_text_node_base_set_text(struct ui_text_node_base *node,
                                      const char *text) {
  char *new_text = NULL;

  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  if (text) {
    new_text = C_MULTIPLATFORM_STRDUP(text);
    if (!new_text)
      return UI_ERROR_OUT_OF_MEMORY;
  }
  if (node->text) {
    C_MULTIPLATFORM_FREE(node->text);
  }
  node->text = new_text;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_get_text function. */
ui_error_t ui_text_node_base_get_text(const struct ui_text_node_base *node,
                                      const char **out_text) {
  if (!node || !out_text)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_text = node->text;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_set_font_manager function. */
ui_error_t
ui_text_node_base_set_font_manager(struct ui_text_node_base *node,
                                   struct ui_font_manager *font_manager) {
  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  node->font_manager = font_manager;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_set_font_family function. */
ui_error_t ui_text_node_base_set_font_family(struct ui_text_node_base *node,
                                             const char *family) {
  char *new_family = NULL;

  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  if (family) {
    new_family = C_MULTIPLATFORM_STRDUP(family);
    if (!new_family)
      return UI_ERROR_OUT_OF_MEMORY;
  }
  if (node->font_family) {
    C_MULTIPLATFORM_FREE(node->font_family);
  }
  node->font_family = new_family;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_set_font_size function. */
ui_error_t ui_text_node_base_set_font_size(struct ui_text_node_base *node,
                                           float size) {
  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  node->font_size = size;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_set_max_width function. */
ui_error_t ui_text_node_base_set_max_width(struct ui_text_node_base *node,
                                           float max_width) {
  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  node->max_width = max_width;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_set_max_lines function. */
ui_error_t ui_text_node_base_set_max_lines(struct ui_text_node_base *node,
                                           int max_lines) {
  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  node->max_lines = max_lines;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_set_overflow function. */
ui_error_t ui_text_node_base_set_overflow(struct ui_text_node_base *node,
                                          enum ui_text_node_overflow overflow) {
  if (!node)
    return UI_ERROR_INVALID_ARGUMENT;
  node->overflow = overflow;
  return UI_ERROR_NONE;
}

/**
 * @brief update_dom_text.
 * @param node Node.
 * @param text Text.
 * @return Return value.
 */
static ui_error_t update_dom_text(struct ui_text_node_base *node,
                                  const char *text) {
  struct ui_dom_node *text_node = NULL;
  ui_error_t rc;

  if (!node->component || !node->component->shadow_root) {
    return UI_ERROR_NONE;
  }

  if (node->component->shadow_root->first_child &&
      node->component->shadow_root->first_child->type ==
          UI_DOM_NODE_TYPE_TEXT) {
    text_node = node->component->shadow_root->first_child;
  } else {
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_append_child(node->component->shadow_root, text_node);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_destroy(rc, ui_dom_node_destroy(text_node));
    }
  }

  return ui_dom_node_set_text_content(text_node, text);
}

/**
 * @brief Clears computed layout bounds and DOM text when no font can be
 * resolved.
 * @param node Text node base instance.
 * @param f_rc Primary font lookup error code.
 * @param fb_rc Fallback font lookup error code.
 * @return Result of update_dom_text.
 */
static ui_error_t clear_dom_text_on_missing_font(struct ui_text_node_base *node,
                                                 ui_error_t f_rc,
                                                 ui_error_t fb_rc) {
  ui_error_t unused_f = f_rc;
  ui_error_t unused_fb = fb_rc;
  f_rc = unused_f;
  fb_rc = unused_fb;
  node->computed_width = 0.0f;
  node->computed_height = 0.0f;
  return update_dom_text(node, "");
}

/** @brief ui_text_node_base_update_layout function. */
ui_error_t ui_text_node_base_update_layout(struct ui_text_node_base *node) {
  struct ui_font *font = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Structural font fallback */
  if (node->font_manager) {
    const char *primary_font =
        node->font_family ? node->font_family : "sans-serif";
    ui_error_t f_rc = ui_font_manager_find_font(node->font_manager,
                                                primary_font, 400, 0, &font);
    if (f_rc != UI_ERROR_NONE) {
      ui_error_t fb_rc = ui_font_manager_find_font(node->font_manager,
                                                   "system-ui", 400, 0, &font);
      if (fb_rc != UI_ERROR_NONE) {
        return clear_dom_text_on_missing_font(node, f_rc, fb_rc);
      }
    }
  }

  if (!node->text || !font) {
    node->computed_width = 0.0f;
    node->computed_height = 0.0f;
    return update_dom_text(node, "");
  }

  rc = ui_text_layout_shape(node->layout, font, node->font_size, node->text,
                            node->max_width, UI_TEXT_DIRECTION_LTR);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_text_layout_get_bounds(node->layout, &node->computed_width,
                                 &node->computed_height);
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Truncation / Line Clamp Logic */
  if (node->max_lines > 0) {
    float ascent = 0.0f, descent = 0.0f, line_gap = 0.0f;
    float line_height;
    float max_allowed_height;
    rc = ui_font_get_vmetrics(font, node->font_size, &ascent, &descent,
                              &line_gap);
    if (rc != UI_ERROR_NONE)
      return rc;
    line_height = ascent - descent + line_gap;
    max_allowed_height = line_height * (float)node->max_lines;

    /* Small epsilon for floating point inaccuracies */
    if (node->computed_height > max_allowed_height + 0.1f) {
      if (node->overflow == UI_TEXT_NODE_OVERFLOW_ELLIPSIS) {
        size_t len = strlen(node->text);
        size_t target_len =
            (size_t)((float)len * (max_allowed_height / node->computed_height));
        if (target_len > 3) {
          char *trunc_str = (char *)C_MULTIPLATFORM_MALLOC(target_len + 4);
          if (trunc_str) {
            /* use strncpy_s or strncpy safely */
#if defined(_MSC_VER)
            strncpy_s(trunc_str, target_len + 4, node->text, target_len);
            strcpy_s(trunc_str + target_len, 4, "...");
#else
            strncpy(trunc_str, node->text, target_len);
            memcpy(trunc_str + target_len, "...", 4);
#endif
            rc = ui_text_layout_shape(node->layout, font, node->font_size,
                                      trunc_str, node->max_width,
                                      UI_TEXT_DIRECTION_LTR);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(trunc_str);
              return rc;
            }
            rc = ui_text_layout_get_bounds(node->layout, &node->computed_width,
                                           &node->computed_height);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(trunc_str);
              return rc;
            }
            C_MULTIPLATFORM_FREE(trunc_str);
          }
        }
      }
      /* Hard clip */
      node->computed_height = max_allowed_height;
    }
  }

  return update_dom_text(node, node->text);
}

/** @brief ui_text_node_base_get_layout function. */
ui_error_t ui_text_node_base_get_layout(struct ui_text_node_base *node,
                                        struct ui_text_layout **out_layout) {
  if (!node || !out_layout)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_layout = node->layout;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_get_component function. */
ui_error_t
ui_text_node_base_get_component(struct ui_text_node_base *node,
                                struct ui_component **out_component) {
  if (!node || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = node->component;
  return UI_ERROR_NONE;
}

/** @brief ui_text_node_base_bind_text function. */
ui_error_t ui_text_node_base_bind_text(struct ui_text_node_base *widget,
                                       struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->text_signal = signal;
  return UI_ERROR_NONE;
}
