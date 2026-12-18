/**
 * @file test_ui_cssom_memory.c
 * @brief CSSOM memory lifecycle and layer cascade resolution tests.
 */
/* clang-format off */
#include "test_ui_cssom_common.h"
/* clang-format on */

int test_cssom_part6_memory(void) {
  {
    /* More coverage */
    struct ui_dom_node *node;
    {
      ui_error_t rc_cleanup =
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      struct ui_css_stylesheet *sheet;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        struct ui_css_rule *r1, *r2, *r3, *r4, *r5;
        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r1);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_css_rule_append_selector(
              r1, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "not");
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, r1);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r2);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        ui_css_rule_append_selector(r2, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS,
                                    "checked");
        {
          ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, r2);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r3);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        ui_css_rule_append_selector(r3, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS,
                                    "target");
        {
          ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, r3);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r4);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        ui_css_rule_append_selector(r4, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS,
                                    "target-within");
        {
          ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, r4);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_SCOPE, &r5);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        r5->scope_start = NULL;
        r5->scope_end = NULL;
        {
          struct ui_css_rule *r5_nested;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r5_nested);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_rule_append_selector(
                r5_nested, UI_CSS_SELECTOR_TYPE_TAG, "div");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          r5->nested_rules = r5_nested;
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, r5);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          /* has(.container) */
          {
            struct ui_css_rule *r6;
            {
              ui_error_t rc_cleanup =
                  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r6);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
            {
              struct ui_css_selector *has_container = create_mock_selector(
                  UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "has");
              struct ui_css_selector *nested_container = create_mock_selector(
                  UI_CSS_SELECTOR_TYPE_CLASS, ".container");
              has_container->nested_selector = nested_container;
              r6->selectors = has_container;
              {
                ui_error_t rc_cleanup =
                    ui_css_stylesheet_append_rule(sheet, r6);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              {
                ui_error_t rc_cleanup = ui_dom_node_set_tag_name(node, "div");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "checked", "");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              {
                struct ui_dom_node *container_child;
                {
                  ui_error_t rc_cleanup = ui_dom_node_create(
                      UI_DOM_NODE_TYPE_ELEMENT, &container_child);
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }
                {
                  ui_error_t rc_cleanup = ui_dom_node_set_attribute(
                      container_child, "class", "container");
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }
                {
                  ui_error_t rc_cleanup =
                      ui_dom_node_append_child(node, container_child);
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }

                {
                  struct ui_css_computed_style *style;
                  {
                    ui_error_t rc_cleanup =
                        ui_css_resolve_style(sheet, node, &style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_css_computed_style_destroy(style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }

                  {
                    ui_error_t rc_cleanup =
                        ui_dom_node_remove_attribute(node, "checked");
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_dom_node_set_attribute(node, "aria-checked", "true");
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_css_resolve_style(sheet, node, &style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_css_computed_style_destroy(style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }

                  {
                    ui_error_t rc_cleanup = ui_dom_node_set_attribute(
                        node, "aria-checked", "false");
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_css_resolve_style(sheet, node, &style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_css_computed_style_destroy(style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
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
              }
            }
          }
        }
      }
    }
  }

  {
    /* Missing edge cases */
    struct ui_dom_node *node;
    {
      ui_error_t rc_cleanup =
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_set_tag_name(node, "div");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      struct ui_css_stylesheet *sheet;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        struct ui_css_rule *r1;
        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &r1);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        ui_css_rule_append_selector(r1, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS,
                                    "read-write");
        {
          ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, r1);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          struct ui_css_computed_style *style;

          /* :read-write with disabled attribute */
          {
            ui_error_t rc_cleanup =
                ui_dom_node_set_attribute(node, "disabled", "");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_resolve_style(sheet, node, &style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          /* :read-write with aria-disabled */
          {
            ui_error_t rc_cleanup =
                ui_dom_node_remove_attribute(node, "disabled");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup =
                ui_dom_node_set_attribute(node, "aria-disabled", "true");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_resolve_style(sheet, node, &style);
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
            ui_error_t rc_cleanup = ui_dom_node_destroy(node);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
        }
      }
    }
  }

  {
    /* Text node matching */
    struct ui_dom_node *node;
    {
      ui_error_t rc_cleanup = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &node);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      struct ui_css_stylesheet *sheet;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        struct ui_css_rule *rule;
        struct ui_css_selector *sel = NULL;
        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_css_rule_append_selector(
              rule, UI_CSS_SELECTOR_TYPE_TAG, "div");
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          struct ui_css_computed_style *style;
          {
            ui_error_t rc_cleanup = ui_css_resolve_style(sheet, node, &style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            struct ui_dom_node *parent;
            {
              ui_error_t rc_cleanup =
                  ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &parent);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }

            {
              struct ui_dom_node *wrapper;
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &wrapper);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_dom_node_append_child(wrapper, node);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_append_child(parent, wrapper);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              {
                struct ui_css_rule *has_rule;
                {
                  ui_error_t rc_cleanup =
                      ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &has_rule);
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }

                {
                  struct ui_css_selector *has_sel = create_mock_selector(
                      UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "has");
                  struct ui_css_selector *nested_div =
                      create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "div");
                  has_sel->nested_selector = nested_div;
                  has_rule->selectors = has_sel;

                  {
                    ui_error_t rc_cleanup =
                        ui_css_stylesheet_append_rule(sheet, has_rule);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }

                  {
                    ui_error_t rc_cleanup =
                        ui_css_resolve_style(sheet, parent, &style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    ui_error_t rc_cleanup =
                        ui_css_computed_style_destroy(style);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }

                  {
                    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }

                  {
                    struct ui_dom_node *cov_parent = NULL, *cov_child = NULL;
                    {
                      ui_error_t rc_cleanup = ui_dom_node_create(
                          UI_DOM_NODE_TYPE_ELEMENT, &cov_parent);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_dom_node_set_tag_name(cov_parent, "div");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_dom_node_set_attribute(
                          cov_parent, "id", "parent-id");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_dom_node_create(
                          UI_DOM_NODE_TYPE_ELEMENT, &cov_child);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_dom_node_set_tag_name(cov_child, "span");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_dom_node_set_attribute(
                          cov_child, "id", "child-id");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_dom_node_set_attribute(
                          cov_child, "class", "myclass");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_dom_node_append_child(cov_parent, cov_child);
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
                      ui_error_t rc_cleanup =
                          ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_selector(
                          rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "not");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    sel = rule->selectors;
                    sel->nested_selector =
                        create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "span");
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                          rule, "color", "red", 0);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_stylesheet_append_rule(sheet, rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }

                    /* pseudo-element ::before */
                    {
                      ui_error_t rc_cleanup =
                          ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_selector(
                          rule, UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT, "before");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                          rule, "color", "blue", 0);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_stylesheet_append_rule(sheet, rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }

                    /* id doesn't match */
                    {
                      ui_error_t rc_cleanup =
                          ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_selector(
                          rule, UI_CSS_SELECTOR_TYPE_ID, "wrong-id");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                          rule, "color", "green", 0);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_stylesheet_append_rule(sheet, rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }

                    /* :has(div) with nested selector to cover 1100s branch */
                    {
                      ui_error_t rc_cleanup =
                          ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_selector(
                          rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, "has");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    sel = rule->selectors;
                    sel->nested_selector =
                        create_mock_selector(UI_CSS_SELECTOR_TYPE_TAG, "div");
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                          rule, "margin", "10px", 0);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_stylesheet_append_rule(sheet, rule);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }

                    {
                      ui_error_t rc_cleanup =
                          ui_css_resolve_style(sheet, cov_child, &style);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_computed_style_destroy(style);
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
                            ui_css_stylesheet_register_layer(sheet, "L3",
                                                             &order1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_register_layer(sheet, "L4",
                                                             &order2);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }

                      {
                        ui_error_t rc_cleanup = ui_css_rule_create(
                            UI_CSS_RULE_TYPE_LAYER, &layer_rule1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule1->layer_name = C_MULTIPLATFORM_STRDUP("L3");

                      {
                        ui_error_t rc_cleanup = ui_css_rule_create(
                            UI_CSS_RULE_TYPE_LAYER, &layer_rule2);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule2->layer_name = C_MULTIPLATFORM_STRDUP("L4");

                      {
                        ui_error_t rc_cleanup =
                            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_selector(
                            rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_normal2", "A", 0);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_important2", "A", 1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule1->nested_rules = rule;

                      {
                        ui_error_t rc_cleanup =
                            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_selector(
                            rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_normal2", "B", 0);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_important2", "B", 1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule2->nested_rules = rule;

                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_append_rule(sheet, layer_rule1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_append_rule(sheet, layer_rule2);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_resolve_style(sheet, cov_child, &style);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_computed_style_destroy(style);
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
                            ui_css_stylesheet_register_layer(sheet, "L3",
                                                             &order1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_register_layer(sheet, "L4",
                                                             &order2);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }

                      {
                        ui_error_t rc_cleanup = ui_css_rule_create(
                            UI_CSS_RULE_TYPE_LAYER, &layer_rule1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule1->layer_name = C_MULTIPLATFORM_STRDUP("L3");

                      {
                        ui_error_t rc_cleanup = ui_css_rule_create(
                            UI_CSS_RULE_TYPE_LAYER, &layer_rule2);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule2->layer_name = C_MULTIPLATFORM_STRDUP("L4");

                      {
                        ui_error_t rc_cleanup =
                            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_selector(
                            rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_normal2", "A", 0);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_important2", "A", 1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule1->nested_rules = rule;

                      {
                        ui_error_t rc_cleanup =
                            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_selector(
                            rule, UI_CSS_SELECTOR_TYPE_TAG, "span");
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_normal2", "B", 0);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                            rule, "prop_layer_important2", "B", 1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      layer_rule2->nested_rules = rule;

                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_append_rule(sheet, layer_rule1);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_append_rule(sheet, layer_rule2);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_resolve_style(sheet, cov_child, &style);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup =
                          ui_css_computed_style_destroy(style);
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
                    /* node is destroyed when parent is destroyed */
                  }
                }
              }
            }
          }
        }
      }
    }
  }

  return test_cssom_part6b_memory();
}
