/**
 * @file test_ui_layout_css_props_box.c
 * @brief Layout CSS property parser coverage (pagination, overflow, box model,
 * and positioning).
 */

/* clang-format off */
#include "test_ui_layout_common.h"
/* clang-format on */

void test_css_parsers_part1(struct ui_dom_node *root) {
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_layout_node *lroot = NULL;
  struct ui_css_rule *rule = NULL;

  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "avoid", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "always", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "avoid-page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "recto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "verso", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "avoid-column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "avoid-region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-before", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "avoid", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "always", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "avoid-page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "recto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "verso", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "avoid-column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "avoid-region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-after", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "avoid", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "always", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "avoid-page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "recto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "verso", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "avoid-column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "avoid-region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "break-inside", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "avoid", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "always", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "avoid-page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "recto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "verso", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "avoid-column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "avoid-region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-before", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "avoid", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "always", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "avoid-page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "recto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "verso", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "avoid-column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "avoid-region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-after", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "avoid", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "always", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "all", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "avoid-page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "page", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "left", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "right", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "recto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "verso", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "avoid-column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "column", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "avoid-region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "region", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "page-break-inside", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow", "hidden", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow", "scroll", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-x", "hidden", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-x", "scroll", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-x", "auto", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-x", "invalid-value", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-y", "hidden", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
  ui_css_stylesheet_create(&sheet);
  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_CLASS, "test-class");
  ui_css_rule_append_declaration(rule, "overflow-y", "scroll", 0);
  rule->next = sheet->rules;
  sheet->rules = rule;
  ui_layout_tree_generate(root, sheet, &lroot);
  if (lroot)
    ui_layout_tree_destroy(lroot);
  ui_css_stylesheet_destroy(sheet);
}

void test_css_parsers(void) {
  struct ui_dom_node *root = NULL;

  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  ui_dom_node_set_tag_name(root, "div");
  ui_dom_node_set_attribute(root, "class", "blk");
  ui_dom_node_set_attribute(root, "class", "test-class");

  test_css_parsers_part1(root);
  test_css_parsers_part2(root);
  test_css_parsers_part3(root);

  ui_dom_node_destroy(root);
}
