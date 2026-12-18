/**
 * @file test_ui_layout_css_props_align.c
 * @brief Layout CSS property parser coverage (flexbox, grid alignment, writing
 * modes, and lists).
 */

/* clang-format off */
#include "test_ui_layout_common.h"
/* clang-format on */

void test_css_parsers_part2(struct ui_dom_node *root) {
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_layout_node *lroot = NULL;
  struct ui_css_rule *rule = NULL;

  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-y", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-y", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "both", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "minimum", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "maximum", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "clear", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-flow", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-through", "wrap", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "wrap-through", "none", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "nowrap", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "pre", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "pre-wrap", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "pre-line", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "break-spaces", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "white-space", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "justify", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "match-parent", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "justify-all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-align", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "word-break", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "word-break", "keep-all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "word-break", "break-all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "word-break", "break-word", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "word-break", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "hyphens", "none", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "hyphens", "manual", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "hyphens", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "writing-mode", "horizontal-tb", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "writing-mode", "vertical-rl", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "writing-mode", "vertical-lr", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "writing-mode", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "direction", "ltr", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "direction", "rtl", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "direction", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "embed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "bidi-override", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "isolate", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "isolate-override", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "plaintext", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "unicode-bidi", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "line-grid", "create", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "line-grid", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "line-snap", "baseline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "line-snap", "contain", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "line-snap", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-snap", "block-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-snap", "block-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-snap", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-snap", "baseline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-snap", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-insert", "padding", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-insert", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-align", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-align", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-align", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-align", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-round", "down", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-round", "nearest", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "block-step-round", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "color-scheme", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "color-scheme", "light", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "color-scheme", "dark", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "color-scheme", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "print-color-adjust", "exact", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "print-color-adjust", "invalid-value",
                                 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "forced-color-adjust", "none", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "forced-color-adjust",
                                 "preserve-parent-color", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-orientation", "mixed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-orientation", "upright", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-orientation", "sideways", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-orientation", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-style", "double", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-style", "dotted", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-style", "dashed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-style", "wavy", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-style", "invalid-value",
                                 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-style", "italic", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-style", "oblique", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-style", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "ultra-condensed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "extra-condensed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "condensed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "semi-condensed", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "semi-expanded", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
}
