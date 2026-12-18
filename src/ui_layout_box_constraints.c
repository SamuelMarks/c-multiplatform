/**
 * @file ui_layout_box_constraints.c
 * @brief CSS box-model initialization, margins, paddings, borders, positioning,
 * stacking contexts, and min/max dimension clamping.
 */

/* clang-format off */
#include "ui_layout_internal.h"
/* clang-format on */

/**
 * @brief Initializes all CSS box-model, typography, and layout fields on a node
 * to their CSS initial values.
 * @param[in,out] node Target layout node.
 */
static void write_layout_box_defaults(struct ui_layout_node *node) {
  int i;

  for (i = 0; i < 4; i++) {
    node->margin[i] = 0.0f;
    node->padding[i] = 0.0f;
    node->border[i] = 0.0f;
  }
  node->content_width = 0.0f;
  node->content_height = 0.0f;
  node->min_width = 0.0f;
  node->max_width = -1.0f;
  node->min_height = 0.0f;
  node->max_height = -1.0f;
  node->scrollbar_width = 0.0f;
  node->scrollbar_height = 0.0f;
  node->overflow_x = UI_LAYOUT_OVERFLOW_VISIBLE;
  node->overflow_y = UI_LAYOUT_OVERFLOW_VISIBLE;
  node->justify_content = UI_LAYOUT_ALIGN_NORMAL;
  node->align_items = UI_LAYOUT_ALIGN_NORMAL;
  node->align_self = UI_LAYOUT_ALIGN_AUTO;
  node->align_content = UI_LAYOUT_ALIGN_NORMAL;
  node->flex_direction = UI_LAYOUT_FLEX_DIRECTION_ROW;
  node->flex_wrap = UI_LAYOUT_FLEX_WRAP_NOWRAP;
  node->flex_grow = 0.0f;
  node->flex_shrink = 1.0f;
  node->flex_basis = 0.0f;
  node->flex_basis_type = UI_LAYOUT_SIZE_AUTO;
  node->width_type = UI_LAYOUT_SIZE_AUTO;
  node->height_type = UI_LAYOUT_SIZE_AUTO;
  node->raw_width = 0.0f;
  node->raw_height = 0.0f;
  node->margin_trim = UI_LAYOUT_MARGIN_TRIM_NONE;
  node->aspect_ratio = 0.0f;

  node->wrap_flow = UI_LAYOUT_WRAP_FLOW_AUTO;
  node->wrap_through = UI_LAYOUT_WRAP_THROUGH_WRAP;
  node->flow_into[0] = '\0';
  node->flow_from[0] = '\0';

  node->position = UI_LAYOUT_POSITION_STATIC;
  node->top = 0.0f;
  node->right = 0.0f;
  node->bottom = 0.0f;
  node->left = 0.0f;
  node->top_type = UI_LAYOUT_SIZE_AUTO;
  node->right_type = UI_LAYOUT_SIZE_AUTO;
  node->bottom_type = UI_LAYOUT_SIZE_AUTO;
  node->left_type = UI_LAYOUT_SIZE_AUTO;
  node->z_index = 0;
  node->opacity = 1.0f;
  node->transform[0] = '\0';
  node->is_stacking_context = 0;

  node->white_space = UI_LAYOUT_WHITE_SPACE_NORMAL;
  node->text_align = UI_LAYOUT_TEXT_ALIGN_START;
  node->word_break = UI_LAYOUT_WORD_BREAK_NORMAL;
  node->hyphens = UI_LAYOUT_HYPHENS_MANUAL;

  node->writing_mode = UI_LAYOUT_WRITING_MODE_HORIZONTAL_TB;
  node->direction = UI_LAYOUT_DIRECTION_LTR;
  node->unicode_bidi = UI_LAYOUT_UNICODE_BIDI_NORMAL;
  node->text_orientation = UI_LAYOUT_TEXT_ORIENTATION_MIXED;

  node->color_scheme = UI_LAYOUT_COLOR_SCHEME_NORMAL;
  node->print_color_adjust = UI_LAYOUT_PRINT_COLOR_ADJUST_ECONOMY;
  node->forced_color_adjust = UI_LAYOUT_FORCED_COLOR_ADJUST_AUTO;

  node->line_grid = UI_LAYOUT_LINE_GRID_MATCH_PARENT;
  node->line_snap = UI_LAYOUT_LINE_SNAP_NONE;
  node->box_snap = UI_LAYOUT_BOX_SNAP_NONE;
  node->block_step_size = 0.0f;
  node->block_step_insert = UI_LAYOUT_BLOCK_STEP_INSERT_MARGIN;
  node->block_step_align = UI_LAYOUT_BLOCK_STEP_ALIGN_AUTO;
  node->block_step_round = UI_LAYOUT_BLOCK_STEP_ROUND_UP;

  node->text_decoration_line = UI_LAYOUT_TEXT_DECORATION_LINE_NONE;
  node->text_decoration_style = UI_LAYOUT_TEXT_DECORATION_STYLE_SOLID;
  node->text_shadow[0] = '\0';
  node->text_emphasis_style[0] = '\0';
  node->text_emphasis_position[0] = '\0';

  node->text_decoration_color.space = UI_CSS_COLOR_SPACE_SRGB;
  node->text_decoration_color.components[0] = 0.0f;
  node->text_decoration_color.components[1] = 0.0f;
  node->text_decoration_color.components[2] = 0.0f;
  node->text_decoration_color.components[3] = 1.0f;

  node->text_emphasis_color.space = UI_CSS_COLOR_SPACE_SRGB;
  node->text_emphasis_color.components[0] = 0.0f;
  node->text_emphasis_color.components[1] = 0.0f;
  node->text_emphasis_color.components[2] = 0.0f;
  node->text_emphasis_color.components[3] = 1.0f;

  node->text_color.space = UI_CSS_COLOR_SPACE_SRGB;
  node->text_color.components[0] = 0.0f;
  node->text_color.components[1] = 0.0f;
  node->text_color.components[2] = 0.0f;
  node->text_color.components[3] = 1.0f;

  node->background_color.space = UI_CSS_COLOR_SPACE_SRGB;
  node->background_color.components[0] = 0.0f;
  node->background_color.components[1] = 0.0f;
  node->background_color.components[2] = 0.0f;
  node->background_color.components[3] = 0.0f;

  node->box_decoration_break = UI_LAYOUT_BOX_DECORATION_BREAK_SLICE;
  node->box_shadow_count = 0;
  for (i = 0; i < 4; i++) {
    node->box_shadow[i].color.space = UI_CSS_COLOR_SPACE_SRGB;
  }
  node->border_image_source.type = UI_CSS_IMAGE_NONE;

  node->background_image_count = 0;
  for (i = 0; i < 4; i++) {
    node->background_image[i].type = UI_CSS_IMAGE_NONE;
    node->background_size[i].type_x = UI_LAYOUT_BACKGROUND_SIZE_AUTO;
    node->background_size[i].type_y = UI_LAYOUT_BACKGROUND_SIZE_AUTO;
    node->background_size[i].x = 0.0f;
    node->background_size[i].y = 0.0f;
    node->background_repeat_x[i] = UI_LAYOUT_BACKGROUND_REPEAT_REPEAT;
    node->background_repeat_y[i] = UI_LAYOUT_BACKGROUND_REPEAT_REPEAT;
  }

  for (i = 0; i < 4; i++) {
    node->border_color[i].space = UI_CSS_COLOR_SPACE_SRGB;
    node->border_color[i].components[0] = 0.0f;
    node->border_color[i].components[1] = 0.0f;
    node->border_color[i].components[2] = 0.0f;
    node->border_color[i].components[3] = 0.0f;
    node->border_radius[i][0] = 0.0f;
    node->border_radius[i][1] = 0.0f;
  }

  node->font_family[0] = '\0';
  node->font_weight = 400;
  node->font_style = UI_LAYOUT_FONT_STYLE_NORMAL;
  node->font_size = 16.0f;
  node->font_stretch = UI_LAYOUT_FONT_STRETCH_NORMAL;
  node->text_size_adjust.type = UI_LAYOUT_TEXT_SIZE_ADJUST_AUTO;
  node->text_size_adjust.percentage = 100.0f;
  node->font_variant[0] = '\0';
  node->font_feature_settings[0] = '\0';
  node->font_variation_settings[0] = '\0';

  node->break_before = UI_LAYOUT_BREAK_AUTO;
  node->break_after = UI_LAYOUT_BREAK_AUTO;
  node->break_inside = UI_LAYOUT_BREAK_AUTO;
  node->orphans = 2;
  node->widows = 2;

  node->column_count = 0;
  node->column_width = 0.0f;
  node->column_gap = 0.0f;
}

