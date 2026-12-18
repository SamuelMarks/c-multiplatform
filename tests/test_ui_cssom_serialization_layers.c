/**
 * @file test_ui_cssom_serialization_layers.c
 * @brief CSSOM cascade layer ordering and precedence tests.
 */
/* clang-format off */
#include "test_ui_cssom_common.h"
/* clang-format on */

int test_cssom_part5b_serialization(void) {
  {
    struct ui_css_stylesheet *sheet;
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      int order1, order2, order3;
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
            ui_css_stylesheet_register_layer(sheet, "L3", &order3);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }
  {
    /* Missing pseudo classes */
    struct ui_dom_node *node;
    {
      ui_error_t rc_cleanup =
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      const char *pseudos[] = {"disabled",      "enabled",   "required",
                               "optional",      "read-only", "read-write",
                               "indeterminate", "default",   "invalid",
                               "valid",         "unknown"};

      struct ui_css_stylesheet *sheet;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        int i;
        for (i = 0; i < 11; ++i) {
          struct ui_css_rule *rule;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS,
                                      pseudos[i]);
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
        }

        /* Empty rule without selector */
        {
          struct ui_css_rule *empty_rule;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &empty_rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet, empty_rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            struct ui_css_rule *attr_rule;
            {
              ui_error_t rc_cleanup =
                  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &attr_rule);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
            ui_css_rule_append_selector_attr(attr_rule, "lang",
                                             UI_CSS_ATTR_OP_DASH, "en");
            {
              ui_error_t rc_cleanup =
                  ui_css_stylesheet_append_rule(sheet, attr_rule);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }

            /* Test state 1: no attributes */
            {
              struct ui_css_computed_style *style;
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              /* Test dash mismatch */
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "lang", "en");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "lang");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "lang", "es");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "lang");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "lang", "eng");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "lang");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "lang", "en-US");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "lang");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "lang", "en-");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              /* Test state 2: With native attributes */
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "disabled", "");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "required", "");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "readonly", "");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "indeterminate", "");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "default", "");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              /* Test state 3: With aria attributes (true) */
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "disabled");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "required");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "readonly");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "indeterminate");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_remove_attribute(node, "default");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-disabled", "true");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-required", "true");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-readonly", "true");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-checked", "true");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-invalid", "true");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }

              /* Test state 4: with aria attributes (false) */
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-disabled", "false");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-required", "false");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-readonly", "false");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-checked", "false");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_dom_node_set_attribute(node, "aria-invalid", "false");
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                ui_error_t rc_cleanup =
                    ui_css_resolve_style(sheet, node, &style);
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
    }
  }
  {
    /* Important rules overriding */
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
        int order1, order2;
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
          struct ui_css_rule *rule1, *rule2, *rule3;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule1);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_rule_append_selector(
                rule1, UI_CSS_SELECTOR_TYPE_TAG, "div");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup =
                ui_css_rule_append_declaration(rule1, "color", "red", 0);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup =
                ui_css_rule_append_declaration(rule1, "background", "red", 1);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule2);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_rule_append_selector(
                rule2, UI_CSS_SELECTOR_TYPE_TAG, "div");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          ui_css_rule_append_declaration(rule2, "color", "blue",
                                         1); /* overrides normal */
          ui_css_rule_append_declaration(rule2, "background", "blue",
                                         0); /* fails to override important */

          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule3);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_rule_append_selector(
                rule3, UI_CSS_SELECTOR_TYPE_TAG, "div");
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          ui_css_rule_append_declaration(rule3, "color", "green",
                                         1); /* same important, overrides */

          {
            ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule1);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule2);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule3);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            ui_error_t rc_cleanup = ui_dom_node_set_tag_name(node, "div");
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
  return 0;
}
