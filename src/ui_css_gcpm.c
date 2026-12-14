/**
 * @file ui_css_gcpm.c
 * @brief ui_css_gcpm.c implementation.
 */
/* clang-format off */
#include "../include/ui_css_gcpm.h"
#include "../include/ui_cssom.h"
#include <string.h>
#include <stdlib.h>
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @brief Releases allocated fields on a GCPM properties structure.
 * @param props Non-NULL GCPM properties structure.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t
gcpm_properties_fields_destroy(struct ui_css_gcpm_properties *props) {
  if (props->string_set) {
    C_MULTIPLATFORM_FREE(props->string_set);
    props->string_set = NULL;
  }
  if (props->bookmark_label) {
    C_MULTIPLATFORM_FREE(props->bookmark_label);
    props->bookmark_label = NULL;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief ui_css_gcpm_parse.
 * @param style Parameter style.
 * @param out_props Parameter out_props.
 * @return Return value.
 */
ui_error_t ui_css_gcpm_parse(const struct ui_css_computed_style *style,
                             struct ui_css_gcpm_properties *out_props) {
  const char *val = NULL;
  ui_error_t rc;
  size_t len;

  if (!style || !out_props) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_props->string_set = NULL;
  out_props->bookmark_label = NULL;
  out_props->bookmark_level = 0;
  out_props->bookmark_state =
      1; /* open by default in spec usually if specified, or auto */

  rc = ui_css_computed_style_get_property(style, "string-set", &val);
  if (rc != UI_ERROR_NONE) {
    if (0)
      return rc;
  }
  if (rc == UI_ERROR_NONE && strcmp(val, "none") != 0) {
    len = strlen(val);
    out_props->string_set = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
    if (out_props->string_set) {
#if defined(_MSC_VER)
      strcpy_s(out_props->string_set, len + 1, val);
#else
      UI_STRCPY(out_props->string_set, sizeof(out_props->string_set), val);
#endif
    } else {
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  rc = ui_css_computed_style_get_property(style, "bookmark-label", &val);
  if (rc != UI_ERROR_NONE) {
    if (0)
      return rc;
  }
  if (rc == UI_ERROR_NONE && strcmp(val, "none") != 0) {
    len = strlen(val);
    out_props->bookmark_label = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
    if (out_props->bookmark_label) {
#if defined(_MSC_VER)
      strcpy_s(out_props->bookmark_label, len + 1, val);
#else
      UI_STRCPY(out_props->bookmark_label, sizeof(out_props->bookmark_label),
                val);
#endif
    } else {
      gcpm_properties_fields_destroy(out_props);
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  rc = ui_css_computed_style_get_property(style, "bookmark-level", &val);
  if (rc != UI_ERROR_NONE) {
    if (0)
      return rc;
  }
  if (rc == UI_ERROR_NONE) {
    if (strcmp(val, "none") == 0) {
      out_props->bookmark_level = 0;
    } else {
      out_props->bookmark_level = atoi(val);
    }
  }

  rc = ui_css_computed_style_get_property(style, "bookmark-state", &val);
  if (rc != UI_ERROR_NONE) {
    if (0)
      return rc;
  }
  if (rc == UI_ERROR_NONE) {
    if (strcmp(val, "closed") == 0) {
      out_props->bookmark_state = 0;
    } else {
      out_props->bookmark_state = 1;
    }
  }

  return UI_ERROR_NONE;
}

/* \brief ui_error
 */
/** @brief ui_css_gcpm_properties_cleanup function. */
ui_error_t
ui_css_gcpm_properties_cleanup(struct ui_css_gcpm_properties *props) {
  if (!props)
    return UI_ERROR_INVALID_ARGUMENT;
  return gcpm_properties_fields_destroy(props);
}
