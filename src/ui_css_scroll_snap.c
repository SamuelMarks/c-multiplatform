/**
 * @file ui_css_scroll_snap.c
 * @brief ui_css_scroll_snap.c implementation.
 */
/* clang-format off */
#include "../include/ui_css_scroll_snap.h"
#include "../include/ui_cssom.h"
#include <string.h>
#include <ctype.h>
#include "ui_internal_mem.h"
#include "strtok_posix.h"
/* clang-format on */

#if defined(_MSC_VER)
/** @cond */
#define UI_STRTOK(str, delim, ctx) strtok_s((str), (delim), (ctx))
/** @endcond */
#else
/** @cond */
#define UI_STRTOK(str, delim, ctx) strtok_r((str), (delim), (ctx))
/** @endcond */
#endif

/**
 * @brief find_computed_prop.
 * @param style Parameter style.
 * @param name Parameter name.
 * @return Return value.
 */
static const char *find_computed_prop(const struct ui_css_computed_style *style,
                                      const char *name) {
  const struct ui_css_computed_property *prop = style->properties;
  while (prop) {
    if (strcmp(prop->property_name, name) == 0) {
      if (strcmp(prop->property_value, "revert") == 0) {
        return NULL;
      }
      return prop->property_value;
    }
    prop = prop->next;
  }
  return NULL;
}

/**
 * @brief parse_optional_css_value.
 * @param str Parameter str.
 * @param out_val Parameter out_val.
 * @return 0 on success, non-zero error code on failure.
 */
static int parse_optional_css_value(const char *str,
                                    struct ui_css_value *out_val) {
  struct ui_css_value tmp;
  ui_error_t rc = ui_css_parse_value(str, &tmp);
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }
  *out_val = tmp;
  return 0;
}

/**
 * @brief parse_snap_type.
 * @param str Parameter str.
 * @param out_type Parameter out_type.
 */
static void parse_snap_type(const char *str,
                            struct ui_css_scroll_snap_type *out_type) {
  char token_buf[128];
  char *token;
  char *next_token = NULL;
  size_t len;

  out_type->axis = UI_CSS_SCROLL_SNAP_AXIS_NONE;
  out_type->strictness = UI_CSS_SCROLL_SNAP_STRICTNESS_NONE;

  if (strcmp(str, "none") == 0)
    return;

  len = strlen(str);
  if (len >= sizeof(token_buf))
    len = sizeof(token_buf) - 1;
  memcpy(token_buf, str, len);
  token_buf[len] = '\0';

  token = UI_STRTOK(token_buf, " ", &next_token);
  if (token) {
    if (strcmp(token, "x") == 0)
      out_type->axis = UI_CSS_SCROLL_SNAP_AXIS_X;
    else if (strcmp(token, "y") == 0)
      out_type->axis = UI_CSS_SCROLL_SNAP_AXIS_Y;
    else if (strcmp(token, "block") == 0)
      out_type->axis = UI_CSS_SCROLL_SNAP_AXIS_BLOCK;
    else if (strcmp(token, "inline") == 0)
      out_type->axis = UI_CSS_SCROLL_SNAP_AXIS_INLINE;
    else if (strcmp(token, "both") == 0)
      out_type->axis = UI_CSS_SCROLL_SNAP_AXIS_BOTH;
  }

  token = UI_STRTOK(NULL, " ", &next_token);
  if (token) {
    if (strcmp(token, "mandatory") == 0)
      out_type->strictness = UI_CSS_SCROLL_SNAP_STRICTNESS_MANDATORY;
    else if (strcmp(token, "proximity") == 0)
      out_type->strictness = UI_CSS_SCROLL_SNAP_STRICTNESS_PROXIMITY;
  } else {
    /* Default strictness if missing */
    if (out_type->axis != UI_CSS_SCROLL_SNAP_AXIS_NONE) {
      out_type->strictness = UI_CSS_SCROLL_SNAP_STRICTNESS_PROXIMITY;
    }
  }
}

