/**
 * @file ui_layout.c
 * @brief Viewport solver, containment sanity checks, and top-level layout
 * dispatch.
 */

/* clang-format off */
#include "ui_layout_internal.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_layout_compute_mock_fail = 0;
int g_layout_compute_countdown_fail = 0;
ui_layout_get_prop_fn g_ui_layout_mock_get_prop = NULL;
ui_layout_resolve_style_fn g_ui_layout_mock_resolve_style = NULL;
ui_layout_destroy_style_fn g_ui_layout_mock_destroy_style = NULL;
#endif /* UI_TEST_MOCK_ALLOC */

/** @brief Queries a property from a computed CSS style. */
ui_error_t
ui_layout_style_get_property(const struct ui_css_computed_style *style,
                             const char *name, const char **out_value) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_ui_layout_mock_get_prop) {
    return g_ui_layout_mock_get_prop(style, name, out_value);
  }
#endif
  return ui_css_computed_style_get_property(style, name, out_value);
}

/** @brief Resolves computed CSS style for a DOM node. */
ui_error_t ui_layout_style_resolve(const struct ui_css_stylesheet *sheet,
                                   const struct ui_dom_node *node,
                                   struct ui_css_computed_style **out_style) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_ui_layout_mock_resolve_style) {
    return g_ui_layout_mock_resolve_style(sheet, node, out_style);
  }
#endif
  return ui_css_resolve_style(sheet, node, out_style);
}

/** @brief Destroys a computed CSS style. */
ui_error_t ui_layout_style_destroy(struct ui_css_computed_style *style) {
#ifdef UI_TEST_MOCK_ALLOC
  if (g_ui_layout_mock_destroy_style) {
    return g_ui_layout_mock_destroy_style(style);
  }
#endif
  return ui_css_computed_style_destroy(style);
}

/** @brief Queries an optional CSS property, normalizing NOT_FOUND to NULL. */
ui_error_t
ui_layout_get_optional_prop(const struct ui_css_computed_style *style,
                            const char *name, const char **out_val) {
  ui_error_t rc;
  *out_val = NULL;
  rc = ui_layout_style_get_property(style, name, out_val);
  if (rc != UI_ERROR_NONE) {
    if (rc == UI_ERROR_NOT_FOUND) {
      *out_val = NULL;
      return UI_ERROR_NONE;
    }
    return rc;
  }
  return UI_ERROR_NONE;
}

/** @brief Copies a NUL-terminated string into a fixed-capacity buffer. */
void write_layout_copy_str(char *dst, size_t dst_size, const char *src) {
#if defined(_MSC_VER)
  strncpy_s(dst, dst_size, src, dst_size - 1);
#else
  UI_STRNCPY(dst, dst_size, src, dst_size - 1);
  dst[dst_size - 1] = '\0';
#endif
}

/** @brief Solves root viewport dimensions and triggers recursive layout. */
ui_error_t ui_layout_solve_viewport(struct ui_layout_node *root,
                                    float window_width, float window_height) {
  if (!root) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Identify if root is html or body, or fallback to viewport dimensions */
  if (root->dom_node && root->dom_node->tag_name) {
    if (strcmp(root->dom_node->tag_name, "html") == 0 ||
        strcmp(root->dom_node->tag_name, "body") == 0 || root->width <= 0.0f) {
      root->width = window_width;
      root->height = window_height;
      root->content_width = window_width - root->padding[1] - root->padding[3] -
                            root->border[1] - root->border[3];
      if (root->content_width < 0.0f)
        root->content_width = 0.0f;
      root->content_height = window_height - root->padding[0] -
                             root->padding[2] - root->border[0] -
                             root->border[2];
      if (root->content_height < 0.0f)
        root->content_height = 0.0f;
    }
  } else if (!root->dom_node) {
    /* Anonymous root */
    root->width = window_width;
    root->height = window_height;
    root->content_width = window_width;
    root->content_height = window_height;
  }

  /* Force any direct child body to also match window dimensions exactly */
  if (root->first_child) {
    struct ui_layout_node *child = root->first_child;
    while (child) {
      if (child->dom_node && child->dom_node->tag_name) {
        if (strcmp(child->dom_node->tag_name, "body") == 0) {
          child->width = window_width;
          child->height = window_height;
          child->content_width = window_width - child->padding[1] -
                                 child->padding[3] - child->border[1] -
                                 child->border[3];
          child->content_height = window_height - child->padding[0] -
                                  child->padding[2] - child->border[0] -
                                  child->border[2];
        }
      }
      child = child->next_sibling;
    }
  }

  return ui_layout_compute(root, window_width, window_height);
}

/** @brief Checks the computed layout tree for bounding box violations. */
ui_error_t ui_layout_sanity_check(const struct ui_layout_node *node) {
  struct ui_layout_node *child;

  if (!node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  child = node->first_child;
  while (child) {
    float child_max_x = child->x + child->width + child->margin[1];
    float parent_max_x = node->width;
    float child_max_y = child->y + child->height + child->margin[2];
    float parent_max_y = node->height;
    ui_error_t check_rc;

    if (node->overflow_x == UI_LAYOUT_OVERFLOW_HIDDEN) {
      if (child_max_x > parent_max_x + 0.5f) {
        return UI_ERROR_LAYOUT_VIOLATION;
      }
    }

    if (node->overflow_y != UI_LAYOUT_OVERFLOW_VISIBLE &&
        node->overflow_y != UI_LAYOUT_OVERFLOW_SCROLL &&
        node->overflow_y != UI_LAYOUT_OVERFLOW_AUTO) {
      if (child_max_y > parent_max_y + 0.5f) {
        return UI_ERROR_LAYOUT_VIOLATION;
      }
    }

    check_rc = ui_layout_sanity_check(child);
    if (check_rc != UI_ERROR_NONE) {
      return check_rc;
    }
    child = child->next_sibling;
  }

  return UI_ERROR_NONE;
}

/** @brief Computes layout for a node based on its display properties. */
ui_error_t ui_layout_compute(struct ui_layout_node *node, float available_width,
                             float available_height) {
  ui_error_t rc;

  if (!node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#ifdef UI_TEST_MOCK_ALLOC
  if (g_layout_compute_countdown_fail > 0) {
    g_layout_compute_countdown_fail--;
    if (g_layout_compute_countdown_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
#endif

  if (available_height > 0.0f) {
    /* Height constraint if specified */
  }

  if (node->display_inside == UI_LAYOUT_DISPLAY_INSIDE_FLEX) {
#ifdef UI_TEST_MOCK_ALLOC
    if (g_layout_compute_mock_fail == 1) {
      return UI_ERROR_UNKNOWN;
    }
#endif
    rc = ui_layout_compute_flex(node, available_width);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return UI_ERROR_NONE;
  }

#ifdef UI_TEST_MOCK_ALLOC
  if (g_layout_compute_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  rc = ui_layout_compute_block(node, available_width);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(__EMSCRIPTEN__)
  if (node->dom_node) {
    ui_web_bridge_set_bounds((ui_uint32)(ui_uintptr)node->dom_node, node->x,
                             node->y, node->width, node->height);
  }
#endif

  return UI_ERROR_NONE;
}
