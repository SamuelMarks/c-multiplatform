/**
 * @file ui_layout_parse_flex_grid.c
 * @brief CSS flexbox, alignment, writing-mode, line-grid, block-step, color
 * adjustment, and font keyword parsers.
 */

/* clang-format off */
#include "ui_layout_internal.h"
/* clang-format on */

/** @brief Parses a CSS writing-mode keyword. */
void parse_layout_writing_mode(const char *val,
                               enum ui_layout_writing_mode *out_val) {
  if (strcmp(val, "horizontal-tb") == 0) {
    *out_val = UI_LAYOUT_WRITING_MODE_HORIZONTAL_TB;
  } else if (strcmp(val, "vertical-rl") == 0) {
    *out_val = UI_LAYOUT_WRITING_MODE_VERTICAL_RL;
  } else if (strcmp(val, "vertical-lr") == 0) {
    *out_val = UI_LAYOUT_WRITING_MODE_VERTICAL_LR;
  } else {
    *out_val = UI_LAYOUT_WRITING_MODE_HORIZONTAL_TB;
  }
}

/** @brief Parses a CSS direction keyword. */
void parse_layout_direction(const char *val,
                            enum ui_layout_direction *out_val) {
  if (strcmp(val, "ltr") == 0) {
    *out_val = UI_LAYOUT_DIRECTION_LTR;
  } else if (strcmp(val, "rtl") == 0) {
    *out_val = UI_LAYOUT_DIRECTION_RTL;
  } else {
    *out_val = UI_LAYOUT_DIRECTION_LTR;
  }
}

/** @brief Parses a CSS unicode-bidi keyword. */
void parse_layout_unicode_bidi(const char *val,
                               enum ui_layout_unicode_bidi *out_val) {
  if (strcmp(val, "normal") == 0) {
    *out_val = UI_LAYOUT_UNICODE_BIDI_NORMAL;
  } else if (strcmp(val, "embed") == 0) {
    *out_val = UI_LAYOUT_UNICODE_BIDI_EMBED;
  } else if (strcmp(val, "bidi-override") == 0) {
    *out_val = UI_LAYOUT_UNICODE_BIDI_BIDI_OVERRIDE;
  } else if (strcmp(val, "isolate") == 0) {
    *out_val = UI_LAYOUT_UNICODE_BIDI_ISOLATE;
  } else if (strcmp(val, "isolate-override") == 0) {
    *out_val = UI_LAYOUT_UNICODE_BIDI_ISOLATE_OVERRIDE;
  } else if (strcmp(val, "plaintext") == 0) {
    *out_val = UI_LAYOUT_UNICODE_BIDI_PLAINTEXT;
  } else {
    *out_val = UI_LAYOUT_UNICODE_BIDI_NORMAL;
  }
}

/** @brief Parses a CSS line-grid keyword. */
void parse_layout_line_grid(const char *val,
                            enum ui_layout_line_grid *out_val) {
  if (strcmp(val, "create") == 0) {
    *out_val = UI_LAYOUT_LINE_GRID_CREATE;
  } else {
    *out_val = UI_LAYOUT_LINE_GRID_MATCH_PARENT;
  }
}

/** @brief Parses a CSS line-snap keyword. */
void parse_layout_line_snap(const char *val,
                            enum ui_layout_line_snap *out_val) {
  if (strcmp(val, "baseline") == 0) {
    *out_val = UI_LAYOUT_LINE_SNAP_BASELINE;
  } else if (strcmp(val, "contain") == 0) {
    *out_val = UI_LAYOUT_LINE_SNAP_CONTAIN;
  } else {
    *out_val = UI_LAYOUT_LINE_SNAP_NONE;
  }
}

/** @brief Parses a CSS box-snap keyword. */
void parse_layout_box_snap(const char *val, enum ui_layout_box_snap *out_val) {
  if (strcmp(val, "block-start") == 0) {
    *out_val = UI_LAYOUT_BOX_SNAP_BLOCK_START;
  } else if (strcmp(val, "block-end") == 0) {
    *out_val = UI_LAYOUT_BOX_SNAP_BLOCK_END;
  } else if (strcmp(val, "center") == 0) {
    *out_val = UI_LAYOUT_BOX_SNAP_CENTER;
  } else if (strcmp(val, "baseline") == 0) {
    *out_val = UI_LAYOUT_BOX_SNAP_BASELINE;
  } else {
    *out_val = UI_LAYOUT_BOX_SNAP_NONE;
  }
}

