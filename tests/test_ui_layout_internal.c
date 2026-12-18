/**
 * @file test_ui_layout_internal.c
 * @brief Unit tests for internal layout node creation, tree recursion, and CSS
 * property error/OOM percolation via `ui_layout_internal.h`.
 */

/* clang-format off */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/ui_layout_internal.h"
/* clang-format on */

/** @brief Property name currently targeted by the mock CSS property getter. */
static const char *g_mock_prop_name = NULL;
/** @brief Property value returned when `g_mock_prop_name` matches. */
static const char *g_mock_prop_val = NULL;
/** @brief Error code injected when `g_mock_prop_name` matches. */
static ui_error_t g_mock_prop_rc = UI_ERROR_NONE;

/**
 * @brief Mock destructor for dummy CSS computed styles.
 * @param[in] style Dummy computed style pointer.
 * @return `UI_ERROR_NONE`.
 */
static ui_error_t
mock_ui_css_computed_style_destroy(struct ui_css_computed_style *style) {
  if (style) {
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Mock property lookup injecting targeted values or error codes.
 * @param[in] style Dummy computed style pointer.
 * @param[in] name CSS property name being queried.
 * @param[out] out_value Receives injected value string on match.
 * @return Injected error code, `UI_ERROR_NONE`, or `UI_ERROR_NOT_FOUND`.
 */
static ui_error_t mock_ui_css_computed_style_get_property(
    const struct ui_css_computed_style *style, const char *name,
    const char **out_value) {
  if (style) {
  }
  if (g_mock_prop_name && strcmp(name, g_mock_prop_name) == 0) {
    if (g_mock_prop_rc != UI_ERROR_NONE) {
      return g_mock_prop_rc;
    }
    *out_value = g_mock_prop_val;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NOT_FOUND;
}

/**
 * @brief Mock style resolver returning a non-NULL sentinel computed style.
 * @param[in] sheet Dummy stylesheet pointer.
 * @param[in] node Target DOM node.
 * @param[out] out_style Receives non-NULL sentinel pointer.
 * @return `UI_ERROR_NONE`.
 */
static ui_error_t
mock_ui_css_resolve_style(const struct ui_css_stylesheet *sheet,
                          const struct ui_dom_node *node,
                          struct ui_css_computed_style **out_style) {
  if (sheet) {
  }
  if (node) {
  }
  *out_style = (struct ui_css_computed_style *)1;
  return UI_ERROR_NONE;
}

/**
 * @brief Entry point for internal layout engine unit tests.
 * @return Zero on success, non-zero on failure.
 */
int main(void) {
  struct ui_dom_node *root = NULL;
  struct ui_layout_node *out_node = NULL;
  size_t i;
  const char *props[] = {"align-content",
                         "align-items",
                         "align-self",
                         "aspect-ratio",
                         "background-color",
                         "background-image",
                         "background-repeat",
                         "background-size",
                         "block-step-align",
                         "block-step-insert",
                         "block-step-round",
                         "block-step-size",
                         "border-bottom-color",
                         "border-bottom-left-radius",
                         "border-bottom-right-radius",
                         "border-bottom-width",
                         "border-image",
                         "border-image-source",
                         "border-left-color",
                         "border-left-width",
                         "border-radius",
                         "border-right-color",
                         "border-right-width",
                         "border-top-color",
                         "border-top-left-radius",
                         "border-top-right-radius",
                         "border-top-width",
                         "border-width",
                         "bottom",
                         "box-decoration-break",
                         "box-shadow",
                         "box-sizing",
                         "box-snap",
                         "break-after",
                         "break-before",
                         "break-inside",
                         "color",
                         "color-scheme",
                         "column-count",
                         "column-gap",
                         "column-width",
                         "direction",
                         "display",
                         "flex-basis",
                         "flex-direction",
                         "flex-grow",
                         "flex-shrink",
                         "flex-wrap",
                         "flow-from",
                         "flow-into",
                         "font-family",
                         "font-feature-settings",
                         "font-size",
                         "font-stretch",
                         "font-style",
                         "font-variant",
                         "font-variation-settings",
                         "font-weight",
                         "forced-color-adjust",
                         "height",
                         "hyphens",
                         "justify-content",
                         "left",
                         "line-grid",
                         "line-snap",
                         "margin",
                         "margin-bottom",
                         "margin-left",
                         "margin-right",
                         "margin-top",
                         "margin-trim",
                         "max-height",
                         "max-width",
                         "min-height",
                         "min-width",
                         "opacity",
                         "orphans",
                         "overflow",
                         "overflow-x",
                         "overflow-y",
                         "padding",
                         "padding-bottom",
                         "padding-left",
                         "padding-right",
                         "padding-top",
                         "page-break-after",
                         "page-break-before",
                         "page-break-inside",
                         "position",
                         "print-color-adjust",
                         "right",
                         "text-align",
                         "text-decoration",
                         "text-decoration-color",
                         "text-decoration-line",
                         "text-decoration-style",
                         "text-emphasis-color",
                         "text-emphasis-position",
                         "text-emphasis-style",
                         "text-orientation",
                         "text-shadow",
                         "text-size-adjust",
                         "top",
                         "transform",
                         "unicode-bidi",
                         "white-space",
                         "widows",
                         "width",
                         "word-break",
                         "wrap-flow",
                         "wrap-through",
                         "writing-mode",
                         "z-index"};

  g_ui_layout_mock_get_prop = mock_ui_css_computed_style_get_property;
  g_ui_layout_mock_resolve_style = mock_ui_css_resolve_style;
  g_ui_layout_mock_destroy_style = mock_ui_css_computed_style_destroy;

  {
    ui_error_t rc_init = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
    if (rc_init != UI_ERROR_NONE) {
      return (int)rc_init;
    }
  }

  /* Force out_node NULL error */
  {
    ui_error_t rc =
        ui_layout_create_node(root, (struct ui_css_computed_style *)1, 0, NULL);
    assert(rc != UI_ERROR_NONE);
  }

  /* Force ui_layout_build_tree_recursive error */
  g_mock_prop_name = "display";
  g_mock_prop_val = "block";
  g_mock_prop_rc = UI_ERROR_OUT_OF_MEMORY;
  {
    ui_error_t rc = ui_layout_build_tree_recursive(
        root, (struct ui_css_stylesheet *)1, &out_node);
    assert(rc == UI_ERROR_OUT_OF_MEMORY);
  }
  g_mock_prop_rc = UI_ERROR_NONE;
  g_mock_prop_name = NULL;
  g_mock_prop_val = NULL;

  /* Force display getter error in ui_layout_create_node */
  out_node = NULL;
  g_mock_prop_name = "display";
  g_mock_prop_val = "block";
  g_mock_prop_rc = UI_ERROR_OUT_OF_MEMORY;
  {
    ui_error_t rc = ui_layout_create_node(
        root, (struct ui_css_computed_style *)1, 0, &out_node);
    assert(rc == UI_ERROR_OUT_OF_MEMORY);
  }
  g_mock_prop_rc = UI_ERROR_NONE;
  g_mock_prop_name = NULL;
  g_mock_prop_val = NULL;

  /* Call ui_layout_compute_box_model with NULL computed_style */
  out_node = NULL;
  {
    ui_error_t rc = ui_layout_create_node(
        root, (struct ui_css_computed_style *)1, 0, &out_node);
    assert(rc == UI_ERROR_NONE);
  }
  if (out_node) {
    ui_error_t rc;
    out_node->computed_style = NULL;
    rc = ui_layout_compute_box_model(out_node);
    assert(rc == UI_ERROR_NONE);
    out_node->computed_style = (struct ui_css_computed_style *)1;
    C_MULTIPLATFORM_FREE(out_node);
  }

  /* Exercise OOM getter error and invalid value parsing for every property */
  for (i = 0; i < sizeof(props) / sizeof(props[0]); i++) {
    ui_error_t rc;

    /* 1. Test getter OOM error percolation */
    out_node = NULL;
    g_mock_prop_name = props[i];
    g_mock_prop_val = "10px";
    g_mock_prop_rc = UI_ERROR_OUT_OF_MEMORY;
    rc = ui_layout_create_node(root, (struct ui_css_computed_style *)1, 0,
                               &out_node);
    if (rc != UI_ERROR_NONE && rc != UI_ERROR_OUT_OF_MEMORY) {
      return (int)rc;
    }
    if (out_node) {
      rc = ui_layout_compute_box_model(out_node);
      assert(rc == UI_ERROR_OUT_OF_MEMORY);
      C_MULTIPLATFORM_FREE(out_node);
    }

    /* 2. Test invalid value parsing */
    out_node = NULL;
    g_mock_prop_name = props[i];
    g_mock_prop_val = "invalid";
    g_mock_prop_rc = UI_ERROR_NONE;
    rc = ui_layout_create_node(root, (struct ui_css_computed_style *)1, 0,
                               &out_node);
    assert(rc == UI_ERROR_NONE);
    if (out_node) {
      rc = ui_layout_compute_box_model(out_node);
      if (rc != UI_ERROR_NONE) {
        /* Strict value parser rejected invalid input */
      }
      C_MULTIPLATFORM_FREE(out_node);
    }
  }

  /* Extra null/invalid coverage */
  {
    ui_error_t rc;
    g_mock_prop_name = NULL;
    g_mock_prop_val = NULL;
    g_mock_prop_rc = UI_ERROR_NONE;

    rc = ui_layout_create_node(root, NULL, 0, NULL);
    assert(rc != UI_ERROR_NONE);
    rc = ui_layout_create_node(root, NULL, 0, &out_node);
    assert(rc == UI_ERROR_NONE);
    rc = ui_layout_compute_box_model(out_node);
    assert(rc == UI_ERROR_NONE);
    C_MULTIPLATFORM_FREE(out_node);

    g_mock_prop_name = "display";
    g_mock_prop_val = "none";
    g_mock_prop_rc = UI_ERROR_INVALID_ARGUMENT;
    rc = ui_layout_create_node(root, (struct ui_css_computed_style *)1, 0,
                               &out_node);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);

    g_mock_prop_name = "background-image";
    g_mock_prop_val = "url(bg.png)";
    g_mock_prop_rc = UI_ERROR_NONE;
    rc = ui_layout_create_node(root, (struct ui_css_computed_style *)1, 0,
                               &out_node);
    assert(rc == UI_ERROR_NONE);
    rc = ui_layout_compute_box_model(out_node);
    assert(rc == UI_ERROR_NONE);
    assert(out_node->background_image_count == 1);
    C_MULTIPLATFORM_FREE(out_node);

    rc = ui_layout_solve_viewport(NULL, 0.0f, 0.0f);
    assert(rc != UI_ERROR_NONE);
    rc = ui_dom_node_destroy(root);
    assert(rc == UI_ERROR_NONE);
  }

  g_ui_layout_mock_get_prop = NULL;
  g_ui_layout_mock_resolve_style = NULL;
  g_ui_layout_mock_destroy_style = NULL;

  printf("Done\n");
  return 0;
}
