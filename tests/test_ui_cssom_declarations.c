/**
 * @file test_ui_cssom_declarations.c
 * @brief CSSOM declaration and condition parenthesis error tests.
 */
/* clang-format off */
#include "test_ui_cssom_common.h"
/* clang-format on */

int test_cssom_part3_declarations(void) {
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_css_rule *rule = NULL;
  struct ui_dom_node *node = NULL;
  struct ui_css_computed_style *style = NULL;
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    /* Test evaluating condition parenthesis errors */
    struct ui_css_rule *rule_sub1;

    struct ui_css_stylesheet *tmp_sheet = NULL;
    struct ui_css_computed_style *tmp_style = NULL;
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    rule_sub1->supports_condition =
        ui_mock_strdup("((display: flex"); /* missing ) */
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_append_rule(tmp_sheet, rule_sub1);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup = ui_css_resolve_style(tmp_sheet, node, &tmp_style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                  rc_cleanup == UI_ERROR_PARSE_FAILED);
    }
    if (tmp_style) {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(tmp_style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      tmp_style = NULL;
    }

    {
      ui_error_t rc_cleanup = ui_css_stylesheet_destroy(tmp_sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    struct ui_css_rule *rule_sub2;
    struct ui_css_stylesheet *tmp_sheet = NULL;
    struct ui_css_computed_style *tmp_style = NULL;
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    rule_sub2->supports_condition =
        ui_mock_strdup("((display: flex) and"); /* missing end term */
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_append_rule(tmp_sheet, rule_sub2);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup = ui_css_resolve_style(tmp_sheet, node, &tmp_style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                  rc_cleanup == UI_ERROR_PARSE_FAILED);
    }
    if (tmp_style) {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(tmp_style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      tmp_style = NULL;
    }
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_destroy(tmp_sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
  }
  {
    struct ui_css_rule *rule_sub3;
    struct ui_css_stylesheet *tmp_sheet = NULL;
    struct ui_css_computed_style *tmp_style = NULL;
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub3);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    rule_sub3->supports_condition =
        ui_mock_strdup("((display: flex) or"); /* missing end term */
    {
      ui_error_t rc_cleanup =
          ui_css_stylesheet_append_rule(tmp_sheet, rule_sub3);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    {
      ui_error_t rc_cleanup = ui_css_resolve_style(tmp_sheet, node, &tmp_style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                  rc_cleanup == UI_ERROR_PARSE_FAILED);
    }
    if (tmp_style) {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(tmp_style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      tmp_style = NULL;
    }
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_destroy(tmp_sheet);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
  }

  {
    /* Test evaluating condition parenthesis errors */
    struct ui_css_rule *rule_sub4;
    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub4);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    rule_sub4->supports_condition =
        ui_mock_strdup("((display: flex"); /* missing ) */
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule_sub4);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    if (ui_css_resolve_style(sheet, node, &style) == UI_ERROR_NONE) {
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }

  {
    /* Test evaluating condition parenthesis errors */
    struct ui_css_rule *rule_sub5;
    {
      ui_error_t rc_cleanup =
          ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub5);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    rule_sub5->supports_condition =
        ui_mock_strdup("((display: flex"); /* missing ) */
    {
      ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule_sub5);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    if (ui_css_resolve_style(sheet, node, &style) == UI_ERROR_NONE) {
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
    }
  }

  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_destroy(node);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  {
    {
      ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    ui_css_rule_append_selector_attr(rule, "href", UI_CSS_ATTR_OP_EQUALS,
                                     "link");

    {
      ui_error_t rc_cleanup =
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    /* Cover class_list_contains missing branches */
    ui_css_rule_append_selector_attr(rule, "class", UI_CSS_ATTR_OP_INCLUDES,
                                     "btn");

    {
      struct ui_css_computed_style *test_style = NULL;
      struct ui_css_stylesheet *sheet_sub6;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&sheet_sub6);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet_sub6, rule);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        ui_error_t rc_cleanup =
            ui_dom_node_set_attribute(node, "class", "btn\tother");
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_resolve_style(sheet_sub6, node, &test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        ui_error_t rc_cleanup =
            ui_dom_node_set_attribute(node, "class", "btn\rother");
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_resolve_style(sheet_sub6, node, &test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        ui_error_t rc_cleanup =
            ui_dom_node_set_attribute(node, "class", "btn\nother");
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_resolve_style(sheet_sub6, node, &test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "class", "btn");
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_resolve_style(sheet_sub6, node, &test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(test_style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      /* Cover strings */
      {
        ui_error_t rc_cleanup =
            ui_dom_node_set_attribute(node, "data-test", "val");
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      ui_css_rule_append_selector_attr(rule, "data-test", UI_CSS_ATTR_OP_PREFIX,
                                       "value");
      ui_css_rule_append_selector_attr(rule, "data-test", UI_CSS_ATTR_OP_SUFFIX,
                                       "value");

      {
        struct ui_css_computed_style *style_sub7;
        {
          ui_error_t rc_cleanup =
              ui_css_resolve_style(sheet_sub6, node, &style_sub7);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }

        {
          /* Test evaluating condition parenthesis errors */
          struct ui_css_rule *rule_sub8;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub8);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub8->supports_condition =
              ui_mock_strdup("((display: flex"); /* missing ) */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub8);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }

        {
          /* Test evaluating condition parenthesis errors */
          struct ui_css_rule *rule_sub9;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub9);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub9->supports_condition =
              ui_mock_strdup("((display: flex"); /* missing ) */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub9);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }

        {
          struct ui_css_rule *rule_sub10;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub10);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub10->supports_condition =
              ui_mock_strdup("((display: flex) and"); /* missing end term */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub10);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }

        {
          struct ui_css_rule *rule_sub11;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub11);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub11->supports_condition =
              ui_mock_strdup("((display: flex) or"); /* missing end term */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub11);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }
        {
          struct ui_css_rule *rule_sub12;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub12);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub12->supports_condition =
              ui_mock_strdup("(not (display: flex)"); /* missing inner end */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub12);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }
        {
          struct ui_css_rule *rule_sub13;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub13);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub13->supports_condition =
              ui_mock_strdup("((display: flex) or )"); /* trailing paren */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub13);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }

        {
          /* Test evaluating condition parenthesis errors */
          struct ui_css_rule *rule_sub14;

          struct ui_css_stylesheet *tmp_sheet = NULL;
          struct ui_css_computed_style *tmp_style = NULL;
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub14);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub14->supports_condition =
              ui_mock_strdup("((display: flex"); /* missing ) */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(tmp_sheet, rule_sub14);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            ui_error_t rc_cleanup =
                ui_css_resolve_style(tmp_sheet, node, &tmp_style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_PARSE_FAILED);
          }
          if (tmp_style) {
            ui_error_t rc_cleanup = ui_css_computed_style_destroy(tmp_style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            tmp_style = NULL;
          }

          {
            ui_error_t rc_cleanup = ui_css_stylesheet_destroy(tmp_sheet);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
        }
        {
          struct ui_css_rule *rule_sub15;
          struct ui_css_stylesheet *tmp_sheet = NULL;
          struct ui_css_computed_style *tmp_style = NULL;
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub15);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub15->supports_condition =
              ui_mock_strdup("((display: flex) and"); /* missing end term */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(tmp_sheet, rule_sub15);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            ui_error_t rc_cleanup =
                ui_css_resolve_style(tmp_sheet, node, &tmp_style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_PARSE_FAILED);
          }
          if (tmp_style) {
            ui_error_t rc_cleanup = ui_css_computed_style_destroy(tmp_style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            tmp_style = NULL;
          }
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_destroy(tmp_sheet);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
        }
        {
          struct ui_css_rule *rule_sub16;
          struct ui_css_stylesheet *tmp_sheet = NULL;
          struct ui_css_computed_style *tmp_style = NULL;
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub16);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub16->supports_condition =
              ui_mock_strdup("((display: flex) or"); /* missing end term */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(tmp_sheet, rule_sub16);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          {
            ui_error_t rc_cleanup =
                ui_css_resolve_style(tmp_sheet, node, &tmp_style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE ||
                        rc_cleanup == UI_ERROR_PARSE_FAILED);
          }
          if (tmp_style) {
            ui_error_t rc_cleanup = ui_css_computed_style_destroy(tmp_style);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            tmp_style = NULL;
          }
          {
            ui_error_t rc_cleanup = ui_css_stylesheet_destroy(tmp_sheet);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
        }

        {
          /* Test evaluating condition parenthesis errors */
          struct ui_css_rule *rule_sub17;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub17);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub17->supports_condition =
              ui_mock_strdup("((display: flex"); /* missing ) */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub17);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }

        {
          /* Test evaluating condition parenthesis errors */
          struct ui_css_rule *rule_sub18;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub18);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          rule_sub18->supports_condition =
              ui_mock_strdup("((display: flex"); /* missing ) */
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet_sub6, rule_sub18);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }

          if (ui_css_resolve_style(sheet_sub6, node, &style_sub7) ==
              UI_ERROR_NONE) {
            {
              ui_error_t rc_cleanup = ui_css_computed_style_destroy(style_sub7);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
          }
        }

        {
          ui_error_t rc_cleanup = ui_css_stylesheet_destroy(sheet_sub6);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_dom_node_destroy(node);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
      }
    }
  }

  return test_cssom_part3b_declarations();
}
