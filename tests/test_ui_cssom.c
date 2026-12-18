/**
 * @file test_ui_cssom.c
 * @brief CSSOM test suite entry point, malformed selectors, and OOM tests.
 */
/* clang-format off */
#include "test_ui_cssom_common.h"
/* clang-format on */

static char *my_strdup(const char *s) {
  size_t len = strlen(s);
  char *d = C_MULTIPLATFORM_MALLOC(len + 1);
  if (d)
    UI_STRCPY(d, len + 1, s);
  return d;
}

void test_malformed_selector(void) {
  struct ui_dom_node *node = NULL;
  struct ui_dom_node *child = NULL;
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_css_rule *rule = NULL;
  struct ui_css_selector *sel = NULL;
  struct ui_css_computed_style *style = NULL;

  {
    ui_error_t rc_cleanup = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_tag_name(node, "div");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup =
        ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &child);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_tag_name(child, "span");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_append_child(node, child);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* Construct malformed selector manually */
  sel = C_MULTIPLATFORM_MALLOC(sizeof(*sel));
  memset(sel, 0, sizeof(*sel));
  sel->type = UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS;
  sel->value = my_strdup("is");
  sel->nested_selector = NULL; /* MALFORMED */

  rule->selectors = sel;
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "red", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  C_MULTIPLATFORM_FREE(sel->value);
  sel->value = my_strdup("has");
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  C_MULTIPLATFORM_FREE(sel->value);
  sel->value = my_strdup("host");
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  C_MULTIPLATFORM_FREE(sel->value);
  sel->value = my_strdup("host-context");
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  sel->type = UI_CSS_SELECTOR_TYPE_ATTRIBUTE;
  C_MULTIPLATFORM_FREE(sel->value);
  sel->value = NULL; /* MALFORMED ATTRIBUTE */
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  sel->type = (enum ui_css_selector_type)999;
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  sel->type = UI_CSS_SELECTOR_TYPE_ATTRIBUTE;
  sel->value = my_strdup("class");
  sel->attr_value = my_strdup("v");
  sel->attr_op = (enum ui_css_attr_operator)999;
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  if (style) {
    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    style = NULL;
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(node);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
}

struct ui_css_selector *create_mock_selector(enum ui_css_selector_type type,
                                             const char *val) {
  struct ui_css_selector *sel = C_MULTIPLATFORM_MALLOC(sizeof(*sel));
  if (sel) {
    memset(sel, 0, sizeof(*sel));
    sel->type = type;
    if (val)
      sel->value = C_MULTIPLATFORM_STRDUP(val);
  }
  return sel;
}

void test_cssom_oom(void) {
  struct ui_dom_node *node = NULL;
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_css_computed_style *style = NULL;
  struct ui_css_variable_store *store = NULL;
  char *resolved = NULL;
  int i;
  for (i = 1; i < 20; i++) {
    g_malloc_fail_countdown = i;

    if (ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node) == UI_ERROR_NONE) {
      if (ui_css_stylesheet_create(&sheet) == UI_ERROR_NONE) {
        struct ui_css_rule *rule;
        if (ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule) ==
            UI_ERROR_NONE) {
          {
            ui_error_t rc_cleanup = ui_css_rule_append_selector(
                rule, UI_CSS_SELECTOR_TYPE_TAG, "div");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
          }
          {
            ui_error_t rc_cleanup =
                ui_css_rule_append_declaration(rule, "color", "red", 0);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
          }
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
          }
        }
        {
          ui_error_t rc_cleanup = ui_css_resolve_style(sheet, node, &style);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                      rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
        }
        ui_css_computed_style_destroy(style);
        style = NULL;
        ui_css_stylesheet_destroy(sheet);
        sheet = NULL;
      }
      ui_dom_node_destroy(node);
      node = NULL;
    }

    if (ui_css_variable_store_create(&store) == UI_ERROR_NONE) {
      {
        ui_error_t rc_cleanup =
            ui_css_variable_store_set(store, "--my-var", "red");
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                    rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_resolve_variables(store, "var(--my-var, blue)", &resolved);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                    rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
      }
      if (resolved) {
        C_MULTIPLATFORM_FREE(resolved);
        resolved = NULL;
      }
      ui_css_variable_store_destroy(store);
      store = NULL;
    }

    {
      if (ui_css_variable_store_create(&store) == UI_ERROR_NONE) {
        if (ui_css_variable_store_set(store, "--my-var", "red") ==
            UI_ERROR_NONE) {
          {
            ui_error_t rc_cleanup =
                ui_css_variable_store_set(store, "--my-var", "blue");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_OUT_OF_MEMORY);
          }
        }
        if (ui_css_resolve_variables(store, "var(--my-var, blue)", &resolved) ==
            UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(resolved);
          resolved = NULL;
        }
        {
          ui_error_t rc_cleanup = ui_css_variable_store_destroy(store);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        store = NULL;
      }
    }
    if (g_malloc_fail_countdown > 0) {
      g_malloc_fail_countdown = -1;
      break;
    }
  }
  g_malloc_fail_countdown = -1;
}

