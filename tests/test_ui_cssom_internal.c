/**
 * @file test_ui_cssom_internal.c
 * @brief Internal unit tests for CSSOM cascade, selector specificity, and
 * `@supports` condition helpers using `greatest.h` and OOM fault injection.
 */
/* clang-format off */
#include "../src/ui_cssom_internal.h"
#include "ui_test_greatest_oom.h"
#include <string.h>
/* clang-format on */

TEST test_computed_style_create_guards_and_oom(void) {
  struct ui_css_computed_style *style = NULL;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_cssom_computed_style_create(NULL));

  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_cssom_computed_style_create(&style));
  g_malloc_fail_countdown = -1;
  ASSERT(style == NULL);

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT(style != NULL);
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  PASS();
}

TEST test_cascade_internal(void) {
  struct ui_css_computed_style *style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));

  /* Insert a dummy property to be the current one */
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 0, 0, 1, 2, 3, 10));

  /* new has higher important */
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 1, 0, 1, 2, 3, 10));

  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 1, 0, 1, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 0, 0, 1, 2, 3, 10));

  /* layer order */
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 0, 1, 1, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 0, 2, 1, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red3", 0, 0, 1, 2, 3, 10));

  /* layer order important inverted */
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 1, 1, 1, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 1, 2, 1, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red3", 1, 0, 1, 2, 3, 10));

  /* spec a */
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 0, 0, 2, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 0, 0, 3, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red3", 0, 0, 1, 2, 3, 10));

  /* spec b */
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 0, 0, 1, 2, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 0, 0, 1, 3, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red3", 0, 0, 1, 1, 3, 10));

  /* spec c */
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 0, 0, 1, 1, 3, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 0, 0, 1, 1, 4, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red3", 0, 0, 1, 1, 2, 10));

  /* source order */
  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  style = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_computed_style_create(&style));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red", 0, 0, 1, 1, 1, 10));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red2", 0, 0, 1, 1, 1, 11));
  ASSERT_EQ(UI_ERROR_NONE, ui_cssom_append_computed_declaration(
                               style, "color", "red3", 0, 0, 1, 1, 1, 9));

  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  PASS();
}

TEST test_node_has_class_whitespace(void) {
  int found = 0;

  is_cssom_class_in_list("\t\r\nfoo\t\r\nbar\t\r\n", "foo", &found);
  ASSERT_EQ(1, found);
  is_cssom_class_in_list("\t\r\nfoo\t\r\nbar\t\r\n", "bar", &found);
  ASSERT_EQ(1, found);
  is_cssom_class_in_list("\t\r\nfoo\t\r\nbar\t\r\n", "baz", &found);
  ASSERT_EQ(0, found);
  PASS();
}

TEST test_cond_is_word_whitespace(void) {
  int matched = 0;

  is_cssom_cond_word("word\t", "word", &matched);
  ASSERT_EQ(1, matched);
  is_cssom_cond_word("word\r", "word", &matched);
  ASSERT_EQ(1, matched);
  is_cssom_cond_word("word\n", "word", &matched);
  ASSERT_EQ(1, matched);
  PASS();
}

TEST test_specificity_extra(void) {
  struct ui_css_selector sel_attr;
  struct ui_css_selector sel_pe;
  int a = 0;
  int b = 0;
  int c = 0;

  memset(&sel_attr, 0, sizeof(sel_attr));
  sel_attr.type = UI_CSS_SELECTOR_TYPE_ATTRIBUTE;
  get_cssom_selector_specificity(&sel_attr, &a, &b, &c);
  ASSERT_EQ(1, b);

  memset(&sel_pe, 0, sizeof(sel_pe));
  sel_pe.type = UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT;
  get_cssom_selector_specificity(&sel_pe, &a, &b, &c);
  ASSERT_EQ(1, c);
  PASS();
}

TEST test_style_rule_selector_specificity_tie(void) {
  struct ui_dom_node *node = NULL;
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_css_rule *rule = NULL;
  struct ui_css_computed_style *style = NULL;
  ui_error_t rc;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_dom_node_set_tag_name(node, "div");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_css_stylesheet_create(&sheet);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "div");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "div");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_rule_append_declaration(rule, "color", "blue", 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_stylesheet_append_rule(sheet, rule);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_css_resolve_style(sheet, node, &style);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  ASSERT_EQ(UI_ERROR_NONE, ui_css_computed_style_destroy(style));
  ASSERT_EQ(UI_ERROR_NONE, ui_css_stylesheet_destroy(sheet));
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(node));
  PASS();
}

TEST test_supports_mock_branches(void) {
  int res = 1;
  ui_error_t rc;

  rc = ui_cssom_eval_supports_condition("(display: grid)", &res);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, res);

  rc = ui_cssom_eval_supports_condition("selector(:invalid)", &res);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, res);
  PASS();
}

static greatest_err_t sweep_cssom_computed_cascade(void *udata) {
  void *unused_udata = udata;
  struct ui_css_computed_style *style = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  ui_error_t d_rc = UI_ERROR_NONE;

  udata = unused_udata;
  rc = ui_cssom_computed_style_create(&style);
  if (rc != UI_ERROR_NONE) {
    return UI_GREATEST_OOM_MAP_ERR(rc);
  }
  rc = ui_cssom_append_computed_declaration(style, "color", "red", 0, 0, 1, 2,
                                            3, 10);
  if (rc == UI_ERROR_NONE) {
    rc = ui_cssom_append_computed_declaration(style, "background-color",
                                              "green", 1, 0, 2, 1, 0, 11);
  }
  if (rc == UI_ERROR_NONE) {
    rc = ui_cssom_append_computed_declaration(style, "color", "blue", 1, 0, 2,
                                              2, 3, 12);
  }
  d_rc = ui_css_computed_style_destroy(style);
  if (d_rc != UI_ERROR_NONE) {
    return GREATEST_ERR_FAILURE;
  }
  return UI_GREATEST_OOM_MAP_ERR(rc);
}

TEST test_cssom_greatest_oom_sweeps(void) {
  UI_ASSERT_OOM_SWEEP(sweep_cssom_computed_cascade, NULL, 1);
  UI_ASSERT_OOM_SWEEP(sweep_cssom_computed_cascade, NULL, 0);
  PASS();
}

SUITE(ui_cssom_internal_suite) {
  RUN_TEST(test_computed_style_create_guards_and_oom);
  RUN_TEST(test_cascade_internal);
  RUN_TEST(test_node_has_class_whitespace);
  RUN_TEST(test_cond_is_word_whitespace);
  RUN_TEST(test_specificity_extra);
  RUN_TEST(test_style_rule_selector_specificity_tie);
  RUN_TEST(test_supports_mock_branches);
  RUN_TEST(test_cssom_greatest_oom_sweeps);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_cssom_internal_suite);
  GREATEST_MAIN_END();
}
