/**
 * @file test_ui_cssom_cascade_coverage.c
 * @brief CSSOM cascade, layer precedence, and selector coverage tests.
 */
/* clang-format off */
#include "test_ui_cssom_common.h"
/* clang-format on */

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
