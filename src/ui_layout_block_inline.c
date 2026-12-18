/**
 * @file ui_layout_block_inline.c
 * @brief Normal-flow block, multi-column, and inline layout computation plus
 * visual/typography property resolution.
 */

/* clang-format off */
#include "ui_layout_internal.h"
/* clang-format on */

/** @brief Resolves typography, writing-mode, color, background, and border
 * visual properties on a layout node. */
ui_error_t
ui_layout_apply_visual_typography_props(struct ui_layout_node *node) {
  const char *val = NULL;
  float tmp = 0.0f;
  ui_error_t rc;

  rc = ui_layout_get_optional_prop(node->computed_style, "white-space", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_white_space(val, &node->white_space);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-align", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_text_align(val, &node->text_align);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "word-break", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_word_break(val, &node->word_break);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "hyphens", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_hyphens(val, &node->hyphens);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "writing-mode", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_writing_mode(val, &node->writing_mode);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "direction", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_direction(val, &node->direction);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "unicode-bidi", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_unicode_bidi(val, &node->unicode_bidi);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-orientation",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_text_orientation(val, &node->text_orientation);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "color-scheme", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_color_scheme(val, &node->color_scheme);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "print-color-adjust",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_print_color_adjust(val, &node->print_color_adjust);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "forced-color-adjust",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_forced_color_adjust(val, &node->forced_color_adjust);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "line-grid", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_line_grid(val, &node->line_grid);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "line-snap", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_line_snap(val, &node->line_snap);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "box-snap", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_box_snap(val, &node->box_snap);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "block-step-size",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    if (strcmp(val, "none") == 0) {
      node->block_step_size = 0.0f;
    } else {
      rc = ui_layout_resolve_length(val, &tmp);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      node->block_step_size = tmp;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "block-step-insert",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_block_step_insert(val, &node->block_step_insert);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "block-step-align",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_block_step_align(val, &node->block_step_align);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "block-step-round",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_block_step_round(val, &node->block_step_round);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-decoration-line",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (!val) {
    rc = ui_layout_get_optional_prop(node->computed_style, "text-decoration",
                                     &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  if (val) {
    parse_layout_text_decoration_line(val, &node->text_decoration_line);
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "text-decoration-style", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_text_decoration_style(val, &node->text_decoration_style);
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "text-decoration-color", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->text_decoration_color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-shadow", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->text_shadow, sizeof(node->text_shadow), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-emphasis-style",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->text_emphasis_style,
                          sizeof(node->text_emphasis_style), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-emphasis-color",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->text_emphasis_color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "color", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->text_color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "background-color",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->background_color);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "background-image",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_image(val, &node->background_image[0]);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->background_image_count = 1;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "box-decoration-break",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_box_decoration_break(val, &node->box_decoration_break);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "box-shadow", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_box_shadow(val, node->box_shadow, &node->box_shadow_count);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-image-source",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (!val) {
    rc =
        ui_layout_get_optional_prop(node->computed_style, "border-image", &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  if (val) {
    rc = ui_css_parse_image(val, &node->border_image_source);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "background-size",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_parse_background_size(val, &node->background_size[0]);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "background-repeat",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_background_repeat_single(val, &node->background_repeat_x[0]);
    node->background_repeat_y[0] = node->background_repeat_x[0];
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-radius", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_parse_border_radius(val, node->border_radius);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "border-top-left-radius", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border_radius[0][0] = tmp;
    node->border_radius[0][1] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "border-top-right-radius", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border_radius[1][0] = tmp;
    node->border_radius[1][1] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "border-bottom-right-radius", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border_radius[2][0] = tmp;
    node->border_radius[2][1] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "border-bottom-left-radius", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border_radius[3][0] = tmp;
    node->border_radius[3][1] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-top-color",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->border_color[0]);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-right-color",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->border_color[1]);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-bottom-color",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->border_color[2]);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-left-color",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_css_parse_color(val, &node->border_color[3]);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "text-emphasis-position", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->text_emphasis_position,
                          sizeof(node->text_emphasis_position), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "font-family", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->font_family, sizeof(node->font_family), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "font-weight", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_font_weight(val, &node->font_weight);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "font-style", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_font_style(val, &node->font_style);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "font-size", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->font_size = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "text-size-adjust",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_parse_text_size_adjust(val, &node->text_size_adjust);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "font-stretch", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_font_stretch(val, &node->font_stretch);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "font-variant", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->font_variant, sizeof(node->font_variant), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "font-feature-settings", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->font_feature_settings,
                          sizeof(node->font_feature_settings), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style,
                                   "font-variation-settings", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->font_variation_settings,
                          sizeof(node->font_variation_settings), val);
  }

  return UI_ERROR_NONE;
}

/** @brief Computes normal-flow block, multi-column, and inline child layout. */
ui_error_t ui_layout_compute_block(struct ui_layout_node *node,
                                   float available_width) {
  struct ui_layout_node *child;
  float current_y = 0.0f;
  float current_x = 0.0f;
  float total_height = 0.0f;
  float actual_column_width;
  int actual_column_count;
  ui_error_t rc = UI_ERROR_NONE;

  if (node->width_type == UI_LAYOUT_SIZE_PERCENTAGE) {
    node->width = (available_width * node->raw_width / 100.0f) -
                  node->margin[3] - node->margin[1];
  } else if ((node->width == 0.0f && node->width_type == UI_LAYOUT_SIZE_AUTO) &&
             node->display_outside == UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK) {
    node->width = available_width - node->margin[3] - node->margin[1];
  }

  if (node->width_type == UI_LAYOUT_SIZE_MIN_CONTENT ||
      node->width_type == UI_LAYOUT_SIZE_MAX_CONTENT ||
      node->width_type == UI_LAYOUT_SIZE_FIT_CONTENT) {
    float intrinsic_min_width = 0.0f;
    float intrinsic_max_width = 0.0f;
    struct ui_layout_node *calc_child = node->first_child;

    while (calc_child) {
      float child_min = 20.0f;
      float child_max = 100.0f;
      intrinsic_min_width =
          child_min > intrinsic_min_width ? child_min : intrinsic_min_width;
      if (child_max > intrinsic_max_width)
        intrinsic_max_width = child_max;
      calc_child = calc_child->next_sibling;
    }

    if (node->width_type == UI_LAYOUT_SIZE_MIN_CONTENT) {
      node->width = intrinsic_min_width + node->padding[1] + node->padding[3] +
                    node->border[1] + node->border[3];
    } else if (node->width_type == UI_LAYOUT_SIZE_MAX_CONTENT) {
      node->width = intrinsic_max_width + node->padding[1] + node->padding[3] +
                    node->border[1] + node->border[3];
    } else {
      float available_inner = available_width - node->margin[1] -
                              node->margin[3] - node->padding[1] -
                              node->padding[3] - node->border[1] -
                              node->border[3];
      float fit = intrinsic_max_width;
      if (fit > available_inner)
        fit = available_inner;
      if (fit < intrinsic_min_width)
        fit = intrinsic_min_width;
      node->width = fit + node->padding[1] + node->padding[3] +
                    node->border[1] + node->border[3];
    }
  }

  if (node->aspect_ratio > 0.0f && node->height == 0.0f) {
    node->height = node->width / node->aspect_ratio;
    node->content_height = node->height - node->padding[0] - node->padding[2] -
                           node->border[0] - node->border[2];
  }

  node->content_width = node->width - node->padding[1] - node->padding[3] -
                        node->border[1] - node->border[3];

  actual_column_width = node->content_width;
  actual_column_count = 1;

  if (node->column_count > 1 || node->column_width > 0.0f) {
    if (node->column_width > 0.0f) {
      actual_column_count = (int)((node->content_width + node->column_gap) /
                                  (node->column_width + node->column_gap));
    } else {
      actual_column_count = node->column_count;
    }
    if (actual_column_count < 1)
      actual_column_count = 1;
    actual_column_width =
        (node->content_width -
         (float)(actual_column_count - 1) * node->column_gap) /
        (float)actual_column_count;
  }

  current_x = node->padding[3] + node->border[3];
  current_y = node->padding[0] + node->border[0];

  child = node->first_child;
  while (child) {
    float child_available_width = actual_column_width;

    if (child->break_before == UI_LAYOUT_BREAK_COLUMN ||
        child->break_before == UI_LAYOUT_BREAK_PAGE ||
        child->break_before == UI_LAYOUT_BREAK_ALWAYS) {
      if (actual_column_count > 1) {
        current_x += actual_column_width + node->column_gap;
        current_y = node->padding[0] + node->border[0];
      }
    }

    if (node->margin_trim == UI_LAYOUT_MARGIN_TRIM_ALL ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_BLOCK ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_BLOCK_START) {
      if (child == node->first_child) {
        child->margin[0] = 0.0f;
      }
    }
    if (node->margin_trim == UI_LAYOUT_MARGIN_TRIM_ALL ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_BLOCK ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_BLOCK_END) {
      if (child == node->last_child) {
        child->margin[2] = 0.0f;
      }
    }
    if (node->margin_trim == UI_LAYOUT_MARGIN_TRIM_ALL ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_INLINE ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_INLINE_START) {
      if (child == node->first_child) {
        child->margin[3] = 0.0f;
      }
    }
    if (node->margin_trim == UI_LAYOUT_MARGIN_TRIM_ALL ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_INLINE ||
        node->margin_trim == UI_LAYOUT_MARGIN_TRIM_INLINE_END) {
      if (child == node->last_child) {
        child->margin[1] = 0.0f;
      }
    }

    if (child->display_outside == UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK) {
      child->x = current_x + child->margin[3];
      child->y = current_y + child->margin[0];

      rc = ui_layout_compute(child, child_available_width, 0.0f);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      current_y = child->y + child->height + child->margin[2];
    } else if (child->display_outside == UI_LAYOUT_DISPLAY_OUTSIDE_INLINE) {
      child->x = current_x + child->margin[3];
      child->y = current_y + child->margin[0];

      rc = ui_layout_compute(child, child_available_width, 0.0f);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      current_x = child->x + child->width + child->margin[1];
      if (child->height + child->margin[0] + child->margin[2] > total_height) {
        total_height = child->height + child->margin[0] + child->margin[2];
      }
      if (child->next_sibling && child->next_sibling->display_outside ==
                                     UI_LAYOUT_DISPLAY_OUTSIDE_BLOCK) {
        current_y += total_height;
        current_x = node->padding[3] + node->border[3];
        total_height = 0.0f;
      }
    }

    if (child->break_after == UI_LAYOUT_BREAK_COLUMN ||
        child->break_after == UI_LAYOUT_BREAK_PAGE ||
        child->break_after == UI_LAYOUT_BREAK_ALWAYS) {
      if (actual_column_count > 1) {
        current_x += actual_column_width + node->column_gap;
        current_y = node->padding[0] + node->border[0];
      }
    }

    child = child->next_sibling;
  }

  if (total_height > 0.0f) {
    current_y += total_height;
  }

  if (node->height == 0.0f) {
    node->content_height = current_y - (node->padding[0] + node->border[0]);
    node->height = node->content_height + node->padding[0] + node->padding[2] +
                   node->border[0] + node->border[2];

    if (node->height < node->min_height) {
      node->height = node->min_height;
    }

    node->content_height = node->height - node->padding[0] - node->padding[2] -
                           node->border[0] - node->border[2];
  } else {
    float actual_children_height =
        current_y - (node->padding[0] + node->border[0]);
    if (node->overflow_y == UI_LAYOUT_OVERFLOW_SCROLL ||
        (node->overflow_y == UI_LAYOUT_OVERFLOW_AUTO &&
         actual_children_height > node->content_height)) {
      node->scrollbar_width = 16.0f;
    }
  }

  if (node->width > 0.0f) {
    /* Width overflow check placeholder */
  }

  return rc;
}
