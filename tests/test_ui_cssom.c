/* clang-format off */
#include "../include/ui_cssom.h"
#include "../include/ui_dom_node.h"
#include "../src/ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

#define TEST_ASSERT(cond)                                                      \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "Assert failed: %s at %d\n", #cond, __LINE__);           \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

static char *my_strdup(const char *s) {
  size_t len = strlen(s);
  char *d = C_MULTIPLATFORM_MALLOC(len + 1);
  if (d)
    UI_STRCPY(d, len + 1, s);
  return d;
}

struct ui_css_selector *create_mock_selector(enum ui_css_selector_type type,
                                             const char *val);
void test_malformed_selector(void);
void test_cssom_oom(void);
void test_coverage_ui_cssom(void);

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

void test_coverage_ui_cssom(void) {
  struct ui_dom_node *parent = NULL, *child = NULL;
  struct ui_dom_node *cov_parent = NULL, *cov_child = NULL;
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_css_computed_style *style = NULL;
  struct ui_css_rule *rule = NULL;
  struct ui_css_selector *sel = NULL;

  {
    ui_error_t rc_cleanup =
        ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &parent);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_tag_name(parent, "div");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(parent, "id", "parent-id");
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
    ui_error_t rc_cleanup = ui_dom_node_set_attribute(child, "id", "child-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(child, "class", "myclass");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_append_child(parent, child);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* Reverse order for return UI_ERROR_NONE coverage */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_ID, "child-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_a", "E", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_CLASS, "myclass");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_a", "C", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  } /* spec_a > */
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_b", "C", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_b", "A", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  } /* spec_b > */
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_c", "A", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_UNIVERSAL, NULL);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_c", "B", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  } /* spec_c > */
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  /* Forward order for goto replace coverage */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_UNIVERSAL, NULL);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_cc", "B", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_bb", "A", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_cc", "A", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  } /* replace spec_c */
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_CLASS, "myclass");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_aa", "C", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_bb", "C", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  } /* replace spec_b */
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_ID, "child-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "prop_aa", "E", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  } /* replace spec_a */
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* Layer order overrides */
  {
    int order1 = 0, order2 = 0;
    struct ui_css_rule *layer_rule1, *layer_rule2;
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_register_layer(sheet, "L1", &order1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_register_layer(sheet, "L2", &order2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule1->layer_name = C_MULTIPLATFORM_STRDUP("L1");

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule2->layer_name = C_MULTIPLATFORM_STRDUP("L2");

    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer1", "B", 0);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer2", "B", 1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule2->nested_rules = rule;

    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer1", "A", 0);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer2", "A", 1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule1->nested_rules = rule;

    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, layer_rule2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, layer_rule1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
  }

  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  /* :not(span) on child */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "not");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  sel = rule->selectors;
  sel->nested_selector = create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "span");
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "red", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* pseudo-element ::before */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT, "before");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "blue", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* id doesn't match */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_ID, "wrong-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "green", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* :has(div) with nested selector to cover 1100s branch */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "has");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  sel = rule->selectors;
  sel->nested_selector = create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "div");
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "margin", "10px", 0);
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
  {
    ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup =
        ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &cov_parent);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_tag_name(cov_parent, "div");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(cov_parent, "id", "parent-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &cov_child);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_tag_name(cov_child, "span");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(cov_child, "id", "child-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(cov_child, "class", "myclass");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_append_child(cov_parent, cov_child);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  /* :not(span) on child */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "not");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  sel = rule->selectors;
  sel->nested_selector = create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "span");
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "red", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* pseudo-element ::before */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT, "before");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "blue", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* id doesn't match */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_ID, "wrong-id");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "color", "green", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* :has(div) with nested selector to cover 1100s branch */
  {
    ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_rule_append_selector(
        rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "has");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  sel = rule->selectors;
  sel->nested_selector = create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "div");
  {
    ui_error_t rc_cleanup =
        ui_css_rule_append_declaration(rule, "margin", "10px", 0);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, cov_child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* Layer order overrides: L1 then L2 */
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    int order1 = 0, order2 = 0;
    struct ui_css_rule *layer_rule1, *layer_rule2;
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_register_layer(sheet, "L3", &order1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_register_layer(sheet, "L4", &order2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule1->layer_name = C_MULTIPLATFORM_STRDUP("L3");

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule2->layer_name = C_MULTIPLATFORM_STRDUP("L4");

    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_normal2", "A", 0);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_important2", "A", 1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule1->nested_rules = rule;

    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_normal2", "B", 0);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_important2", "B", 1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule2->nested_rules = rule;

    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, layer_rule1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, layer_rule2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, cov_child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    int order1 = 0, order2 = 0;
    struct ui_css_rule *layer_rule1, *layer_rule2;
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_register_layer(sheet, "L3", &order1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_register_layer(sheet, "L4", &order2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule1->layer_name = C_MULTIPLATFORM_STRDUP("L3");

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule2->layer_name = C_MULTIPLATFORM_STRDUP("L4");

    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_normal2", "A", 0);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_important2", "A", 1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule1->nested_rules = rule;

    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_normal2", "B", 0);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_append_declaration(rule, "prop_layer_important2", "B", 1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    layer_rule2->nested_rules = rule;

    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, layer_rule1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, layer_rule2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    ui_error_t rc_cleanup = ui_css_resolve_style(sheet, cov_child, &style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(cov_parent);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(parent);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
}

int test_cssom_part1_selectors(void);
int test_cssom_part2_rules(void);
int test_cssom_part3_declarations(void);
int test_cssom_part4_stylesheets(void);
int test_cssom_part5_serialization(void);
int test_cssom_part6_memory(void);
int test_cssom_part7_vars(void);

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