/** @brief Parses a CSS block-step-insert keyword. */
void parse_layout_block_step_insert(const char *val,
                                    enum ui_layout_block_step_insert *out_val) {
  if (strcmp(val, "padding") == 0) {
    *out_val = UI_LAYOUT_BLOCK_STEP_INSERT_PADDING;
  } else {
    *out_val = UI_LAYOUT_BLOCK_STEP_INSERT_MARGIN;
  }
}

/** @brief Parses a CSS block-step-align keyword. */
void parse_layout_block_step_align(const char *val,
                                   enum ui_layout_block_step_align *out_val) {
  if (strcmp(val, "center") == 0) {
    *out_val = UI_LAYOUT_BLOCK_STEP_ALIGN_CENTER;
  } else if (strcmp(val, "start") == 0) {
    *out_val = UI_LAYOUT_BLOCK_STEP_ALIGN_START;
  } else if (strcmp(val, "end") == 0) {
    *out_val = UI_LAYOUT_BLOCK_STEP_ALIGN_END;
  } else {
    *out_val = UI_LAYOUT_BLOCK_STEP_ALIGN_AUTO;
  }
}

/** @brief Parses a CSS block-step-round keyword. */
void parse_layout_block_step_round(const char *val,
                                   enum ui_layout_block_step_round *out_val) {
  if (strcmp(val, "down") == 0) {
    *out_val = UI_LAYOUT_BLOCK_STEP_ROUND_DOWN;
  } else if (strcmp(val, "nearest") == 0) {
    *out_val = UI_LAYOUT_BLOCK_STEP_ROUND_NEAREST;
  } else {
    *out_val = UI_LAYOUT_BLOCK_STEP_ROUND_UP;
  }
}

/** @brief Parses a CSS color-scheme declaration into bitmask flags. */
void parse_layout_color_scheme(const char *val,
                               enum ui_layout_color_scheme *out_val) {
  int mask = UI_LAYOUT_COLOR_SCHEME_NORMAL;
  if (strcmp(val, "normal") == 0) {
    *out_val = UI_LAYOUT_COLOR_SCHEME_NORMAL;
    return;
  }
  if (strstr(val, "light") != NULL)
    mask |= UI_LAYOUT_COLOR_SCHEME_LIGHT;
  if (strstr(val, "dark") != NULL)
    mask |= UI_LAYOUT_COLOR_SCHEME_DARK;
  *out_val = (enum ui_layout_color_scheme)mask;
}

/** @brief Parses a CSS print-color-adjust keyword. */
void parse_layout_print_color_adjust(
    const char *val, enum ui_layout_print_color_adjust *out_val) {
  if (strcmp(val, "exact") == 0) {
    *out_val = UI_LAYOUT_PRINT_COLOR_ADJUST_EXACT;
  } else {
    *out_val = UI_LAYOUT_PRINT_COLOR_ADJUST_ECONOMY;
  }
}

/** @brief Parses a CSS forced-color-adjust keyword. */
void parse_layout_forced_color_adjust(
    const char *val, enum ui_layout_forced_color_adjust *out_val) {
  if (strcmp(val, "none") == 0) {
    *out_val = UI_LAYOUT_FORCED_COLOR_ADJUST_NONE;
  } else if (strcmp(val, "preserve-parent-color") == 0) {
    *out_val = UI_LAYOUT_FORCED_COLOR_ADJUST_PRESERVE_PARENT_COLOR;
  } else {
    *out_val = UI_LAYOUT_FORCED_COLOR_ADJUST_AUTO;
  }
}

