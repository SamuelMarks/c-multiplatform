/**
 * @file test_ui_css_parser_selectors.c
 * @brief CSS parser selector, pseudo-class, pseudo-element, and nesting AST
 * tests.
 */
/* clang-format off */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/ui_css_parser.h"
#include "../include/ui_cssom.h"
#include "../include/ui_css_values.h"
#include "../include/ui_css_ui.h"
#include "../include/ui_dom_node.h"
#include "../src/ui_internal_mem.h"
/* clang-format on */

extern int g_malloc_fail_countdown;
extern int g_malloc_called;

int main(void) {
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_dom_node *node = NULL;
  struct ui_css_computed_style *style = NULL;
  ui_error_t rc;
  const char *val = NULL;
  char css_text[2048];
  size_t k;

  const char *css_chunks[] = {
      "/* test sheet */\n"
      "div, .container {\n"
      "  display: block;\n"
      "  color: red !important;\n"
      "  .child { font-size: 14px; }\n"
      "  &:hover { background: yellow; }\n"
      "}\n"
      "#main { padding: 10px 20px; }\n"
      "* { margin: 0; }\n"
      "[type=\"text\"] { border: 1px solid black; }\n"
      "[disabled] { opacity: 0.5; }\n"
      "[href^=\"https\"] { text-decoration: underline; }\n"
      ":empty { display: none; }\n",
      "@layer theme, layout;\n"
      "@layer layout { div { background: blue; } }\n"
      "@layer theme { div { background: green; z-index: 10; } }\n"
      "div { background: white; }\n"
      "@layer layout { div { color: blue !important; } }\n"
      "@layer theme { div { color: green !important; } }\n"
      "@scope (.card) to (.hole) {\n"
      "  div { padding: 50px; }\n"
      "}\n"
      "@property --my-color {\n"
      "  syntax: \"<color>\";\n"
      "  inherits: 0;\n"
      "  initial-value: #c0ffee;\n"
      "}\n",
      ":is(div, span) { font-weight: bold; }\n"
      ":where(#main, .foo) { line-height: 1.5; }\n"
      ":not(.container) { cursor: pointer; }\n"
      ":has(.child) { border-style: dotted; }\n"
      ":hover { outline: 2px solid red; }\n"
      ":checked { background-color: blue; }\n"
      ":valid { border-color: green; }\n"
      "@media (max-width: 600px) {\n"
      "  div { margin: 10px; }\n"
      "}\n"
      "@supports (display: flex) {\n"
      "  #cond_main { display: flex; }\n"
      "}\n",
      "@supports (display: flex) and (not (display: grid)) {\n"
      "  #cond_main { border-color: red; }\n"
      "}\n"
      "@supports selector(:has(*)) or (display: grid) {\n"
      "  #cond_main { border-style: dashed; }\n"
      "}\n"
      "@container card (min-width: 700px) {\n"
      "  #cond_main { padding: 20px; }\n"
      "}\n"
      "@namespace svg url(http://www.w3.org/2000/svg);\n"
      "@namespace \"http://www.w3.org/1999/xhtml\";\n",
      "div::before { content: \"test-before\"; }\n"
      "span:after { content: \"test-after\"; }\n"
      "li::marker { color: red; }\n"
      "div > span { color: blue; }\n"
      "div + span { color: green; }\n"
      "div ~ span { color: yellow; }\n"
      "div:first-child { color: black; }\n"
      "div:last-child { color: white; }\n"
      "div:nth-child(even) { color: gray; }\n"};

  css_text[0] = '\0';
  for (k = 0; k < sizeof(css_chunks) / sizeof(css_chunks[0]); k++) {
    UI_STRCAT(css_text, sizeof(css_text), css_chunks[k]);
  }

  rc = ui_css_parse_stylesheet(css_text, &sheet);
  if (rc != UI_ERROR_NONE || !sheet) {
    printf("Failed to parse stylesheet\n");
    return 1;
  }

  {
    struct ui_css_rule *rule = sheet->rules;
    int found_property = 0;
    while (rule) {
      if (rule->type == UI_CSS_RULE_TYPE_PROPERTY) {
        if (strcmp(rule->property_name, "--my-color") == 0) {
          found_property = 1;
          if (!rule->property_syntax ||
              strcmp(rule->property_syntax, "\"<color>\"") != 0) {
            printf("Property 'syntax' mismatch\n");
            return 1;
          }
          if (rule->property_inherits != 0) {
            printf("Property 'inherits' mismatch\n");
            return 1;
          }
          if (!rule->property_initial_value ||
              strcmp(rule->property_initial_value, "#c0ffee") != 0) {
            printf("Property 'initial-value' mismatch\n");
            return 1;
          }
        }
      }
      rule = rule->next;
    }
    if (!found_property) {
      printf("Failed to find @property rule\n");
      return 1;
    }
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
  if (rc != UI_ERROR_NONE) {
    printf("Failed to create DOM node\n");
    return 1;
  }
  ui_dom_node_set_tag_name(node, "div");
  ui_dom_node_set_attribute(node, "class", "container");
  ui_dom_node_set_attribute(node, "id", "main");
  ui_dom_node_set_attribute(node, "type", "text");
  ui_dom_node_set_attribute(node, "disabled", "");
  ui_dom_node_set_attribute(node, "href", "https://google.com");

  rc = ui_css_resolve_style(sheet, node, &style);
  if (rc != UI_ERROR_NONE || !style) {
    printf("Failed to resolve style\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "background", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "white") != 0) {
    printf("Property 'background' layer mismatch, expected 'white' (unlayered "
           "beats layered), got '%s'\n",
           val ? val : "null");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "z-index", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "10") != 0) {
    printf("Property 'z-index' layer mismatch, expected '10', got '%s'\n",
           val ? val : "null");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "color", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "green") != 0) {
    printf("Property 'color' mismatch: expected 'green' (layered important "
           "wins), got '%s'\n",
           val ? val : "null");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "border", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "1px solid black") != 0) {
    printf("Property 'border' mismatch, expected '1px solid black'\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "opacity", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "0.5") != 0) {
    printf("Property 'opacity' mismatch, expected '0.5'\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "text-decoration", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "underline") != 0) {
    printf("Property 'text-decoration' mismatch, expected 'underline'\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "padding", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "10px 20px") != 0) {
    printf("Property 'padding' mismatch\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "margin", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "10px") != 0) {
    printf("Property 'margin' mismatch, got: %s\n", val ? val : "null");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "font-weight", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "bold") != 0) {
    printf("Property 'font-weight' mismatch, expected 'bold' from :is()\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "line-height", &val);
  if (rc != UI_ERROR_NONE || strcmp(val, "1.5") != 0) {
    printf("Property 'line-height' mismatch, expected '1.5' from :where()\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "cursor", &val);
  if (rc != UI_ERROR_NOT_FOUND) {
    printf("Property 'cursor' mismatch, expected NOT FOUND from :not()\n");
    return 1;
  }

  rc = ui_css_computed_style_get_property(style, "border-style", &val);
  if (rc != UI_ERROR_NOT_FOUND) {
    printf(
        "Property 'border-style' mismatch, expected NOT FOUND from :has()\n");
    return 1;
  }

  ui_css_computed_style_destroy(style);

  /* Test :has() by adding a child */
  {
    struct ui_dom_node *child = NULL;
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &child);
    ui_dom_node_set_tag_name(child, "span");
    ui_dom_node_set_attribute(child, "class", "child");
    ui_dom_node_append_child(node, child);

    rc = ui_css_resolve_style(sheet, node, &style);
    rc = ui_css_computed_style_get_property(style, "border-style", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "dotted") != 0) {
      printf("Property 'border-style' mismatch, expected 'dotted' from :has(), "
             "got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(style);

    /* Test CSS Nesting Level 1 matching on child */
    rc = ui_css_resolve_style(sheet, child, &style);
    rc = ui_css_computed_style_get_property(style, "font-size", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "14px") != 0) {
      printf("Property 'font-size' mismatch, expected '14px' from CSS Nesting, "
             "got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(style);

    /* we do not destroy child directly because ui_dom_node_destroy(node)
     * destroys children */
  }
  /* Test state matchers */
  {
    struct ui_dom_node *state_node = NULL;
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &state_node);
    state_node->state_flags |= UI_DOM_NODE_STATE_HOVER;
    ui_dom_node_set_attribute(state_node, "class", "container");
    ui_dom_node_set_attribute(state_node, "checked", "");
    ui_dom_node_set_attribute(state_node, "aria-invalid", "0");

    rc = ui_css_resolve_style(sheet, state_node, &style);

    rc = ui_css_computed_style_get_property(style, "outline", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "2px solid red") != 0) {
      printf("Property 'outline' mismatch, expected '2px solid red' from "
             ":hover, got %s\n",
             val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "background", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "yellow") != 0) {
      printf("Property 'background' mismatch, expected 'yellow' from nested "
             "&:hover, got %s\n",
             val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "background-color", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "blue") != 0) {
      printf("Property 'background-color' mismatch, expected 'blue' from "
             ":checked, got %s\n",
             val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "border-color", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "green") != 0) {
      printf("Property 'border-color' mismatch, expected 'green' from :valid, "
             "got %s\n",
             val ? val : "null");
      return 1;
    }

    ui_css_computed_style_destroy(style);
    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(state_node);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  /* Test Pseudo-Elements representation in AST */
  {
    struct ui_css_rule *rule = sheet->rules;
    int found_before = 0;
    int found_after = 0;
    int found_marker = 0;

    while (rule) {
      if (rule->type == UI_CSS_RULE_TYPE_STYLE && rule->selectors) {
        struct ui_css_selector *sel = rule->selectors;
        /* check the last piece of the selector */
        while (sel->next)
          sel = sel->next;

        if (sel->type == UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT) {
          if (strcmp(sel->value, "before") == 0)
            found_before = 1;
          if (strcmp(sel->value, "after") == 0)
            found_after = 1;
          if (strcmp(sel->value, "marker") == 0)
            found_marker = 1;
        }
      }
      rule = rule->next;
    }

    if (!found_before || !found_after || !found_marker) {
      printf(
          "Failed to parse pseudo-elements: before=%d, after=%d, marker=%d\n",
          found_before, found_after, found_marker);
      return 1;
    }
  }

  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(node);
    assert(rc_cleanup == UI_ERROR_NONE);
  }
  ui_css_stylesheet_destroy(sheet);

  return 0;
}
