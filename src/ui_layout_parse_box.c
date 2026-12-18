/**
 * @file ui_layout_parse_box.c
 * @brief CSS box model, sizing, shorthand, fragmentation, overflow, background,
 * border, shadow, and text-flow parsers.
 */

/* clang-format off */
#include "ui_layout_internal.h"
/* clang-format on */

/** @brief Resolves a CSS length value into pixels. */
ui_error_t ui_layout_resolve_length(const char *val_str, float *out_length) {
  struct ui_css_value val;
  ui_error_t pv_rc;

  *out_length = 0.0f;
  pv_rc = ui_css_parse_value(val_str, &val);
  if (pv_rc != UI_ERROR_NONE) {
    return pv_rc;
  }
  if (val.unit != UI_CSS_UNIT_PERCENT && val.unit != UI_CSS_UNIT_REM &&
      val.unit != UI_CSS_UNIT_EM && val.unit != UI_CSS_UNIT_VH &&
      val.unit != UI_CSS_UNIT_VW) {
    *out_length = val.value;
    return UI_ERROR_NONE;
  }
  if (val.unit == UI_CSS_UNIT_EM || val.unit == UI_CSS_UNIT_REM) {
    *out_length = val.value * 16.0f;
    return UI_ERROR_NONE;
  }
  if (val.unit == UI_CSS_UNIT_PERCENT) {
    *out_length = 0.0f;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}

/** @brief Resolves a CSS sizing value (auto, intrinsic, percentage, or px). */
ui_error_t ui_layout_resolve_size(const char *val_str, float *out_length,
                                  enum ui_layout_size_type *out_type) {
  *out_length = 0.0f;
  *out_type = UI_LAYOUT_SIZE_AUTO;

  if (strcmp(val_str, "auto") == 0) {
    *out_type = UI_LAYOUT_SIZE_AUTO;
  } else if (strcmp(val_str, "min-content") == 0) {
    *out_type = UI_LAYOUT_SIZE_MIN_CONTENT;
  } else if (strcmp(val_str, "max-content") == 0) {
    *out_type = UI_LAYOUT_SIZE_MAX_CONTENT;
  } else if (strcmp(val_str, "fit-content") == 0) {
    *out_type = UI_LAYOUT_SIZE_FIT_CONTENT;
  } else if (strchr(val_str, '%') != NULL) {
    *out_type = UI_LAYOUT_SIZE_PERCENTAGE;
    *out_length = (float)atof(val_str);
  } else {
    ui_error_t rc;
    *out_type = UI_LAYOUT_SIZE_PIXELS;
    rc = ui_layout_resolve_length(val_str, out_length);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_ERROR_NONE;
}

/** @brief Parses a 1-to-4 token CSS box-edge shorthand. */
ui_error_t ui_layout_parse_shorthand_4(const char *shorthand,
                                       float out_metrics[4]) {
  const char *p = shorthand;
  float vals[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  int count = 0;
  char buf[64];
  size_t i = 0;

  while (*p && count < 4) {
    float tmp = 0.0f;
    ui_error_t rc;

    while (*p && isspace((unsigned char)*p))
      p++;
    if (!*p)
      break;

    i = 0;
    while (*p && !isspace((unsigned char)*p) && i < sizeof(buf) - 1) {
      buf[i++] = *p++;
    }
    buf[i] = '\0';

    rc = ui_layout_resolve_length(buf, &tmp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    vals[count++] = tmp;
  }

  if (count == 1) {
    out_metrics[0] = vals[0];
    out_metrics[1] = vals[0];
    out_metrics[2] = vals[0];
    out_metrics[3] = vals[0];
  } else if (count == 2) {
    out_metrics[0] = vals[0];
    out_metrics[2] = vals[0];
    out_metrics[1] = vals[1];
    out_metrics[3] = vals[1];
  } else if (count == 3) {
    out_metrics[0] = vals[0];
    out_metrics[1] = vals[1];
    out_metrics[3] = vals[1];
    out_metrics[2] = vals[2];
  } else {
    out_metrics[0] = vals[0];
    out_metrics[1] = vals[1];
    out_metrics[2] = vals[2];
    out_metrics[3] = vals[3];
  }
  return UI_ERROR_NONE;
}

/** @brief Parses a CSS fragmentation break keyword. */
void parse_layout_break(const char *val, enum ui_layout_break *out_val) {
  if (strcmp(val, "avoid") == 0) {
    *out_val = UI_LAYOUT_BREAK_AVOID;
  } else if (strcmp(val, "always") == 0) {
    *out_val = UI_LAYOUT_BREAK_ALWAYS;
  } else if (strcmp(val, "all") == 0) {
    *out_val = UI_LAYOUT_BREAK_ALL;
  } else if (strcmp(val, "avoid-page") == 0) {
    *out_val = UI_LAYOUT_BREAK_AVOID_PAGE;
  } else if (strcmp(val, "page") == 0) {
    *out_val = UI_LAYOUT_BREAK_PAGE;
  } else if (strcmp(val, "left") == 0) {
    *out_val = UI_LAYOUT_BREAK_LEFT;
  } else if (strcmp(val, "right") == 0) {
    *out_val = UI_LAYOUT_BREAK_RIGHT;
  } else if (strcmp(val, "recto") == 0) {
    *out_val = UI_LAYOUT_BREAK_RECTO;
  } else if (strcmp(val, "verso") == 0) {
    *out_val = UI_LAYOUT_BREAK_VERSO;
  } else if (strcmp(val, "avoid-column") == 0) {
    *out_val = UI_LAYOUT_BREAK_AVOID_COLUMN;
  } else if (strcmp(val, "column") == 0) {
    *out_val = UI_LAYOUT_BREAK_COLUMN;
  } else if (strcmp(val, "avoid-region") == 0) {
    *out_val = UI_LAYOUT_BREAK_AVOID_REGION;
  } else if (strcmp(val, "region") == 0) {
    *out_val = UI_LAYOUT_BREAK_REGION;
  } else {
    *out_val = UI_LAYOUT_BREAK_AUTO;
  }
}

/** @brief Parses a CSS overflow keyword. */
void parse_layout_overflow(const char *val, enum ui_layout_overflow *out_val) {
  if (strcmp(val, "hidden") == 0) {
    *out_val = UI_LAYOUT_OVERFLOW_HIDDEN;
  } else if (strcmp(val, "scroll") == 0) {
    *out_val = UI_LAYOUT_OVERFLOW_SCROLL;
  } else if (strcmp(val, "auto") == 0) {
    *out_val = UI_LAYOUT_OVERFLOW_AUTO;
  } else {
    *out_val = UI_LAYOUT_OVERFLOW_VISIBLE;
  }
}

/** @brief Parses a CSS Exclusions wrap-flow keyword. */
void parse_layout_wrap_flow(const char *val,
                            enum ui_layout_wrap_flow *out_val) {
  if (strcmp(val, "auto") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_AUTO;
  } else if (strcmp(val, "both") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_BOTH;
  } else if (strcmp(val, "start") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_START;
  } else if (strcmp(val, "end") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_END;
  } else if (strcmp(val, "minimum") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_MINIMUM;
  } else if (strcmp(val, "maximum") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_MAXIMUM;
  } else if (strcmp(val, "clear") == 0) {
    *out_val = UI_LAYOUT_WRAP_FLOW_CLEAR;
  } else {
    *out_val = UI_LAYOUT_WRAP_FLOW_AUTO;
  }
}

/** @brief Parses a CSS Exclusions wrap-through keyword. */
void parse_layout_wrap_through(const char *val,
                               enum ui_layout_wrap_through *out_val) {
  if (strcmp(val, "wrap") == 0) {
    *out_val = UI_LAYOUT_WRAP_THROUGH_WRAP;
  } else if (strcmp(val, "none") == 0) {
    *out_val = UI_LAYOUT_WRAP_THROUGH_NONE;
  } else {
    *out_val = UI_LAYOUT_WRAP_THROUGH_WRAP;
  }
}

/** @brief Parses a CSS white-space keyword. */
void parse_layout_white_space(const char *val,
                              enum ui_layout_white_space *out_val) {
  if (strcmp(val, "normal") == 0) {
    *out_val = UI_LAYOUT_WHITE_SPACE_NORMAL;
  } else if (strcmp(val, "nowrap") == 0) {
    *out_val = UI_LAYOUT_WHITE_SPACE_NOWRAP;
  } else if (strcmp(val, "pre") == 0) {
    *out_val = UI_LAYOUT_WHITE_SPACE_PRE;
  } else if (strcmp(val, "pre-wrap") == 0) {
    *out_val = UI_LAYOUT_WHITE_SPACE_PRE_WRAP;
  } else if (strcmp(val, "pre-line") == 0) {
    *out_val = UI_LAYOUT_WHITE_SPACE_PRE_LINE;
  } else if (strcmp(val, "break-spaces") == 0) {
    *out_val = UI_LAYOUT_WHITE_SPACE_BREAK_SPACES;
  } else {
    *out_val = UI_LAYOUT_WHITE_SPACE_NORMAL;
  }
}

/** @brief Parses a CSS text-align keyword. */
void parse_layout_text_align(const char *val,
                             enum ui_layout_text_align *out_val) {
  if (strcmp(val, "start") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_START;
  } else if (strcmp(val, "end") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_END;
  } else if (strcmp(val, "left") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_LEFT;
  } else if (strcmp(val, "right") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_RIGHT;
  } else if (strcmp(val, "center") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_CENTER;
  } else if (strcmp(val, "justify") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_JUSTIFY;
  } else if (strcmp(val, "match-parent") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_MATCH_PARENT;
  } else if (strcmp(val, "justify-all") == 0) {
    *out_val = UI_LAYOUT_TEXT_ALIGN_JUSTIFY_ALL;
  } else {
    *out_val = UI_LAYOUT_TEXT_ALIGN_START;
  }
}

/** @brief Parses a CSS word-break keyword. */
void parse_layout_word_break(const char *val,
                             enum ui_layout_word_break *out_val) {
  if (strcmp(val, "normal") == 0) {
    *out_val = UI_LAYOUT_WORD_BREAK_NORMAL;
  } else if (strcmp(val, "keep-all") == 0) {
    *out_val = UI_LAYOUT_WORD_BREAK_KEEP_ALL;
  } else if (strcmp(val, "break-all") == 0) {
    *out_val = UI_LAYOUT_WORD_BREAK_BREAK_ALL;
  } else if (strcmp(val, "break-word") == 0) {
    *out_val = UI_LAYOUT_WORD_BREAK_BREAK_WORD;
  } else {
    *out_val = UI_LAYOUT_WORD_BREAK_NORMAL;
  }
}

/** @brief Parses a CSS hyphens keyword. */
void parse_layout_hyphens(const char *val, enum ui_layout_hyphens *out_val) {
  if (strcmp(val, "none") == 0) {
    *out_val = UI_LAYOUT_HYPHENS_NONE;
  } else if (strcmp(val, "manual") == 0) {
    *out_val = UI_LAYOUT_HYPHENS_MANUAL;
  } else if (strcmp(val, "auto") == 0) {
    *out_val = UI_LAYOUT_HYPHENS_AUTO;
  } else {
    *out_val = UI_LAYOUT_HYPHENS_MANUAL;
  }
}

/** @brief Parses a single-axis CSS background-repeat keyword. */
void parse_layout_background_repeat_single(
    const char *val, enum ui_layout_background_repeat *out_val) {
  if (strcmp(val, "repeat") == 0) {
    *out_val = UI_LAYOUT_BACKGROUND_REPEAT_REPEAT;
  } else if (strcmp(val, "space") == 0) {
    *out_val = UI_LAYOUT_BACKGROUND_REPEAT_SPACE;
  } else if (strcmp(val, "round") == 0) {
    *out_val = UI_LAYOUT_BACKGROUND_REPEAT_ROUND;
  } else if (strcmp(val, "no-repeat") == 0) {
    *out_val = UI_LAYOUT_BACKGROUND_REPEAT_NO_REPEAT;
  } else {
    *out_val = UI_LAYOUT_BACKGROUND_REPEAT_REPEAT;
  }
}

/** @brief Parses a CSS background-size declaration. */
ui_error_t
ui_layout_parse_background_size(const char *val,
                                struct ui_layout_background_size *out_size) {
  float tmp = 0.0f;
  ui_error_t rc;

  out_size->type_x = UI_LAYOUT_BACKGROUND_SIZE_AUTO;
  out_size->type_y = UI_LAYOUT_BACKGROUND_SIZE_AUTO;
  out_size->x = 0.0f;
  out_size->y = 0.0f;
  if (strcmp(val, "cover") == 0) {
    out_size->type_x = UI_LAYOUT_BACKGROUND_SIZE_COVER;
    out_size->type_y = UI_LAYOUT_BACKGROUND_SIZE_COVER;
    return UI_ERROR_NONE;
  }
  if (strcmp(val, "contain") == 0) {
    out_size->type_x = UI_LAYOUT_BACKGROUND_SIZE_CONTAIN;
    out_size->type_y = UI_LAYOUT_BACKGROUND_SIZE_CONTAIN;
    return UI_ERROR_NONE;
  }
  out_size->type_x = UI_LAYOUT_BACKGROUND_SIZE_LENGTH;
  rc = ui_layout_resolve_length(val, &tmp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  out_size->x = tmp;
  out_size->type_y = UI_LAYOUT_BACKGROUND_SIZE_AUTO;
  return UI_ERROR_NONE;
}

/** @brief Parses a uniform CSS border-radius length into all four corners. */
ui_error_t ui_layout_parse_border_radius(const char *val,
                                         float out_radius[4][2]) {
  int i;
  float r = 0.0f;
  ui_error_t rc;

  rc = ui_layout_resolve_length(val, &r);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  for (i = 0; i < 4; i++) {
    out_radius[i][0] = r;
    out_radius[i][1] = r;
  }
  return UI_ERROR_NONE;
}

/** @brief Parses a CSS box-decoration-break keyword. */
void parse_layout_box_decoration_break(
    const char *val, enum ui_layout_box_decoration_break *out_val) {
  if (strcmp(val, "clone") == 0) {
    *out_val = UI_LAYOUT_BOX_DECORATION_BREAK_CLONE;
  } else {
    *out_val = UI_LAYOUT_BOX_DECORATION_BREAK_SLICE;
  }
}

/** @brief Parses a CSS box-shadow declaration. */
void parse_layout_box_shadow(const char *val,
                             struct ui_layout_box_shadow *shadows, int *count) {
  *count = 0;
  if (strcmp(val, "none") == 0) {
    return;
  }
  shadows[0].offset_x = 0.0f;
  shadows[0].offset_y = 0.0f;
  shadows[0].blur_radius = 0.0f;
  shadows[0].spread_radius = 0.0f;
  shadows[0].is_inset = (strstr(val, "inset") != NULL);

  shadows[0].color.space = UI_CSS_COLOR_SPACE_SRGB;
  shadows[0].color.components[0] = 0.0f;
  shadows[0].color.components[1] = 0.0f;
  shadows[0].color.components[2] = 0.0f;
  shadows[0].color.components[3] = 0.5f;

  *count = 1;
}

/** @brief Parses a CSS margin-trim keyword. */
void parse_layout_margin_trim(const char *val,
                              enum ui_layout_margin_trim *out_val) {
  if (strcmp(val, "block") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_BLOCK;
  } else if (strcmp(val, "block-start") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_BLOCK_START;
  } else if (strcmp(val, "block-end") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_BLOCK_END;
  } else if (strcmp(val, "inline") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_INLINE;
  } else if (strcmp(val, "inline-start") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_INLINE_START;
  } else if (strcmp(val, "inline-end") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_INLINE_END;
  } else if (strcmp(val, "all") == 0) {
    *out_val = UI_LAYOUT_MARGIN_TRIM_ALL;
  } else {
    *out_val = UI_LAYOUT_MARGIN_TRIM_NONE;
  }
}

/** @brief Parses a CSS aspect-ratio declaration. */
void parse_layout_aspect_ratio(const char *val, float *out_val) {
  float w = 1.0f;
  float h = 1.0f;
  const char *slash;

  if (strcmp(val, "auto") == 0) {
    *out_val = 0.0f;
    return;
  }
  slash = strchr(val, '/');
  if (slash) {
    w = (float)atof(val);
    h = (float)atof(slash + 1);
  } else {
    w = (float)atof(val);
    h = 1.0f;
  }
  if (h == 0.0f) {
    *out_val = 0.0f;
    return;
  }
  *out_val = w / h;
}
