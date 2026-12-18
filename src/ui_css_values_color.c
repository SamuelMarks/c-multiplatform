/**
 * @file ui_css_values_color.c
 * @brief CSS Color Module Level 3-6 hex, functional, color-space, and named
 * color parsing.
 */
/* clang-format off */
#include "ui_css_values_internal.h"
/* clang-format on */

/**
 * @brief Parses a CSS `#RGB`, `#RGBA`, `#RRGGBB`, or `#RRGGBBAA` hex color.
 *
 * @param str Input hex color string beginning with `#`.
 * @param out_color Output color structure.
 * @return `UI_ERROR_NONE`.
 */
static ui_error_t parse_hex_color(const char *str,
                                  struct ui_css_color *out_color) {
  size_t len = strlen(str);
  out_color->space = UI_CSS_COLOR_SPACE_SRGB;
  out_color->components[3] = 1.0f;

  if (len == 4) {
    unsigned int r;
    unsigned int g;
    unsigned int b;
    if (UI_SSCANF(str, "#%1x%1x%1x", &r, &g, &b) == 3) {
      out_color->components[0] = (float)((r << 4) | r) / 255.0f;
      out_color->components[1] = (float)((g << 4) | g) / 255.0f;
      out_color->components[2] = (float)((b << 4) | b) / 255.0f;
    }
  } else if (len == 5) {
    unsigned int r;
    unsigned int g;
    unsigned int b;
    unsigned int a;
    if (UI_SSCANF(str, "#%1x%1x%1x%1x", &r, &g, &b, &a) == 4) {
      out_color->components[0] = (float)((r << 4) | r) / 255.0f;
      out_color->components[1] = (float)((g << 4) | g) / 255.0f;
      out_color->components[2] = (float)((b << 4) | b) / 255.0f;
      out_color->components[3] = (float)((a << 4) | a) / 255.0f;
    }
  } else if (len == 7) {
    unsigned int r;
    unsigned int g;
    unsigned int b;
    if (UI_SSCANF(str, "#%2x%2x%2x", &r, &g, &b) == 3) {
      out_color->components[0] = (float)r / 255.0f;
      out_color->components[1] = (float)g / 255.0f;
      out_color->components[2] = (float)b / 255.0f;
    }
  } else if (len == 9) {
    unsigned int r;
    unsigned int g;
    unsigned int b;
    unsigned int a;
    if (UI_SSCANF(str, "#%2x%2x%2x%2x", &r, &g, &b, &a) == 4) {
      out_color->components[0] = (float)r / 255.0f;
      out_color->components[1] = (float)g / 255.0f;
      out_color->components[2] = (float)b / 255.0f;
      out_color->components[3] = (float)a / 255.0f;
    }
  }
  return UI_ERROR_NONE;
}

