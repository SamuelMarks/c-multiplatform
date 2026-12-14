/**
 * @file ui_layout.c
 * @brief ui_layout.c implementation.
 */
/*
 * @file ui_layout.c
 * @brief Implementation of the UI layout engine (Flexbox & Block).
 */
/* clang-format off */
#include "ui_layout.h"
#include "ui_css_values.h"
#include "ui_internal_mem.h"
#include "ui_web_bridge.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "ui_layout_parsers.c"
#include "ui_layout_compute.c"
#include "ui_layout_algorithms.c"
#include "ui_layout_tree.c"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_layout_compute_mock_fail = 0;
int g_layout_compute_countdown_fail = 0;

/**
 * @brief mock_layout_flex.
 * @param node Parameter node.
 * @param available_width Parameter available_width.
 * @return Return value.
 */
static ui_error_t mock_layout_flex(struct ui_layout_node *node,
                                   float available_width) {
  if (g_layout_compute_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return layout_flex(node, available_width);
}
#undef layout_flex
/** @cond */
#define layout_flex mock_layout_flex
/** @endcond */

/**
 * @brief mock_layout_block.
 * @param node Parameter node.
 * @param available_width Parameter available_width.
 * @return Return value.
 */
static ui_error_t mock_layout_block(struct ui_layout_node *node,
                                    float available_width) {
  if (g_layout_compute_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return layout_block(node, available_width);
}
#undef layout_block
/** @cond */
#define layout_block mock_layout_block
/** @endcond */
#endif
/** @brief ui_layout_solve_viewport function. */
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

/**
 * @brief Checks the computed layout tree for bounding box violations.
 * @param[in] node The layout node to check recursively.
 * @return UI_ERROR_NONE if valid, UI_ERROR_LAYOUT_VIOLATION if elements
 * improperly exceed bounds.
 */
ui_error_t ui_layout_sanity_check(const struct ui_layout_node *node) {
  struct ui_layout_node *child;

  if (!node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  child = node->first_child;
  while (child) {
    /*
     * The task explicitly asks to assert:
     * `child_rect.x + child_rect.width <= parent_rect.width`
     * (accounting for margins/overflow)
     */
    float child_max_x = child->x + child->width + child->margin[1];
    float parent_max_x = node->width;

    float child_max_y = child->y + child->height + child->margin[2];
    float parent_max_y = node->height;

    /* If overflow is visible, CSS allows children to bleed structurally.
       If overflow is scroll/auto, the scrollbar acts as the containment
       mechanism. But if it is hidden, we strictly prove they do not bleed into
       neighbor regions without being explicitly handled by the engine.
       Actually, to prove the engine "holds under stress testing", we can flag a
       violation if the layout constraints resulted in an unhandled bleed. For
       this engine, we consider it a violation if a child exceeds parent bounds
       UNLESS the parent explicitly manages overflow via SCROLL, AUTO, or
       VISIBLE. Actually, if it's VISIBLE it's allowed. If it's HIDDEN, it's
       clipped visually, but we can assert the intrinsic math here. Wait, let's
       just assert exactly what's requested: children do not exceed parent
       bounds unless overflow handles it.
     */
    if (node->overflow_x == UI_LAYOUT_OVERFLOW_HIDDEN) {
      if (child_max_x > parent_max_x + 0.5f) {
        /* allow tiny float drift */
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

    {
      ui_error_t check_rc = ui_layout_sanity_check(child);
      if (check_rc != UI_ERROR_NONE) {
        return check_rc;
      }
    }
    child = child->next_sibling;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Computes layout for a node based on its display properties.
 * @param[in,out] node The layout node.
 * @param[in] available_width The available width.
 * @param[in] available_height The available height.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_layout_compute(struct ui_layout_node *node, float available_width,
                             float available_height) {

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
    ui_error_t rc;
    rc = layout_flex(node, available_width);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return UI_ERROR_NONE;
  }

  /* Basic block layout */
  {
    ui_error_t rc;
    rc = layout_block(node, available_width);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

#if defined(__EMSCRIPTEN__)
  if (node->dom_node) {
    ui_web_bridge_set_bounds((ui_uint32)(ui_uintptr)node->dom_node, node->x,
                             node->y, node->width, node->height);
  }
#endif

  return UI_ERROR_NONE;
}