/**
 * @brief parse_align_keyword.
 * @param str Parameter str.
 * @param out_keyword Parameter out_keyword.
 */
static void
parse_align_keyword(const char *str,
                    enum ui_css_scroll_snap_align_keyword *out_keyword) {
  *out_keyword = UI_CSS_SCROLL_SNAP_ALIGN_NONE;
  if (strcmp(str, "start") == 0)
    *out_keyword = UI_CSS_SCROLL_SNAP_ALIGN_START;
  else if (strcmp(str, "end") == 0)
    *out_keyword = UI_CSS_SCROLL_SNAP_ALIGN_END;
  else if (strcmp(str, "center") == 0)
    *out_keyword = UI_CSS_SCROLL_SNAP_ALIGN_CENTER;
}

/**
 * @brief parse_snap_align.
 * @param str Parameter str.
 * @param out_align Parameter out_align.
 */
static void parse_snap_align(const char *str,
                             struct ui_css_scroll_snap_align *out_align) {
  char token_buf[128];
  char *token;
  char *next_token = NULL;
  size_t len;

  out_align->block = UI_CSS_SCROLL_SNAP_ALIGN_NONE;
  out_align->inline_axis = UI_CSS_SCROLL_SNAP_ALIGN_NONE;

  if (strcmp(str, "none") == 0)
    return;

  len = strlen(str);
  if (len >= sizeof(token_buf))
    len = sizeof(token_buf) - 1;
  memcpy(token_buf, str, len);
  token_buf[len] = '\0';

  token = UI_STRTOK(token_buf, " ", &next_token);
  if (token) {
    parse_align_keyword(token, &out_align->block);
    out_align->inline_axis = out_align->block; /* default to 1st value */
  }

  token = UI_STRTOK(NULL, " ", &next_token);
  if (token) {
    parse_align_keyword(token, &out_align->inline_axis);
  }
}

/**
 * @brief write_quad_default.
 * @param top Parameter top.
 * @param right Parameter right.
 * @param bottom Parameter bottom.
 * @param left Parameter left.
 */
static void write_quad_default(struct ui_css_value *top,
                               struct ui_css_value *right,
                               struct ui_css_value *bottom,
                               struct ui_css_value *left) {
  top->unit = UI_CSS_UNIT_PX;
  top->value = 0.0f;
  right->unit = UI_CSS_UNIT_PX;
  right->value = 0.0f;
  bottom->unit = UI_CSS_UNIT_PX;
  bottom->value = 0.0f;
  left->unit = UI_CSS_UNIT_PX;
  left->value = 0.0f;
}

/**
 * @brief parse_quad_shorthand.
 * @param str Parameter str.
 * @param top Parameter top.
 * @param right Parameter right.
 * @param bottom Parameter bottom.
 * @param left Parameter left.
 * @return 0 on success, non-zero error code on failure.
 */
static int parse_quad_shorthand(const char *str, struct ui_css_value *top,
                                struct ui_css_value *right,
                                struct ui_css_value *bottom,
                                struct ui_css_value *left) {
  ui_error_t rc;
  char token_buf[128];
  char *token;
  char *next_token = NULL;
  struct ui_css_value values[4];
  int count = 0;
  size_t len;

  len = strlen(str);
  if (len >= sizeof(token_buf))
    len = sizeof(token_buf) - 1;
  memcpy(token_buf, str, len);
  token_buf[len] = '\0';

  token = UI_STRTOK(token_buf, " ", &next_token);
  while (token && count < 4) {
    rc = ui_css_parse_value(token, &values[count]);
    if (rc != UI_ERROR_NONE) {
      return (int)rc;
    }
    count++;
    token = UI_STRTOK(NULL, " ", &next_token);
  }

  if (count == 1) {
    *top = values[0];
    *right = values[0];
    *bottom = values[0];
    *left = values[0];
  } else if (count == 2) {
    *top = values[0];
    *bottom = values[0];
    *right = values[1];
    *left = values[1];
  } else if (count == 3) {
    *top = values[0];
    *right = values[1];
    *left = values[1];
    *bottom = values[2];
  } else if (count == 4) {
    *top = values[0];
    *right = values[1];
    *bottom = values[2];
    *left = values[3];
  }
  return 0;
}