/** @brief Parses a CSS text-orientation keyword. */
void parse_layout_text_orientation(const char *val,
                                   enum ui_layout_text_orientation *out_val) {
  if (strcmp(val, "mixed") == 0) {
    *out_val = UI_LAYOUT_TEXT_ORIENTATION_MIXED;
  } else if (strcmp(val, "upright") == 0) {
    *out_val = UI_LAYOUT_TEXT_ORIENTATION_UPRIGHT;
  } else if (strcmp(val, "sideways") == 0) {
    *out_val = UI_LAYOUT_TEXT_ORIENTATION_SIDEWAYS;
  } else {
    *out_val = UI_LAYOUT_TEXT_ORIENTATION_MIXED;
  }
}

/** @brief Parses CSS text-decoration-line flags. */
void parse_layout_text_decoration_line(const char *val, int *out_val) {
  int mask = UI_LAYOUT_TEXT_DECORATION_LINE_NONE;
  if (strcmp(val, "none") == 0) {
    *out_val = mask;
    return;
  }
  if (strstr(val, "underline") != NULL)
    mask |= UI_LAYOUT_TEXT_DECORATION_LINE_UNDERLINE;
  if (strstr(val, "overline") != NULL)
    mask |= UI_LAYOUT_TEXT_DECORATION_LINE_OVERLINE;
  if (strstr(val, "line-through") != NULL)
    mask |= UI_LAYOUT_TEXT_DECORATION_LINE_LINE_THROUGH;
  if (strstr(val, "blink") != NULL)
    mask |= UI_LAYOUT_TEXT_DECORATION_LINE_BLINK;
  *out_val = mask;
}

/** @brief Parses a CSS text-decoration-style keyword. */
void parse_layout_text_decoration_style(
    const char *val, enum ui_layout_text_decoration_style *out_val) {
  if (strcmp(val, "double") == 0) {
    *out_val = UI_LAYOUT_TEXT_DECORATION_STYLE_DOUBLE;
  } else if (strcmp(val, "dotted") == 0) {
    *out_val = UI_LAYOUT_TEXT_DECORATION_STYLE_DOTTED;
  } else if (strcmp(val, "dashed") == 0) {
    *out_val = UI_LAYOUT_TEXT_DECORATION_STYLE_DASHED;
  } else if (strcmp(val, "wavy") == 0) {
    *out_val = UI_LAYOUT_TEXT_DECORATION_STYLE_WAVY;
  } else {
    *out_val = UI_LAYOUT_TEXT_DECORATION_STYLE_SOLID;
  }
}

/** @brief Parses a CSS font-style keyword. */
void parse_layout_font_style(const char *val,
                             enum ui_layout_font_style *out_val) {
  if (strcmp(val, "italic") == 0) {
    *out_val = UI_LAYOUT_FONT_STYLE_ITALIC;
  } else if (strcmp(val, "oblique") == 0) {
    *out_val = UI_LAYOUT_FONT_STYLE_OBLIQUE;
  } else {
    *out_val = UI_LAYOUT_FONT_STYLE_NORMAL;
  }
}

/** @brief Parses a CSS font-stretch keyword. */
void parse_layout_font_stretch(const char *val,
                               enum ui_layout_font_stretch *out_val) {
  if (strcmp(val, "ultra-condensed") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_ULTRA_CONDENSED;
  } else if (strcmp(val, "extra-condensed") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_EXTRA_CONDENSED;
  } else if (strcmp(val, "condensed") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_CONDENSED;
  } else if (strcmp(val, "semi-condensed") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_SEMI_CONDENSED;
  } else if (strcmp(val, "semi-expanded") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_SEMI_EXPANDED;
  } else if (strcmp(val, "expanded") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_EXPANDED;
  } else if (strcmp(val, "extra-expanded") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_EXTRA_EXPANDED;
  } else if (strcmp(val, "ultra-expanded") == 0) {
    *out_val = UI_LAYOUT_FONT_STRETCH_ULTRA_EXPANDED;
  } else {
    *out_val = UI_LAYOUT_FONT_STRETCH_NORMAL;
  }
}

/** @brief Parses a CSS font-weight keyword or numeric weight. */
void parse_layout_font_weight(const char *val, int *out_val) {
  if (strcmp(val, "normal") == 0) {
    *out_val = 400;
  } else if (strcmp(val, "bold") == 0) {
    *out_val = 700;
  } else if (strcmp(val, "bolder") == 0) {
    *out_val = 900;
  } else if (strcmp(val, "lighter") == 0) {
    *out_val = 100;
  } else {
    *out_val = atoi(val);
  }
}

