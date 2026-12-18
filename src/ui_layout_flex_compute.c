/**
 * @file ui_layout_flex_compute.c
 * @brief Multi-pass flexbox line wrapping, grow/shrink distribution, alignment,
 * and flow/flex CSS property resolution.
 */

/* clang-format off */
#include "ui_layout_internal.h"
/* clang-format on */

/**
 * @brief Represents a single wrapped or unwrapped flex line during flexbox
 * multi-pass layout.
 */
struct ui_flex_line {
  struct ui_layout_node *first_child; /**< First flex item in this line. */
  struct ui_layout_node *last_child;  /**< Last flex item in this line. */
  float main_size_sum;                /**< Sum of outer main-axis sizes. */
  float cross_max;                    /**< Maximum outer cross-axis size. */
  float total_flex_grow;              /**< Sum of `flex-grow` factors. */
  float total_flex_shrink;            /**< Sum of `flex-shrink` factors. */
  int child_count;                    /**< Number of flex items in this line. */
};

/** @brief Resolves fragmentation, multi-column, overflow, alignment, and flex
 * properties on a layout node. */
ui_error_t ui_layout_apply_flow_flex_props(struct ui_layout_node *node) {
  const char *val = NULL;
  float parsed_basis = 0.0f;
  enum ui_layout_size_type type = UI_LAYOUT_SIZE_AUTO;
  ui_error_t rc;

  rc = ui_layout_get_optional_prop(node->computed_style, "break-before", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (!val) {
    rc = ui_layout_get_optional_prop(node->computed_style, "page-break-before",
                                     &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  if (val) {
    parse_layout_break(val, &node->break_before);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "break-after", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (!val) {
    rc = ui_layout_get_optional_prop(node->computed_style, "page-break-after",
                                     &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  if (val) {
    parse_layout_break(val, &node->break_after);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "break-inside", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (!val) {
    rc = ui_layout_get_optional_prop(node->computed_style, "page-break-inside",
                                     &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  if (val) {
    parse_layout_break(val, &node->break_inside);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "orphans", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    node->orphans = atoi(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "widows", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    node->widows = atoi(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "column-count", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val && strcmp(val, "auto") != 0) {
    node->column_count = atoi(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "column-width", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val && strcmp(val, "auto") != 0) {
    node->column_width = (float)atof(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "column-gap", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    node->column_gap = (float)atof(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "overflow", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_overflow(val, &node->overflow_x);
    parse_layout_overflow(val, &node->overflow_y);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "overflow-x", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_overflow(val, &node->overflow_x);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "overflow-y", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_overflow(val, &node->overflow_y);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "justify-content",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_alignment(val, UI_LAYOUT_ALIGN_NORMAL, &node->justify_content);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "align-items", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_alignment(val, UI_LAYOUT_ALIGN_NORMAL, &node->align_items);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "align-self", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_alignment(val, UI_LAYOUT_ALIGN_AUTO, &node->align_self);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "align-content", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_alignment(val, UI_LAYOUT_ALIGN_NORMAL, &node->align_content);
  }

  rc =
      ui_layout_get_optional_prop(node->computed_style, "flex-direction", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_flex_direction(val, &node->flex_direction);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "flex-wrap", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_flex_wrap(val, &node->flex_wrap);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "flex-grow", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    node->flex_grow = (float)atof(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "flex-shrink", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    node->flex_shrink = (float)atof(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "flex-basis", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_basis, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->flex_basis = parsed_basis;
    node->flex_basis_type = type;
  }

  return UI_ERROR_NONE;
}

/** @brief Computes multi-pass flexbox line wrapping, grow/shrink, and
 * alignment. */
ui_error_t ui_layout_compute_flex(struct ui_layout_node *node,
                                  float available_width) {
  struct ui_layout_node *child;
  int is_row;
  int is_wrap;
  struct ui_flex_line lines[64];
  int line_count = 0;
  float start_x;
  float start_y;
  float current_x;
  float current_y;
  int i;
  float container_main_size;
  float total_cross;
  float inner_cross;
  float free_cross;
  ui_error_t rc = UI_ERROR_NONE;

  memset(lines, 0, sizeof(lines));

  if (node->width_type == UI_LAYOUT_SIZE_PERCENTAGE) {
    node->width = (available_width * node->raw_width / 100.0f) -
                  node->margin[3] - node->margin[1];
  } else if ((node->width == 0.0f && node->width_type == UI_LAYOUT_SIZE_AUTO) &&
             node->display_outside == UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK) {
    node->width = available_width - node->margin[3] - node->margin[1];
  }

  node->content_width = node->width - node->padding[1] - node->padding[3] -
                        node->border[1] - node->border[3];

  is_row = (node->flex_direction == UI_LAYOUT_FLEX_DIRECTION_ROW ||
            node->flex_direction == UI_LAYOUT_FLEX_DIRECTION_ROW_REVERSE);
  is_wrap = (node->flex_wrap == UI_LAYOUT_FLEX_WRAP_WRAP ||
             node->flex_wrap == UI_LAYOUT_FLEX_WRAP_WRAP_REVERSE);

  container_main_size = is_row ? node->content_width : node->content_height;

  child = node->first_child;
  if (child) {
    line_count = 1;
    lines[0].first_child = child;
  }

  while (child && line_count <= 64) {
    float basis = 0.0f;
    float child_main_outer = 0.0f;
    float child_cross_outer = 0.0f;
    struct ui_flex_line *current_line = &lines[line_count - 1];

    rc = ui_layout_compute(child, node->content_width, 0.0f);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    if (child->flex_basis_type == UI_LAYOUT_SIZE_PIXELS) {
      basis = child->flex_basis;
    } else if (child->flex_basis_type == UI_LAYOUT_SIZE_AUTO) {
      basis = is_row ? child->width : child->height;
    }

    if (is_row) {
      child->width = basis;
      child->content_width = basis - child->padding[1] - child->padding[3] -
                             child->border[1] - child->border[3];
      child_main_outer = child->width + child->margin[1] + child->margin[3];
      child_cross_outer = child->height + child->margin[0] + child->margin[2];
    } else {
      child->height = basis;
      child->content_height = basis - child->padding[0] - child->padding[2] -
                              child->border[0] - child->border[0];
      child_main_outer = child->height + child->margin[0] + child->margin[2];
      child_cross_outer = child->width + child->margin[1] + child->margin[3];
    }

    if (is_wrap && current_line->child_count > 0 &&
        container_main_size > 0.0f &&
        current_line->main_size_sum + child_main_outer > container_main_size) {
      if (line_count < 64) {
        line_count++;
        current_line = &lines[line_count - 1];
        current_line->first_child = child;
      }
    }

    current_line->last_child = child;
    current_line->main_size_sum += child_main_outer;
    if (child_cross_outer > current_line->cross_max) {
      current_line->cross_max = child_cross_outer;
    }
    current_line->total_flex_grow += child->flex_grow;
    current_line->total_flex_shrink += child->flex_shrink;
    current_line->child_count++;

    child = child->next_sibling;
  }

  for (i = 0; i < line_count; i++) {
    struct ui_flex_line *line = &lines[i];
    float free_space = 0.0f;

    if (is_row) {
      free_space = node->content_width - line->main_size_sum;
    } else if (node->height > 0.0f) {
      float inner_height = node->height - node->padding[0] - node->padding[2] -
                           node->border[0] - node->border[2];
      free_space = inner_height - line->main_size_sum;
    }

    if (free_space > 0.0f && line->total_flex_grow > 0.0f) {
      child = line->first_child;
      for (;;) {
        float extra = (child->flex_grow / line->total_flex_grow) * free_space;
        if (is_row) {
          child->width += extra;
          child->content_width += extra;
          rc = ui_layout_compute(child, child->content_width, 0.0f);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        } else {
          child->height += extra;
          child->content_height += extra;
        }
        if (child == line->last_child)
          break;
        child = child->next_sibling;
      }
    } else if (free_space < 0.0f && line->total_flex_shrink > 0.0f &&
               !is_wrap) {
      child = line->first_child;
      for (;;) {
        float shrink =
            (child->flex_shrink / line->total_flex_shrink) * (-free_space);
        if (is_row) {
          child->width -= shrink;
          child->content_width -= shrink;
          rc = ui_layout_compute(child, child->content_width, 0.0f);
          if (rc != UI_ERROR_NONE) {
            return rc;
          }
        } else {
          child->height -= shrink;
          child->content_height -= shrink;
        }
        if (child == line->last_child)
          break;
        child = child->next_sibling;
      }
    }
  }

  start_x = node->padding[3] + node->border[3];
  start_y = node->padding[0] + node->border[0];

  total_cross = 0.0f;
  for (i = 0; i < line_count; i++) {
    total_cross += lines[i].cross_max;
  }

  if (is_row) {
    inner_cross = node->content_height;
    if (inner_cross <= 0.0f && node->height > 0.0f) {
      inner_cross = node->height - node->padding[0] - node->padding[2] -
                    node->border[0] - node->border[2];
    }
    if (inner_cross > total_cross) {
      free_cross = inner_cross - total_cross;
      if (node->align_content == UI_LAYOUT_ALIGN_CENTER) {
        start_y += free_cross / 2.0f;
      } else if (line_count == 1 &&
                 node->align_items == UI_LAYOUT_ALIGN_CENTER) {
        start_y += free_cross / 2.0f;
      } else if (node->align_content == UI_LAYOUT_ALIGN_END) {
        start_y += free_cross;
      } else if (line_count == 1 && node->align_items == UI_LAYOUT_ALIGN_END) {
        start_y += free_cross;
      }
    }
  } else {
    inner_cross = node->content_width;
    if (inner_cross <= 0.0f && node->width > 0.0f) {
      inner_cross = node->width - node->padding[1] - node->padding[3] -
                    node->border[1] - node->border[3];
    }
    if (inner_cross > total_cross) {
      free_cross = inner_cross - total_cross;
      if (node->align_content == UI_LAYOUT_ALIGN_CENTER) {
        start_x += free_cross / 2.0f;
      } else if (line_count == 1 &&
                 node->align_items == UI_LAYOUT_ALIGN_CENTER) {
        start_x += free_cross / 2.0f;
      } else if (node->align_content == UI_LAYOUT_ALIGN_END) {
        start_x += free_cross;
      } else if (line_count == 1 && node->align_items == UI_LAYOUT_ALIGN_END) {
        start_x += free_cross;
      }
    }
  }

  current_y = start_y;
  current_x = start_x;

  for (i = 0; i < line_count; i++) {
    struct ui_flex_line *line = &lines[i];
    float free_space = 0.0f;
    float justify_gap = 0.0f;
    float line_start_x = start_x;
    float line_start_y = start_y;

    if (is_row) {
      free_space = node->content_width - line->main_size_sum;
      line_start_y = current_y;
    } else {
      float inner_height =
          node->height > 0.0f
              ? (node->height - node->padding[0] - node->padding[2] -
                 node->border[0] - node->border[2])
              : 0.0f;
      free_space = inner_height - line->main_size_sum;
      line_start_x = current_x;
    }

    if (free_space > 0.0f) {
      if (node->justify_content == UI_LAYOUT_ALIGN_CENTER) {
        if (is_row)
          line_start_x += free_space / 2.0f;
        else
          line_start_y += free_space / 2.0f;
      } else if (node->justify_content == UI_LAYOUT_ALIGN_END) {
        if (is_row)
          line_start_x += free_space;
        else
          line_start_y += free_space;
      } else if (node->justify_content == UI_LAYOUT_ALIGN_SPACE_BETWEEN &&
                 line->child_count > 1) {
        justify_gap = free_space / (float)(line->child_count - 1);
      } else if (node->justify_content == UI_LAYOUT_ALIGN_SPACE_AROUND) {
        justify_gap = free_space / (float)line->child_count;
        if (is_row)
          line_start_x += justify_gap / 2.0f;
        else
          line_start_y += justify_gap / 2.0f;
      } else if (node->justify_content == UI_LAYOUT_ALIGN_SPACE_EVENLY) {
        justify_gap = free_space / (float)(line->child_count + 1);
        if (is_row)
          line_start_x += justify_gap;
        else
          line_start_y += justify_gap;
      }
    }

    child = line->first_child;
    for (;;) {
      enum ui_layout_alignment align = child->align_self;
      if (align == UI_LAYOUT_ALIGN_AUTO)
        align = node->align_items;

      if (is_row) {
        child->x = line_start_x + child->margin[3];
        if (align == UI_LAYOUT_ALIGN_CENTER) {
          child->y = line_start_y + (line->cross_max - child->height) / 2.0f;
        } else if (align == UI_LAYOUT_ALIGN_END) {
          child->y =
              line_start_y + line->cross_max - child->height - child->margin[2];
        } else {
          child->y = line_start_y + child->margin[0];
        }
        line_start_x +=
            child->width + child->margin[1] + child->margin[3] + justify_gap;
      } else {
        if (align == UI_LAYOUT_ALIGN_CENTER) {
          child->x = line_start_x + (line->cross_max - child->width) / 2.0f;
        } else if (align == UI_LAYOUT_ALIGN_END) {
          child->x =
              line_start_x + line->cross_max - child->width - child->margin[1];
        } else {
          child->x = line_start_x + child->margin[3];
        }
        child->y = line_start_y + child->margin[0];
        line_start_y +=
            child->height + child->margin[0] + child->margin[2] + justify_gap;
      }

      if (child == line->last_child)
        break;
      child = child->next_sibling;
    }

    if (is_row) {
      current_y += line->cross_max;
    } else {
      current_x += line->cross_max;
    }
  }

  if (node->height == 0.0f) {
    if (is_row) {
      node->content_height = current_y - start_y;
    } else {
      node->content_height = lines[0].cross_max;
    }
    node->height = node->content_height + node->padding[0] + node->padding[2] +
                   node->border[0] + node->border[2];
  }

  return rc;
}
