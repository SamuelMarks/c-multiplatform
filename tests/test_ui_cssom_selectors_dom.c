/**
 * @file test_ui_cssom_selectors_dom.c
 * @brief CSSOM DOM element, pseudo-class, and variable resolution tests.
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

int test_cssom_part1b_selectors(struct ui_css_stylesheet *sheet) {
  struct ui_dom_node *node = NULL, *child = NULL, *grandchild = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_css_computed_style *style = NULL;
  struct ui_css_variable_store *store = NULL;
  const char *val = NULL;
  /* DOM Node resolution */
  {
    ui_error_t rc_cleanup = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_tag_name(node, "div");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "id", "main");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(node, "class", "btn active card");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "data-val", "yes");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "type", "text");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "lang", "en-US");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(node, "href", "https://example.pdf");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }
  {
    ui_error_t rc_cleanup =
        ui_dom_node_set_attribute(node, "title", "say hello there");
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* Add pseudo class rules */
  {
    const char *pseudos[] = {
        "first-child", "last-child",    "empty",         "hover",
        "active",      "focus",         "focus-visible", "focus-within",
        "target",      "target-within", "checked",       "disabled",
        "enabled",     "required",      "optional",      "read-only",
        "read-write",  "indeterminate", "default",       "invalid",
        "valid",       "unknown-pseudo"};
    size_t i;
    for (i = 0; i < sizeof(pseudos) / sizeof(pseudos[0]); i++) {
      struct ui_css_rule *pr;
      {
        ui_error_t rc_cleanup = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &pr);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      ui_css_rule_append_selector(pr, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS,
                                  pseudos[i]);
      {
        ui_error_t rc_cleanup =
            ui_css_rule_append_declaration(pr, pseudos[i], "true", 0);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, pr);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
    }

    /* Structural/State pseudo matches */
    node->state_flags |=
        UI_DOM_NODE_STATE_HOVER | UI_DOM_NODE_STATE_ACTIVE |
        UI_DOM_NODE_STATE_FOCUS | UI_DOM_NODE_STATE_FOCUS_VISIBLE |
        UI_DOM_NODE_STATE_FOCUS_WITHIN | UI_DOM_NODE_STATE_TARGET |
        UI_DOM_NODE_STATE_TARGET_WITHIN;
    {
      ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "checked", "");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "disabled", "");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "required", "");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "readonly", "");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_dom_node_set_attribute(node, "indeterminate", "");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_set_attribute(node, "default", "");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup =
          ui_dom_node_set_attribute(node, "aria-invalid", "true");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    TEST_ASSERT(ui_css_resolve_style(NULL, node, &style) ==
                UI_ERROR_INVALID_ARGUMENT);
    TEST_ASSERT(ui_css_resolve_style(sheet, NULL, &style) ==
                UI_ERROR_INVALID_ARGUMENT);
    TEST_ASSERT(ui_css_resolve_style(sheet, node, NULL) ==
                UI_ERROR_INVALID_ARGUMENT);

    rc = ui_css_resolve_style(sheet, node, &style);
    TEST_ASSERT(rc == UI_ERROR_NONE);

    /* Validate some properties */
    TEST_ASSERT(ui_css_computed_style_get_property(NULL, "color", &val) ==
                UI_ERROR_INVALID_ARGUMENT);
    TEST_ASSERT(ui_css_computed_style_get_property(style, NULL, &val) ==
                UI_ERROR_INVALID_ARGUMENT);
    TEST_ASSERT(ui_css_computed_style_get_property(style, "color", NULL) ==
                UI_ERROR_INVALID_ARGUMENT);
    TEST_ASSERT(ui_css_computed_style_get_property(NULL, NULL, NULL) ==
                UI_ERROR_INVALID_ARGUMENT);

    rc = ui_css_computed_style_get_property(style, "color", &val);
    TEST_ASSERT(rc == UI_ERROR_NONE && strcmp(val, "red") == 0);

    rc = ui_css_computed_style_get_property(style, "first-child", &val);
    TEST_ASSERT(rc == UI_ERROR_NONE && strcmp(val, "true") == 0);

    rc = ui_css_computed_style_get_property(style, "checked", &val);
    TEST_ASSERT(rc == UI_ERROR_NONE && strcmp(val, "true") == 0);

    {
      ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    /* Children and ancestry logic */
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
      ui_error_t rc_cleanup =
          ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &grandchild);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_set_tag_name(grandchild, "p");
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }
    {
      ui_error_t rc_cleanup = ui_dom_node_append_child(child, grandchild);
      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
    }

    /* Add :has and :is, :where, :not */
    {
      struct ui_css_rule *func_rule;
      struct ui_css_selector *is_sel;
      struct ui_css_selector *nested1;
      struct ui_css_rule *has_rule;
      struct ui_css_selector *has_sel;
      struct ui_css_selector *nested2;
      char *resolved;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &func_rule);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      is_sel = calloc(1, sizeof(*is_sel));
      is_sel->type = UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS;
      is_sel->value = my_strdup("is");
      nested1 = calloc(1, sizeof(*nested1));
      nested1->type = UI_CSS_SELECTOR_TYPE_TAG;
      nested1->value = my_strdup("div");
      is_sel->nested_selector = nested1;
      func_rule->selectors = is_sel;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_append_declaration(func_rule, "is-matched", "yes", 0);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, func_rule);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &has_rule);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      has_sel = calloc(1, sizeof(*has_sel));
      has_sel->type = UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS;
      has_sel->value = my_strdup("has");
      nested2 = calloc(1, sizeof(*nested2));
      nested2->type = UI_CSS_SELECTOR_TYPE_TAG;
      nested2->value = my_strdup("p");
      has_sel->nested_selector = nested2;
      has_rule->selectors = has_sel;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_append_declaration(has_rule, "has-matched", "yes", 0);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, has_rule);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      rc = ui_css_resolve_style(sheet, node, &style);
      TEST_ASSERT(rc == UI_ERROR_NONE);
      rc = ui_css_computed_style_get_property(style, "is-matched", &val);
      TEST_ASSERT(rc == UI_ERROR_NONE);
      rc = ui_css_computed_style_get_property(style, "has-matched", &val);
      TEST_ASSERT(rc == UI_ERROR_NONE);
      {
        ui_error_t rc_cleanup = ui_css_computed_style_destroy(style);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      /* CSS Variables */
      TEST_ASSERT(ui_css_variable_store_create(NULL) ==
                  UI_ERROR_INVALID_ARGUMENT);
      {
        ui_error_t rc_cleanup = ui_css_variable_store_destroy(NULL);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rc = ui_css_variable_store_create(&store);
      TEST_ASSERT(rc == UI_ERROR_NONE);

      TEST_ASSERT(ui_css_variable_store_set(NULL, "a", "b") ==
                  UI_ERROR_INVALID_ARGUMENT);
      TEST_ASSERT(ui_css_variable_store_set(store, NULL, "b") ==
                  UI_ERROR_INVALID_ARGUMENT);
      TEST_ASSERT(ui_css_variable_store_set(store, "a", NULL) ==
                  UI_ERROR_INVALID_ARGUMENT);
      TEST_ASSERT(ui_css_variable_store_set(NULL, NULL, NULL) ==
                  UI_ERROR_INVALID_ARGUMENT);

      rc = ui_css_variable_store_set(store, "--bg", "blue");
      TEST_ASSERT(rc == UI_ERROR_NONE);
      rc = ui_css_variable_store_set(store, "--bg", "green"); /* overwrite */
      TEST_ASSERT(rc == UI_ERROR_NONE);

      TEST_ASSERT(ui_css_resolve_variables(NULL, "var(--bg)", &resolved) ==
                  UI_ERROR_INVALID_ARGUMENT);
      TEST_ASSERT(ui_css_resolve_variables(store, NULL, &resolved) ==
                  UI_ERROR_INVALID_ARGUMENT);
      TEST_ASSERT(ui_css_resolve_variables(store, "var(--bg)", NULL) ==
                  UI_ERROR_INVALID_ARGUMENT);
      TEST_ASSERT(ui_css_resolve_variables(NULL, NULL, &resolved) ==
                  UI_ERROR_INVALID_ARGUMENT);

      rc = ui_css_resolve_variables(store, "var(--bg)", &resolved);
      TEST_ASSERT(rc == UI_ERROR_NONE && strcmp(resolved, "green") == 0);
      free(resolved);

      /* Fallback test */
      rc =
          ui_css_resolve_variables(store, "var(--unknown, default)", &resolved);
      TEST_ASSERT(rc == UI_ERROR_NONE);
      free(resolved);

      {
        ui_error_t rc_cleanup = ui_css_variable_store_destroy(store);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
    }

    {
      /* Test evaluating condition parenthesis
       * errors */
      struct ui_css_rule *rule_sub1;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub1);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub1->supports_condition =
          ui_mock_strdup("((display: flex"); /* missing ) */
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule_sub1);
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
      /* Test evaluating condition parenthesis
       * errors */
      struct ui_css_rule *rule_sub2;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub2);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub2->supports_condition =
          ui_mock_strdup("((display: flex"); /* missing ) */
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule_sub2);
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
      struct ui_css_rule *rule_sub3;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub3);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub3->supports_condition =
          ui_mock_strdup("((display: flex) and"); /* missing end
                                                     term */
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule_sub3);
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
      struct ui_css_rule *rule_sub4;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub4);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub4->supports_condition =
          ui_mock_strdup("((display: flex) or"); /* missing end
                                                    term */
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
      struct ui_css_rule *rule_sub5;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub5);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub5->supports_condition =
          ui_mock_strdup("(not (display: flex)"); /* missing inner
                                                     end */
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
      struct ui_css_rule *rule_sub6;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub6);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub6->supports_condition =
          ui_mock_strdup("((display: flex) or )"); /* trailing
                                                      paren */
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_append_rule(sheet, rule_sub6);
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
      /* Test evaluating condition parenthesis
       * errors */
      struct ui_css_rule *rule_sub7;

      struct ui_css_stylesheet *tmp_sheet = NULL;
      struct ui_css_computed_style *tmp_style = NULL;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }

      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub7);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub7->supports_condition =
          ui_mock_strdup("((display: flex"); /* missing ) */
      {
        ui_error_t rc_cleanup =
            ui_css_stylesheet_append_rule(tmp_sheet, rule_sub7);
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
      struct ui_css_rule *rule_sub8;
      struct ui_css_stylesheet *tmp_sheet = NULL;
      struct ui_css_computed_style *tmp_style = NULL;
      {
        ui_error_t rc_cleanup = ui_css_stylesheet_create(&tmp_sheet);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &rule_sub8);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      rule_sub8->supports_condition =
          ui_mock_strdup("((display: flex) and"); /* missing end
                                                     term */
      {
        ui_error_t rc_cleanup =
            ui_css_stylesheet_append_rule(tmp_sheet, rule_sub8);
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
    return 0;
  }
}
