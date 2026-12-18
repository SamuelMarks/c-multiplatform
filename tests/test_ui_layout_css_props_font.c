/**
 * @file test_ui_layout_css_props_font.c
 * @brief Layout CSS property parser coverage (font stretch, style, weight, and
 * typography keywords).
 */

/* clang-format off */
#include "test_ui_layout_common.h"
/* clang-format on */

void test_css_parsers_part3(struct ui_dom_node *root) {
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_layout_node *lroot = NULL;
  struct ui_css_rule *rule = NULL;

  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "expanded", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "extra-expanded", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "ultra-expanded", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-stretch", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-size-adjust", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-size-adjust", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-repeat", "repeat", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-repeat", "space", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-repeat", "round", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-repeat", "no-repeat", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-repeat", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-size", "cover", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "background-size", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-decoration-break", "clone", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "box-decoration-break", "invalid-value",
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
  ui_css_rule_append_declaration(rule, "align-self", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "flex-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "flex-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "stretch", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "space-between", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "space-around", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "space-evenly", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-self", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "flex-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "flex-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "stretch", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "space-between", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "space-around", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "space-evenly", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-items", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "flex-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "flex-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "stretch", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "space-between", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "space-around", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "space-evenly", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "justify-content", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "flex-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "flex-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "center", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "stretch", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "space-between", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "space-around", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "space-evenly", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "align-content", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-direction", "row-reverse", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-direction", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-direction", "column-reverse", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-direction", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-wrap", "wrap", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-wrap", "wrap-reverse", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "flex-wrap", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "block", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "block-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "block-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "inline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "inline-start", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "inline-end", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "margin-trim", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-line", "none", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-line", "underline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-line", "overline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration-line", "line-through",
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
  ui_css_rule_append_declaration(rule, "text-decoration-line", "blink", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration", "none", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration", "underline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration", "overline", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration", "line-through", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "text-decoration", "blink", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-weight", "normal", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-weight", "bold", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-weight", "bolder", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-weight", "lighter", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "font-weight", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
}