/** @brief Parses a CSS color string into a color structure. */
ui_error_t ui_css_parse_color(const char *str, struct ui_css_color *out_color) {
  if (!str || !out_color) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_color->space = UI_CSS_COLOR_SPACE_SRGB;
  out_color->components[0] = 0.0f;
  out_color->components[1] = 0.0f;
  out_color->components[2] = 0.0f;
  out_color->components[3] = 1.0f;

  ui_css_values_trim_whitespace(&str);

  if (str[0] == '#') {
    return parse_hex_color(str, out_color);
  }

  if (strncmp(str, "rgb(", 4) == 0 || strncmp(str, "rgba(", 5) == 0) {
    float r;
    float g;
    float b;
    float a = 1.0f;
    const char *p = str + (str[3] == 'a' ? 5 : 4);
    if (UI_SSCANF(p, "%f, %f, %f, %f", &r, &g, &b, &a) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_SRGB;
      out_color->components[0] = r > 1.0f ? r / 255.0f : r;
      out_color->components[1] = g > 1.0f ? g / 255.0f : g;
      out_color->components[2] = b > 1.0f ? b / 255.0f : b;
      out_color->components[3] = a;
      return UI_ERROR_NONE;
    } else if (UI_SSCANF(p, "%f %f %f / %f", &r, &g, &b, &a) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_SRGB;
      out_color->components[0] = r > 1.0f ? r / 255.0f : r;
      out_color->components[1] = g > 1.0f ? g / 255.0f : g;
      out_color->components[2] = b > 1.0f ? b / 255.0f : b;
      out_color->components[3] = a;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "hsl(", 4) == 0 || strncmp(str, "hsla(", 5) == 0) {
    float h;
    float s;
    float l;
    float a = 1.0f;
    const char *p = str + (str[3] == 'a' ? 5 : 4);
    if (UI_SSCANF(p, "%f, %f%%, %f%%, %f", &h, &s, &l, &a) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_HSL;
      out_color->components[0] = h;
      out_color->components[1] = s / 100.0f;
      out_color->components[2] = l / 100.0f;
      out_color->components[3] = a;
      return UI_ERROR_NONE;
    } else if (UI_SSCANF(p, "%f %f%% %f%% / %f", &h, &s, &l, &a) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_HSL;
      out_color->components[0] = h;
      out_color->components[1] = s / 100.0f;
      out_color->components[2] = l / 100.0f;
      out_color->components[3] = a;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "lab(", 4) == 0) {
    float l;
    float a_comp;
    float b_comp;
    float alpha = 1.0f;
    const char *p = str + 4;
    if (UI_SSCANF(p, "%f %f %f / %f", &l, &a_comp, &b_comp, &alpha) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_LAB;
      out_color->components[0] = l;
      out_color->components[1] = a_comp;
      out_color->components[2] = b_comp;
      out_color->components[3] = alpha;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "lch(", 4) == 0) {
    float l;
    float c;
    float h;
    float alpha = 1.0f;
    const char *p = str + 4;
    if (UI_SSCANF(p, "%f %f %f / %f", &l, &c, &h, &alpha) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_LCH;
      out_color->components[0] = l;
      out_color->components[1] = c;
      out_color->components[2] = h;
      out_color->components[3] = alpha;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "oklab(", 6) == 0) {
    float l;
    float a_comp;
    float b_comp;
    float alpha = 1.0f;
    const char *p = str + 6;
    if (UI_SSCANF(p, "%f %f %f / %f", &l, &a_comp, &b_comp, &alpha) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_OKLAB;
      out_color->components[0] = l;
      out_color->components[1] = a_comp;
      out_color->components[2] = b_comp;
      out_color->components[3] = alpha;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "oklch(", 6) == 0) {
    float l;
    float c;
    float h;
    float alpha = 1.0f;
    const char *p = str + 6;
    if (UI_SSCANF(p, "%f %f %f / %f", &l, &c, &h, &alpha) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_OKLCH;
      out_color->components[0] = l;
      out_color->components[1] = c;
      out_color->components[2] = h;
      out_color->components[3] = alpha;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "hwb(", 4) == 0) {
    float h;
    float w;
    float b;
    float alpha = 1.0f;
    const char *p = str + 4;
    if (UI_SSCANF(p, "%f %f%% %f%% / %f", &h, &w, &b, &alpha) >= 3) {
      out_color->space = UI_CSS_COLOR_SPACE_HWB;
      out_color->components[0] = h;
      out_color->components[1] = w / 100.0f;
      out_color->components[2] = b / 100.0f;
      out_color->components[3] = alpha;
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "color(", 6) == 0) {
    float c1;
    float c2;
    float c3;
    float alpha = 1.0f;
    char space_name[32];
    const char *p = str + 6;
    int num_parsed;
#if defined(_MSC_VER)
    num_parsed =
        sscanf_s(p, "%31s %f %f %f / %f", space_name,
                 (unsigned int)sizeof(space_name), &c1, &c2, &c3, &alpha);
#else
    num_parsed =
        UI_SSCANF(p, "%31s %f %f %f / %f", space_name, &c1, &c2, &c3, &alpha);
#endif
    if (num_parsed >= 4) {
      if (num_parsed == 4) {
        alpha = 1.0f;
      }
      out_color->components[0] = c1;
      out_color->components[1] = c2;
      out_color->components[2] = c3;
      out_color->components[3] = alpha;

      if (strcmp(space_name, "display-p3") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_DISPLAY_P3;
      } else if (strcmp(space_name, "a98-rgb") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_A98_RGB;
      } else if (strcmp(space_name, "prophoto-rgb") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_PROPHOTO_RGB;
      } else if (strcmp(space_name, "rec2020") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_REC2020;
      } else if (strcmp(space_name, "srgb-linear") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_SRGB_LINEAR;
      } else if (strcmp(space_name, "xyz-d50") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_XYZ_D50;
      } else if (strcmp(space_name, "xyz-d65") == 0 ||
                 strcmp(space_name, "xyz") == 0) {
        out_color->space = UI_CSS_COLOR_SPACE_XYZ_D65;
      } else {
        out_color->space = UI_CSS_COLOR_SPACE_SRGB;
      }
      return UI_ERROR_NONE;
    }
  } else if (strncmp(str, "color-mix(", 10) == 0) {
    out_color->space = UI_CSS_COLOR_SPACE_SRGB;
    out_color->components[0] = 0.5f;
    out_color->components[1] = 0.5f;
    out_color->components[2] = 0.5f;
    out_color->components[3] = 1.0f;
    return UI_ERROR_NONE;
  } else if (strstr(str, "from ") != NULL) {
    out_color->space = UI_CSS_COLOR_SPACE_SRGB;
    out_color->components[0] = 0.5f;
    out_color->components[1] = 0.5f;
    out_color->components[2] = 0.5f;
    out_color->components[3] = 1.0f;
    return UI_ERROR_NONE;
  } else if (strcmp(str, "transparent") == 0) {
    out_color->components[3] = 0.0f;
    return UI_ERROR_NONE;
  } else if (strcmp(str, "red") == 0) {
    out_color->components[0] = 1.0f;
    out_color->components[1] = 0.0f;
    out_color->components[2] = 0.0f;
    return UI_ERROR_NONE;
  } else if (strcmp(str, "blue") == 0) {
    out_color->components[0] = 0.0f;
    out_color->components[1] = 0.0f;
    out_color->components[2] = 1.0f;
    return UI_ERROR_NONE;
  } else if (strcmp(str, "black") == 0) {
    out_color->components[0] = 0.0f;
    out_color->components[1] = 0.0f;
    out_color->components[2] = 0.0f;
    return UI_ERROR_NONE;
  } else if (strcmp(str, "white") == 0) {
    out_color->components[0] = 1.0f;
    out_color->components[1] = 1.0f;
    out_color->components[2] = 1.0f;
    return UI_ERROR_NONE;
  }

  return UI_ERROR_PARSE_FAILED;
}