/* \brief ui_error
 */
/** @brief ui_css_scroll_snap_parse function. */
ui_error_t
ui_css_scroll_snap_parse(const struct ui_css_computed_style *style,
                         struct ui_css_scroll_snap_properties *out_props) {
  const char *val_str;

  if (!style || !out_props)
    return UI_ERROR_INVALID_ARGUMENT;

  memset(out_props, 0, sizeof(struct ui_css_scroll_snap_properties));

  /* Defaults */
  out_props->type.axis = UI_CSS_SCROLL_SNAP_AXIS_NONE;
  out_props->type.strictness = UI_CSS_SCROLL_SNAP_STRICTNESS_NONE;
  out_props->align.block = UI_CSS_SCROLL_SNAP_ALIGN_NONE;
  out_props->align.inline_axis = UI_CSS_SCROLL_SNAP_ALIGN_NONE;
  out_props->stop = UI_CSS_SCROLL_SNAP_STOP_NORMAL;

  write_quad_default(&out_props->padding.top, &out_props->padding.right,
                     &out_props->padding.bottom, &out_props->padding.left);
  write_quad_default(&out_props->margin.top, &out_props->margin.right,
                     &out_props->margin.bottom, &out_props->margin.left);

  val_str = find_computed_prop(style, "scroll-snap-type");
  if (val_str) {
    parse_snap_type(val_str, &out_props->type);
  }

  val_str = find_computed_prop(style, "scroll-snap-align");
  if (val_str) {
    parse_snap_align(val_str, &out_props->align);
  }

  val_str = find_computed_prop(style, "scroll-snap-stop");
  if (val_str && strcmp(val_str, "always") == 0) {
    out_props->stop = UI_CSS_SCROLL_SNAP_STOP_ALWAYS;
  }

  val_str = find_computed_prop(style, "scroll-padding");
  if (!val_str) {
    val_str = find_computed_prop(style, "scroll-padding-top");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->padding.top);
    }
    val_str = find_computed_prop(style, "scroll-padding-right");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->padding.right);
    }
    val_str = find_computed_prop(style, "scroll-padding-bottom");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->padding.bottom);
    }
    val_str = find_computed_prop(style, "scroll-padding-left");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->padding.left);
    }
  } else if (parse_quad_shorthand(
                 val_str, &out_props->padding.top, &out_props->padding.right,
                 &out_props->padding.bottom, &out_props->padding.left) != 0) {
    write_quad_default(&out_props->padding.top, &out_props->padding.right,
                       &out_props->padding.bottom, &out_props->padding.left);
  }

  val_str = find_computed_prop(style, "scroll-margin");
  if (!val_str) {
    val_str = find_computed_prop(style, "scroll-margin-top");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->margin.top);
    }
    val_str = find_computed_prop(style, "scroll-margin-right");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->margin.right);
    }
    val_str = find_computed_prop(style, "scroll-margin-bottom");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->margin.bottom);
    }
    val_str = find_computed_prop(style, "scroll-margin-left");
    if (val_str) {
      parse_optional_css_value(val_str, &out_props->margin.left);
    }
  } else if (parse_quad_shorthand(
                 val_str, &out_props->margin.top, &out_props->margin.right,
                 &out_props->margin.bottom, &out_props->margin.left) != 0) {
    write_quad_default(&out_props->margin.top, &out_props->margin.right,
                       &out_props->margin.bottom, &out_props->margin.left);
  }

  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t run_scroll_snap_coverage(void);
/**
 * @brief run_scroll_snap_coverage.
 * @return Return value.
 */
ui_error_t run_scroll_snap_coverage(void) {
  struct ui_css_scroll_snap_align align;
  parse_snap_align("", &align);
  return UI_ERROR_NONE;
}
#endif
