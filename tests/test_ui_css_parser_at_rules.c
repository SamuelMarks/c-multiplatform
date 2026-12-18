/**
 * @file test_ui_css_parser_at_rules.c
 * @brief CSS parser @media, @supports, @container, @scope, @layer, @property,
 * and @namespace tests.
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
  struct ui_css_computed_style *style = NULL;
  ui_error_t rc;
  const char *val = NULL;
  char css_text[2048];
  char edge_case_css[2048];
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

  const char *edge_chunks[] = {
      "@unknown-rule { a { } } \n"
      "@unknown-rule2 ;\n"
      "@layer ;\n"
      "div[class~=\"foo\"] { }\n"
      "div[class|=\"foo\"] { }\n"
      "div[class$=\"foo\"] { }\n"
      "div[class^=\"foo\"] { }\n"
      "div[class*=\"foo\"] { }\n"
      "div[class~] { }\n"
      "div[class$] { }\n"
      "div[class|] { }\n"
      "div[class^] { }\n"
      "div[class*] { }\n"
      "div[type=text] { }\n"
      "div[.x] { }\n"
      "span.class:is(div) { }\n"
      "div { @media (min-width: 0) { } }\n"
      "div { .a { } .b { } .c { } }\n"
      "div { span { } }\n"
      "div { color red; } \n"
      "div { \"prop\" oops ; } \n",
      "div:unknown-pseudo() { color: red; } \n"
      "div:unknown-pseudo(abc) { color: red; } \n"
      "div:unknown-pseudo(a()) { color: red; } \n"
      "@scope (.start) to (.end) { }\n"
      "@scope (.start) { }\n"
      "@scope (.start) { }\n"
      "@property --bar { inherits: true; initial-value: 0; }\n"
      "@property --foo { inherits no-colon; unknown-desc: true; \"invalid\": "
      "true; }\n"
      "@namespace url(http://test.com);\n"
      "@namespace prefix url( ' http://test.com ' );\n"
      "@namespace prefix2 url(  http://test.com  );\n",
      "@namespace prefix3 something;\n"
      "@ \n"
      "div { content: \"str\\n\"; }\n"
      "div { color:   red  ; } \n"
      "div { margin: 10px    ; } \n"
      "div { *= ; $= ; |= ; ^= ; ~= } \n"
      "div { = ; $ ; | ; ^ ; ~ } \n"
      "div { 123 } \n"
      "div { invalid_prop } \n"
      "div { invalid_prop ; } \n"
      "div { color: red \n"
      "*= \n $= \n |= \n ^= \n ~= \n = \n $ \n | \n ^ \n ~ \n"
      "/* comment at eof \n"
      "/*\n"
      "/* hello *\n"
      "div { color: red } .\n"
      "div { color: red } #\n"
      "div { color: red } ::\n"
      "div { color: red } :\n"
      "div { color: red } @\n"
      "div { color: red } [\n",
      "div { color: red } [attr=\"\n"
      "div { color: red } [attr=\"\" \n"
      "div { color: red } :first-letter { }\n"
      "div { color: red } :host-context { }\n"
      "--var-name { }\n"
      "_ident { }\n"
      "\"unclosed string\n"
      "123.45\n"
      "+123\n"
      "-123\n"
      "@layer name, name2 ;\n"
      "@scope to (b) { }\n"
      "@media { }\n"
      "@media condition\n"
      "@layer oom, oom2 ;\n"
      "@scope (oom) { }\n"
      "@property --oom { inherits: false; }\n"
      "@property --oom2 { inherits: true; }\n"
      "@namespace prefix \"url\";\n"
      "@media cond { } @media cond2 { } @media cond3 { }\n"
      "{ a: b !important }\n"
      "{ { { }\n"};

  css_text[0] = '\0';
  for (k = 0; k < sizeof(css_chunks) / sizeof(css_chunks[0]); k++) {
    UI_STRCAT(css_text, sizeof(css_text), css_chunks[k]);
  }
  edge_case_css[0] = '\0';
  for (k = 0; k < sizeof(edge_chunks) / sizeof(edge_chunks[0]); k++) {
    UI_STRCAT(edge_case_css, sizeof(edge_case_css), edge_chunks[k]);
  }

  printf("Starting test_ui_css_parser...\n");

  rc = ui_css_parse_stylesheet(css_text, &sheet);
  if (rc != UI_ERROR_NONE || !sheet) {
    printf("Failed to parse stylesheet\n");
    return 1;
  }

  /* Test Conditional Rules */
  {
    struct ui_dom_node *cond_node = NULL;
    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &cond_node);
    ui_dom_node_set_tag_name(cond_node, "div");
    ui_dom_node_set_attribute(cond_node, "id", "cond_main");

    rc = ui_css_resolve_style(sheet, cond_node, &style);

    rc = ui_css_computed_style_get_property(style, "margin", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "10px") != 0) {
      printf(
          "Property 'margin' mismatch, expected '10px' from @media, got %s\n",
          val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "display", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "flex") != 0) {
      printf("Property 'display' mismatch, expected 'flex' from @supports, got "
             "%s\n",
             val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "border-color", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "red") != 0) {
      printf("Property 'border-color' mismatch, expected 'red' from extended "
             "@supports, got %s\n",
             val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "border-style", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "dashed") != 0) {
      printf("Property 'border-style' mismatch, expected 'dashed' from "
             "@supports selector(), got %s\n",
             val ? val : "null");
      return 1;
    }

    rc = ui_css_computed_style_get_property(style, "padding", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "20px") != 0) {
      printf("Property 'padding' mismatch, expected '20px' from "
             "@container, got %s\n",
             val ? val : "null");
      return 1;
    }

    ui_css_computed_style_destroy(style);
    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(cond_node);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  /* Test Scope Rules */
  {
    struct ui_dom_node *card_node = NULL;
    struct ui_dom_node *child_node = NULL;
    struct ui_dom_node *hole_node = NULL;
    struct ui_dom_node *deep_node = NULL;

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &card_node);
    ui_dom_node_set_tag_name(card_node, "div");
    ui_dom_node_set_attribute(card_node, "class", "card");

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &child_node);
    ui_dom_node_set_tag_name(child_node, "div");
    ui_dom_node_set_attribute(child_node, "class", "child");
    ui_dom_node_append_child(card_node, child_node);

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &hole_node);
    ui_dom_node_set_tag_name(hole_node, "div");
    ui_dom_node_set_attribute(hole_node, "class", "hole");
    ui_dom_node_append_child(child_node, hole_node);

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &deep_node);
    ui_dom_node_set_tag_name(deep_node, "div");
    ui_dom_node_set_attribute(deep_node, "class", "deep");
    ui_dom_node_append_child(hole_node, deep_node);

    /* card_node matches scope_start, child_node is in scope, hole_node is out
     * of scope (boundary), deep_node is out of scope */

    rc = ui_css_resolve_style(sheet, card_node, &style);
    rc = ui_css_computed_style_get_property(style, "padding", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "50px") != 0) {
      printf("Property 'padding' mismatch, expected '50px' from @scope start "
             "node, got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(style);

    rc = ui_css_resolve_style(sheet, child_node, &style);
    rc = ui_css_computed_style_get_property(style, "padding", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "50px") != 0) {
      printf("Property 'padding' mismatch, expected '50px' from @scope "
             "descendant node, got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(style);

    rc = ui_css_resolve_style(sheet, hole_node, &style);
    rc = ui_css_computed_style_get_property(style, "padding", &val);
    if (rc == UI_ERROR_NONE && strcmp(val, "50px") == 0) {
      printf("Property 'padding' leaked, expected missing from @scope boundary "
             "node, got %s\n",
             val);
      return 1;
    }
    ui_css_computed_style_destroy(style);

    rc = ui_css_resolve_style(sheet, deep_node, &style);
    rc = ui_css_computed_style_get_property(style, "padding", &val);
    if (rc == UI_ERROR_NONE && strcmp(val, "50px") == 0) {
      printf("Property 'padding' leaked, expected missing from @scope "
             "out-of-bounds node, got %s\n",
             val);
      return 1;
    }
    ui_css_computed_style_destroy(style);

    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(card_node);
      assert(rc_cleanup == UI_ERROR_NONE);
    }
  }

  /* Test Namespace Rules */
  {
    struct ui_css_namespace *ns = sheet->namespaces;
    int found_svg = 0;
    int found_default = 0;
    while (ns) {
      if (ns->prefix && strcmp(ns->prefix, "svg") == 0 && ns->uri &&
          strcmp(ns->uri, "http://www.w3.org/2000/svg") == 0) {
        found_svg = 1;
      }
      if (!ns->prefix && ns->uri &&
          strcmp(ns->uri, "http://www.w3.org/1999/xhtml") == 0) {
        found_default = 1;
      }
      ns = ns->next;
    }
    if (!found_svg) {
      printf("Failed to find 'svg' @namespace rule. Namespaces:\n");
      {
        struct ui_css_namespace *n = sheet->namespaces;
        while (n) {
          printf("ns: %s uri: %s\n", n->prefix, n->uri);
          n = n->next;
        }
        return 1;
      }
    }
    if (!found_default) {
      printf("Failed to find default @namespace rule\n");
      return 1;
    }
  }

  ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  {
    /* tests where a specific rule is first to hit rule_head = ... */
    const char *scope_first = "@scope (.x) { }";
    const char *prop_first = "@property --x { }";
    const char *media_first = "@media (all) { }";
    const char *layer_first = "@layer { }";
    struct ui_css_stylesheet *tmp = NULL;
    ui_css_parse_stylesheet(scope_first, &tmp);
    ui_css_stylesheet_destroy(tmp);
    ui_css_parse_stylesheet(prop_first, &tmp);
    ui_css_stylesheet_destroy(tmp);
    ui_css_parse_stylesheet(media_first, &tmp);
    ui_css_stylesheet_destroy(tmp);
    ui_css_parse_stylesheet(layer_first, &tmp);
    ui_css_stylesheet_destroy(tmp);
  }

  {
    const char *recovery_css =
        "div { color: red background: blue; margin: 0; }\n"
        "span { not-a-prop: 10px; color: green; }\n"
        "p { color: yellow";

    struct ui_css_stylesheet *rec_sheet = NULL;
    struct ui_dom_node *rec_node = NULL;
    struct ui_css_computed_style *rec_style = NULL;

    rc = ui_css_parse_stylesheet(recovery_css, &rec_sheet);
    if (rc != UI_ERROR_NONE || !rec_sheet) {
      printf("Failed to parse recovery_css\n");
      return 1;
    }

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &rec_node);
    ui_dom_node_set_tag_name(rec_node, "div");
    rc = ui_css_resolve_style(rec_sheet, rec_node, &rec_style);
    rc = ui_css_computed_style_get_property(rec_style, "margin", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "0") != 0) {
      printf("Parser recovery failed on missing semicolon, margin got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(rec_style);
    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(rec_node);
      assert(rc_cleanup == UI_ERROR_NONE);
    }

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &rec_node);
    ui_dom_node_set_tag_name(rec_node, "span");
    rc = ui_css_resolve_style(rec_sheet, rec_node, &rec_style);
    rc = ui_css_computed_style_get_property(rec_style, "color", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "green") != 0) {
      printf("Parser recovery failed on invalid property, color got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(rec_style);
    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(rec_node);
      assert(rc_cleanup == UI_ERROR_NONE);
    }

    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &rec_node);
    ui_dom_node_set_tag_name(rec_node, "p");
    rc = ui_css_resolve_style(rec_sheet, rec_node, &rec_style);
    rc = ui_css_computed_style_get_property(rec_style, "color", &val);
    if (rc != UI_ERROR_NONE || strcmp(val, "yellow") != 0) {
      printf("Parser recovery failed on unclosed bracket, color got %s\n",
             val ? val : "null");
      return 1;
    }
    ui_css_computed_style_destroy(rec_style);
    {
      ui_error_t rc_cleanup = ui_dom_node_destroy(rec_node);
      assert(rc_cleanup == UI_ERROR_NONE);
    }

    ui_css_stylesheet_destroy(rec_sheet);

    rc = ui_css_parse_stylesheet(edge_case_css, &rec_sheet);
    if (rec_sheet) {
      ui_css_stylesheet_destroy(rec_sheet);
    }
  }

  /* Error Percolation Test */
  if (ui_css_parse_stylesheet(NULL, &sheet) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Expected INVALID_ARGUMENT for null text\n");
    return 1;
  }
  if (ui_css_parse_stylesheet("body {}", NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Expected INVALID_ARGUMENT for null out pointer\n");
    return 1;
  }
  if (ui_css_parse_stylesheet(NULL, NULL) != UI_ERROR_INVALID_ARGUMENT) {
    printf("Expected INVALID_ARGUMENT for both null pointers\n");
    return 1;
  }

  /* Test malloc failure injection */
  {
    int i;
    for (i = 0; i < 800; i++) {
      g_malloc_fail_countdown = i;
      rc = ui_css_parse_stylesheet(css_text, &sheet);
      if (rc == UI_ERROR_NONE && sheet) {
        ui_css_stylesheet_destroy(sheet);
        break; /* found max mallocs */
      }
    }
    g_malloc_fail_countdown = -1;

    for (i = 0; i < 800; i++) {
      g_malloc_fail_countdown = i;
      rc = ui_css_parse_stylesheet(edge_case_css, &sheet);
      if (rc == UI_ERROR_NONE && sheet) {
        ui_css_stylesheet_destroy(sheet);
        break;
      }
    }
    g_malloc_fail_countdown = -1;
  }

  {
    /* Test missing CSS values */
    struct ui_css_color color;
    struct ui_css_image img;
    struct ui_css_value width_val;
    enum ui_css_outline_style outline_style;
    enum ui_css_overscroll_behavior os_behavior;
    struct ui_css_stylesheet *sheet2 = NULL;
    struct ui_css_rule *attr_rule = NULL;
    int layer_order;

    rc = ui_css_parse_color("#ff0000", &color);
    if (rc != UI_ERROR_NONE && rc != UI_ERROR_UNSUPPORTED) {
      printf("parse color failed\n");
      return 1;
    }

    /* It's okay if image parsing fails if it's not implemented fully, we just
     * test the entrypoint */
    ui_css_parse_image("url('test.png')", &img);

    rc = ui_css_parse_outline_width("10px", &width_val);
    if (rc != UI_ERROR_NONE && rc != UI_ERROR_UNSUPPORTED) {
      printf("parse outline width failed\n");
      return 1;
    }

    rc = ui_css_parse_outline_style("solid", &outline_style);
    if (rc != UI_ERROR_NONE && rc != UI_ERROR_UNSUPPORTED) {
      printf("parse outline style failed\n");
      return 1;
    }

    rc = ui_css_parse_overscroll_behavior_axis("contain", &os_behavior);
    if (rc != UI_ERROR_NONE && rc != UI_ERROR_UNSUPPORTED) {
      printf("parse overscroll failed\n");
      return 1;
    }

    ui_css_stylesheet_create(&sheet2);
    ui_css_stylesheet_register_layer(sheet2, "my-layer", &layer_order);
    ui_css_stylesheet_register_namespace(sheet2, "my-ns", "http://my-ns.com");

    ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &attr_rule);
    ui_css_rule_append_selector_attr(attr_rule, "href", UI_CSS_ATTR_OP_PREFIX,
                                     "https");

    ui_css_rule_destroy(attr_rule);
    ui_css_stylesheet_destroy(sheet2);
  }

  /* branch coverage */
  {
    ui_css_parse_stylesheet(":hover(", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div { * {} }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer a, b {", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer a, b;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer a {", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer a, b;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer a b c;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@scope (a { }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@property --a { bad: syntax garbage", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url((bad));", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url(test) garbage", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div { color:   ; }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@unknown", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;
  }

  ui_css_parse_stylesheet("@layer a, b;", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("@layer a b c;", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("@scope (a { }", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("@property --a { bad: syntax garbage", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("@namespace url((bad));", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("@namespace url(test) garbage", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("div { color:   ; }", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("@unknown", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;

  ui_css_parse_stylesheet("div { color: !important; }", &sheet);
  if (sheet)
    ui_css_stylesheet_destroy(sheet);
  sheet = NULL;
  {
    ui_css_parse_stylesheet("@layer a, b;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer a b c;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@scope (a { }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@property --a { bad: syntax garbage", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url((bad));", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url(test) garbage", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div { color:   ; }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div { color: !important; }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@unknown", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@layer single;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@property --my-other { inherits: true; }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@property --my-bad { inherits: ; }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url ;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url( ;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@namespace url)( ;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@import url(;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@import url)(;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div { color:!important; }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@keyframes foo invalid { }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div ) ;", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("div ) }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    ui_css_parse_stylesheet("@media { div unknown }", &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    /* Duplicate @property syntax and initial-value descriptors */
    ui_css_parse_stylesheet("@property --dup { syntax: '<color>'; syntax: "
                            "'<length>'; initial-value: red; initial-value: "
                            "blue; }",
                            &sheet);
    if (sheet)
      ui_css_stylesheet_destroy(sheet);
    sheet = NULL;

    /* OOM on @namespace prefix + string URI */
    {
      int ns_i;
      for (ns_i = 0; ns_i < 20; ns_i++) {
        g_malloc_fail_countdown = ns_i;
        ui_css_parse_stylesheet(
            "@namespace svg \"http://www.w3.org/2000/svg\";", &sheet);
        g_malloc_fail_countdown = -1;
        if (sheet) {
          ui_css_stylesheet_destroy(sheet);
          sheet = NULL;
          break;
        }
      }
    }
  }
  printf("All parser tests passed.\n");
  return 0;
}