/** @brief Parses a CSS text-size-adjust declaration. */
ui_error_t ui_layout_parse_text_size_adjust(
    const char *val, struct ui_layout_text_size_adjust *out_adjust) {
  struct ui_css_value parsed_val;

  out_adjust->type = UI_LAYOUT_TEXT_SIZE_ADJUST_AUTO;
  out_adjust->percentage = 100.0f;
  if (strcmp(val, "auto") == 0) {
    out_adjust->type = UI_LAYOUT_TEXT_SIZE_ADJUST_AUTO;
  } else if (strcmp(val, "none") == 0) {
    out_adjust->type = UI_LAYOUT_TEXT_SIZE_ADJUST_NONE;
  } else {
    ui_error_t pv_rc = ui_css_parse_value(val, &parsed_val);
    if (pv_rc != UI_ERROR_NONE) {
      return pv_rc;
    }
    if (parsed_val.unit == UI_CSS_UNIT_PERCENT) {
      out_adjust->type = UI_LAYOUT_TEXT_SIZE_ADJUST_PERCENTAGE;
      out_adjust->percentage = parsed_val.value;
    }
  }
  return UI_ERROR_NONE;
}

/** @brief Parses a CSS Box Alignment keyword. */
void parse_layout_alignment(const char *val,
                            enum ui_layout_alignment default_val,
                            enum ui_layout_alignment *out_val) {
  if (strcmp(val, "auto") == 0) {
    *out_val = UI_LAYOUT_ALIGN_AUTO;
  } else if (strcmp(val, "normal") == 0) {
    *out_val = UI_LAYOUT_ALIGN_NORMAL;
  } else if (strcmp(val, "start") == 0 || strcmp(val, "flex-start") == 0) {
    *out_val = UI_LAYOUT_ALIGN_START;
  } else if (strcmp(val, "end") == 0 || strcmp(val, "flex-end") == 0) {
    *out_val = UI_LAYOUT_ALIGN_END;
  } else if (strcmp(val, "center") == 0) {
    *out_val = UI_LAYOUT_ALIGN_CENTER;
  } else if (strcmp(val, "stretch") == 0) {
    *out_val = UI_LAYOUT_ALIGN_STRETCH;
  } else if (strcmp(val, "space-between") == 0) {
    *out_val = UI_LAYOUT_ALIGN_SPACE_BETWEEN;
  } else if (strcmp(val, "space-around") == 0) {
    *out_val = UI_LAYOUT_ALIGN_SPACE_AROUND;
  } else if (strcmp(val, "space-evenly") == 0) {
    *out_val = UI_LAYOUT_ALIGN_SPACE_EVENLY;
  } else {
    *out_val = default_val;
  }
}

/** @brief Parses a CSS flex-direction keyword. */
void parse_layout_flex_direction(const char *val,
                                 enum ui_layout_flex_direction *out_val) {
  if (strcmp(val, "row-reverse") == 0) {
    *out_val = UI_LAYOUT_FLEX_DIRECTION_ROW_REVERSE;
  } else if (strcmp(val, "column") == 0) {
    *out_val = UI_LAYOUT_FLEX_DIRECTION_COLUMN;
  } else if (strcmp(val, "column-reverse") == 0) {
    *out_val = UI_LAYOUT_FLEX_DIRECTION_COLUMN_REVERSE;
  } else {
    *out_val = UI_LAYOUT_FLEX_DIRECTION_ROW;
  }
}

/** @brief Parses a CSS flex-wrap keyword. */
void parse_layout_flex_wrap(const char *val,
                            enum ui_layout_flex_wrap *out_val) {
  if (strcmp(val, "wrap") == 0) {
    *out_val = UI_LAYOUT_FLEX_WRAP_WRAP;
  } else if (strcmp(val, "wrap-reverse") == 0) {
    *out_val = UI_LAYOUT_FLEX_WRAP_WRAP_REVERSE;
  } else {
    *out_val = UI_LAYOUT_FLEX_WRAP_NOWRAP;
  }
}