int main(void) {
  if (test_cssom_part1_selectors() != 0)
    return 1;
  if (test_cssom_part2_rules() != 0)
    return 1;
  if (test_cssom_part3_declarations() != 0)
    return 1;
  if (test_cssom_part4_stylesheets() != 0)
    return 1;
  if (test_cssom_part5_serialization() != 0)
    return 1;
  if (test_cssom_part6_memory() != 0)
    return 1;
  if (test_cssom_part7_vars() != 0)
    return 1;
  {
    struct ui_css_stylesheet *sheet = NULL;
    struct ui_css_rule *r1 = NULL;
    struct ui_css_rule *r2 = NULL;
    struct ui_dom_node *node = NULL;
    struct ui_css_computed_style *st = NULL;
    int k;

    TEST_ASSERT(ui_css_stylesheet_create(&sheet) == UI_ERROR_NONE);
    TEST_ASSERT(ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r1) ==
                UI_ERROR_NONE);
    TEST_ASSERT(ui_css_rule_append_selector(r1, UI_CSS_SELECTOR_TYPE_TAG,
                                            "div") == UI_ERROR_NONE);
    TEST_ASSERT(ui_css_rule_append_declaration(r1, "color", "red", 0) ==
                UI_ERROR_NONE);
    TEST_ASSERT(ui_css_stylesheet_append_rule(sheet, r1) == UI_ERROR_NONE);

    TEST_ASSERT(ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r2) ==
                UI_ERROR_NONE);
    TEST_ASSERT(ui_css_rule_append_selector(r2, UI_CSS_SELECTOR_TYPE_TAG,
                                            "div") == UI_ERROR_NONE);
    TEST_ASSERT(ui_css_rule_append_declaration(r2, "color", "blue", 0) ==
                UI_ERROR_NONE);
    TEST_ASSERT(ui_css_stylesheet_append_rule(sheet, r2) == UI_ERROR_NONE);

    TEST_ASSERT(ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node) ==
                UI_ERROR_NONE);
    TEST_ASSERT(ui_dom_node_set_tag_name(node, "div") == UI_ERROR_NONE);

    for (k = 0; k < 20; k++) {
      ui_error_t rc_res;
      g_malloc_fail_countdown = k;
      rc_res = ui_css_resolve_style(sheet, node, &st);
      g_malloc_fail_countdown = -1;
      if (rc_res == UI_ERROR_NONE) {
        TEST_ASSERT(ui_css_computed_style_destroy(st) == UI_ERROR_NONE);
        break;
      }
    }

    TEST_ASSERT(ui_dom_node_destroy(node) == UI_ERROR_NONE);
    TEST_ASSERT(ui_css_stylesheet_destroy(sheet) == UI_ERROR_NONE);
  }
  {
    struct ui_css_variable_store *long_store = NULL;
    char *long_resolved = NULL;
    const char *long_var_expr =
        "var(--aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
        ")";
    TEST_ASSERT(ui_css_variable_store_create(&long_store) == UI_ERROR_NONE);
    TEST_ASSERT(ui_css_resolve_variables(long_store, long_var_expr,
                                         &long_resolved) == UI_ERROR_NONE);
    TEST_ASSERT(long_resolved != NULL);
    TEST_ASSERT(strcmp(long_resolved, long_var_expr) == 0);
    C_MULTIPLATFORM_FREE(long_resolved);
    TEST_ASSERT(ui_css_variable_store_destroy(long_store) == UI_ERROR_NONE);
  }
  return 0;
}