/**
 * @brief Resolves CSS edge spacing (`margin`, `padding`, `border-*-width`) and
 * min/max sizing constraints on a layout node.
 * @param[in,out] node Target layout node with non-NULL `computed_style`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t
ui_layout_apply_spacing_and_limits(struct ui_layout_node *node) {
  const char *val = NULL;
  float tmp = 0.0f;
  ui_error_t rc;

  rc = ui_layout_get_optional_prop(node->computed_style, "margin", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_parse_shorthand_4(val, node->margin);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "margin-top", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->margin[0] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "margin-right", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->margin[1] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "margin-bottom", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->margin[2] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "margin-left", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->margin[3] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "padding", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_parse_shorthand_4(val, node->padding);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "padding-top", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->padding[0] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "padding-right", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->padding[1] = tmp;
  }

  rc =
      ui_layout_get_optional_prop(node->computed_style, "padding-bottom", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->padding[2] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "padding-left", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->padding[3] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-width", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_parse_shorthand_4(val, node->border);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-top-width",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border[0] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-right-width",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border[1] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-bottom-width",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border[2] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "border-left-width",
                                   &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->border[3] = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "min-width", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->min_width = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "max-width", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val && strcmp(val, "none") != 0) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->max_width = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "min-height", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->min_height = tmp;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "max-height", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val && strcmp(val, "none") != 0) {
    rc = ui_layout_resolve_length(val, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->max_height = tmp;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Resolves exclusions, regions, positioning, stacking context, explicit
 * `width`/`height`, and min/max clamping on a layout node.
 * @param[in,out] node Target layout node with non-NULL `computed_style`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t
ui_layout_apply_position_and_dimensions(struct ui_layout_node *node) {
  const char *val = NULL;
  int is_border_box = 0;
  int z_index_is_auto = 1;
  int has_transform = 0;
  float parsed_val = 0.0f;
  enum ui_layout_size_type type = UI_LAYOUT_SIZE_AUTO;
  ui_error_t rc;

  rc = ui_layout_get_optional_prop(node->computed_style, "margin-trim", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_margin_trim(val, &node->margin_trim);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "aspect-ratio", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_aspect_ratio(val, &node->aspect_ratio);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "wrap-flow", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_wrap_flow(val, &node->wrap_flow);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "wrap-through", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    parse_layout_wrap_through(val, &node->wrap_through);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "flow-into", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->flow_into, sizeof(node->flow_into), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "flow-from", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->flow_from, sizeof(node->flow_from), val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "box-sizing", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val && strcmp(val, "border-box") == 0) {
    is_border_box = 1;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "position", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    if (strcmp(val, "relative") == 0)
      node->position = UI_LAYOUT_POSITION_RELATIVE;
    else if (strcmp(val, "absolute") == 0)
      node->position = UI_LAYOUT_POSITION_ABSOLUTE;
    else if (strcmp(val, "fixed") == 0)
      node->position = UI_LAYOUT_POSITION_FIXED;
    else if (strcmp(val, "sticky") == 0)
      node->position = UI_LAYOUT_POSITION_STICKY;
    else
      node->position = UI_LAYOUT_POSITION_STATIC;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "z-index", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val && strcmp(val, "auto") != 0) {
    node->z_index = atoi(val);
    z_index_is_auto = 0;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "top", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_val, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->top_type = type;
    node->top = parsed_val;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "right", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_val, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->right_type = type;
    node->right = parsed_val;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "bottom", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_val, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->bottom_type = type;
    node->bottom = parsed_val;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "left", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_val, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->left_type = type;
    node->left = parsed_val;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "opacity", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    node->opacity = (float)atof(val);
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "transform", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    write_layout_copy_str(node->transform, sizeof(node->transform), val);
    if (strcmp(val, "none") != 0) {
      has_transform = 1;
    }
  }

  if (node->position == UI_LAYOUT_POSITION_FIXED ||
      node->position == UI_LAYOUT_POSITION_STICKY) {
    node->is_stacking_context = 1;
  }
  if ((node->position == UI_LAYOUT_POSITION_ABSOLUTE ||
       node->position == UI_LAYOUT_POSITION_RELATIVE) &&
      !z_index_is_auto) {
    node->is_stacking_context = 1;
  }
  if (node->opacity < 1.0f) {
    node->is_stacking_context = 1;
  }
  if (has_transform) {
    node->is_stacking_context = 1;
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "width", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_val, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->width_type = type;
    node->raw_width = parsed_val;
    if (type == UI_LAYOUT_SIZE_PIXELS) {
      float extra_x = node->padding[1] + node->padding[3] + node->border[1] +
                      node->border[3];
      if (is_border_box) {
        node->width = parsed_val;
        node->content_width = parsed_val - extra_x;
      } else {
        node->content_width = parsed_val;
        node->width = node->content_width + extra_x;
      }
    }
  }

  if (node->width > 0.0f) {
    if (node->width < node->min_width) {
      node->width = node->min_width;
      node->content_width = node->width - (node->padding[1] + node->padding[3] +
                                           node->border[1] + node->border[3]);
    }
    if (node->max_width >= 0.0f && node->width > node->max_width) {
      node->width = node->max_width;
      node->content_width = node->width - (node->padding[1] + node->padding[3] +
                                           node->border[1] + node->border[3]);
    }
  }

  rc = ui_layout_get_optional_prop(node->computed_style, "height", &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (val) {
    rc = ui_layout_resolve_size(val, &parsed_val, &type);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    node->height_type = type;
    node->raw_height = parsed_val;
    if (type == UI_LAYOUT_SIZE_PIXELS) {
      float extra_y = node->padding[0] + node->padding[2] + node->border[0] +
                      node->border[2];
      if (is_border_box) {
        node->height = parsed_val;
        node->content_height = parsed_val - extra_y;
      } else {
        node->content_height = parsed_val;
        node->height = node->content_height + extra_y;
      }
    }
  }

  if (node->height > 0.0f) {
    if (node->height < node->min_height) {
      node->height = node->min_height;
      node->content_height =
          node->height - (node->padding[0] + node->padding[2] +
                          node->border[0] + node->border[2]);
    }
    if (node->max_height >= 0.0f && node->height > node->max_height) {
      node->height = node->max_height;
      node->content_height =
          node->height - (node->padding[0] + node->padding[2] +
                          node->border[0] + node->border[2]);
    }
  }

  return UI_ERROR_NONE;
}

/** @brief Initializes defaults and resolves all CSS box-model metrics. */
ui_error_t ui_layout_compute_box_model(struct ui_layout_node *node) {
  ui_error_t rc;

  write_layout_box_defaults(node);
  if (!node->computed_style) {
    return UI_ERROR_NONE;
  }

  rc = ui_layout_apply_visual_typography_props(node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_layout_apply_flow_flex_props(node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_layout_apply_spacing_and_limits(node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_layout_apply_position_and_dimensions(node);
}
