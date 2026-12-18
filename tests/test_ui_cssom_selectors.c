/**
 * @file test_ui_cssom_selectors.c
 * @brief CSSOM stylesheet, namespace, layer, and selector builder tests.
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

int test_cssom_part1_selectors(void) {
  struct ui_css_stylesheet *sheet = NULL;
  struct ui_css_rule *rule = NULL, *rule2 = NULL, *rule3 = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  int order = 0;
  /* Basic Create / Destroy / Errors */
  TEST_ASSERT(ui_css_stylesheet_create(NULL) == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_css_stylesheet_create(&sheet);
  TEST_ASSERT(rc == UI_ERROR_NONE);
  {
    ui_error_t rc_cleanup = ui_css_stylesheet_destroy(NULL);
    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
  }

  /* Namespaces */
  TEST_ASSERT(ui_css_stylesheet_register_namespace(NULL, "a", "b") ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_stylesheet_register_namespace(sheet, "a", NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_stylesheet_register_namespace(NULL, NULL, NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  rc = ui_css_stylesheet_register_namespace(sheet, "svg",
                                            "http://www.w3.org/2000/svg");
  TEST_ASSERT(rc == UI_ERROR_NONE);
  rc = ui_css_stylesheet_register_namespace(sheet, NULL, "http://default");
  TEST_ASSERT(rc == UI_ERROR_NONE);
  rc = ui_css_stylesheet_register_namespace(sheet, "math", "http://math");
  TEST_ASSERT(rc == UI_ERROR_NONE);

  /* Layers */
  TEST_ASSERT(ui_css_stylesheet_register_layer(NULL, "base", &order) ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_stylesheet_register_layer(sheet, "base", NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_stylesheet_register_layer(NULL, NULL, NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  rc = ui_css_stylesheet_register_layer(sheet, NULL, &order); /* Unlayered */
  TEST_ASSERT(rc == UI_ERROR_NONE && order == 0x7FFFFFFF);
  rc = ui_css_stylesheet_register_layer(sheet, "base", &order);
  TEST_ASSERT(rc == UI_ERROR_NONE && order == 0);
  rc = ui_css_stylesheet_register_layer(sheet, "theme", &order);
  TEST_ASSERT(rc == UI_ERROR_NONE && order == 1);
  rc = ui_css_stylesheet_register_layer(sheet, "base", &order); /* existing */
  TEST_ASSERT(rc == UI_ERROR_NONE && order == 0);

  /* Rules */
  TEST_ASSERT(ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_rule_destroy(NULL) == UI_ERROR_NONE);

  /* STYLE rule */
  rc = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
  TEST_ASSERT(rc == UI_ERROR_NONE);
  TEST_ASSERT(ui_css_stylesheet_append_rule(NULL, rule) ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_stylesheet_append_rule(sheet, NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  TEST_ASSERT(ui_css_stylesheet_append_rule(NULL, NULL) ==
              UI_ERROR_INVALID_ARGUMENT);
  rc = ui_css_stylesheet_append_rule(sheet, rule);
  TEST_ASSERT(rc == UI_ERROR_NONE);

  /* Append second rule */
  rc = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule2);
  TEST_ASSERT(rc == UI_ERROR_NONE);
  rc = ui_css_stylesheet_append_rule(sheet, rule2);
  TEST_ASSERT(rc == UI_ERROR_NONE);

  /* LAYER rule */
  rc = ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &rule3);
  TEST_ASSERT(rc == UI_ERROR_NONE);
  rule3->layer_name = my_strdup("theme");
  rc = ui_css_stylesheet_append_rule(sheet, rule3);
  TEST_ASSERT(rc == UI_ERROR_NONE);

  /* Anonymous layer */
  {
    struct ui_css_rule *anon_layer = NULL;
    rc = ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &anon_layer);
    rc = ui_css_stylesheet_append_rule(sheet, anon_layer);

    {
      struct ui_css_rule *nested_anon_layer = NULL;
      {
        ui_error_t rc_cleanup =
            ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &nested_anon_layer);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      ui_css_rule_append_selector(nested_anon_layer, UI_CSS_SELECTOR_TYPE_TAG,
                                  "div");
      {
        ui_error_t rc_cleanup = ui_css_rule_append_declaration(
            nested_anon_layer, "color", "green", 0);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      {
        ui_error_t rc_cleanup =
            ui_css_rule_append_declaration(nested_anon_layer, "margin", "0", 0);
        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
      }
      anon_layer->nested_rules = nested_anon_layer;

      /* Nested rule inside LAYER */
      {
        struct ui_css_rule *nested_layer;
        {
          ui_error_t rc_cleanup =
              ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &nested_layer);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup = ui_css_rule_append_selector(
              nested_layer, UI_CSS_SELECTOR_TYPE_TAG, "div");
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        {
          ui_error_t rc_cleanup =
              ui_css_rule_append_declaration(nested_layer, "color", "red", 0);
          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
        }
        rule3->nested_rules = nested_layer;

        /* MEDIA rule */
        {
          struct ui_css_rule *media_rule;
          {
            ui_error_t rc_cleanup =
                ui_css_rule_create(UI_CSS_RULE_TYPE_MEDIA, &media_rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          media_rule->media_condition =
              my_strdup("screen and (min-width: 900px)");
          {
            ui_error_t rc_cleanup =
                ui_css_stylesheet_append_rule(sheet, media_rule);
            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
          }
          {
            struct ui_css_rule *nested_media;
            {
              ui_error_t rc_cleanup =
                  ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &nested_media);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
            {
              ui_error_t rc_cleanup = ui_css_rule_append_selector(
                  nested_media, UI_CSS_SELECTOR_TYPE_TAG, "div");
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
            {
              ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                  nested_media, "margin", "10px", 0);
              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
            }
            media_rule->nested_rules = nested_media;

            /* SUPPORTS rule */
            {
              struct ui_css_rule *supp_rule;
              {
                ui_error_t rc_cleanup =
                    ui_css_rule_create(UI_CSS_RULE_TYPE_SUPPORTS, &supp_rule);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              supp_rule->supports_condition = my_strdup("display: flex");
              {
                ui_error_t rc_cleanup =
                    ui_css_stylesheet_append_rule(sheet, supp_rule);
                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
              }
              {
                struct ui_css_rule *nested_supp;
                {
                  ui_error_t rc_cleanup =
                      ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &nested_supp);
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }
                {
                  ui_error_t rc_cleanup = ui_css_rule_append_selector(
                      nested_supp, UI_CSS_SELECTOR_TYPE_TAG, "div");
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }
                {
                  ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                      nested_supp, "display", "flex", 0);
                  TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                }
                supp_rule->nested_rules = nested_supp;

                /* CONTAINER rule */
                {
                  struct ui_css_rule *cont_rule;
                  {
                    ui_error_t rc_cleanup = ui_css_rule_create(
                        UI_CSS_RULE_TYPE_CONTAINER, &cont_rule);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  cont_rule->container_condition =
                      my_strdup("(min-width: 500px)");
                  {
                    ui_error_t rc_cleanup =
                        ui_css_stylesheet_append_rule(sheet, cont_rule);
                    TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                  }
                  {
                    struct ui_css_rule *nested_cont;
                    {
                      ui_error_t rc_cleanup = ui_css_rule_create(
                          UI_CSS_RULE_TYPE_STYLE, &nested_cont);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_selector(
                          nested_cont, UI_CSS_SELECTOR_TYPE_TAG, "div");
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    {
                      ui_error_t rc_cleanup = ui_css_rule_append_declaration(
                          nested_cont, "width", "100%", 0);
                      TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                    }
                    cont_rule->nested_rules = nested_cont;

                    /* SCOPE rule */
                    {
                      struct ui_css_rule *scope_rule;
                      {
                        ui_error_t rc_cleanup = ui_css_rule_create(
                            UI_CSS_RULE_TYPE_SCOPE, &scope_rule);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      scope_rule->scope_start = create_mock_selector(
                          UI_CSS_SELECTOR_TYPE_CLASS, ".card");
                      scope_rule->scope_end = create_mock_selector(
                          UI_CSS_SELECTOR_TYPE_CLASS, ".hole");
                      {
                        ui_error_t rc_cleanup =
                            ui_css_stylesheet_append_rule(sheet, scope_rule);
                        TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                      }
                      {
                        struct ui_css_rule *nested_scope;
                        {
                          ui_error_t rc_cleanup = ui_css_rule_create(
                              UI_CSS_RULE_TYPE_STYLE, &nested_scope);
                          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                        }
                        {
                          ui_error_t rc_cleanup = ui_css_rule_append_selector(
                              nested_scope, UI_CSS_SELECTOR_TYPE_TAG, "div");
                          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                        }
                        {
                          ui_error_t rc_cleanup =
                              ui_css_rule_append_declaration(
                                  nested_scope, "background", "blue", 0);
                          TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                        }
                        scope_rule->nested_rules = nested_scope;

                        /* PROPERTY rule */
                        {
                          struct ui_css_rule *prop_rule;
                          {
                            ui_error_t rc_cleanup = ui_css_rule_create(
                                UI_CSS_RULE_TYPE_PROPERTY, &prop_rule);
                            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                          }
                          prop_rule->property_name = my_strdup("--my-var");
                          prop_rule->property_syntax = my_strdup("<color>");
                          prop_rule->property_initial_value = my_strdup("red");
                          {
                            ui_error_t rc_cleanup =
                                ui_css_stylesheet_append_rule(sheet, prop_rule);
                            TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                          }

                          {
                            struct ui_css_rule *prop_rule2;
                            {
                              ui_error_t rc_cleanup = ui_css_rule_create(
                                  UI_CSS_RULE_TYPE_PROPERTY, &prop_rule2);
                              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                            }
                            prop_rule2->property_name = my_strdup("--my-var2");
                            prop_rule2->property_syntax = my_strdup("<color>");
                            prop_rule2->property_initial_value =
                                my_strdup("red");
                            {
                              ui_error_t rc_cleanup =
                                  ui_css_rule_append_declaration(
                                      prop_rule2, "color", "blue", 0);
                              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                            }
                            {
                              ui_error_t rc_cleanup =
                                  ui_css_rule_append_declaration(
                                      prop_rule2, "margin", "0", 0);
                              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                            }
                            {
                              ui_error_t rc_cleanup =
                                  ui_css_rule_destroy(prop_rule2);
                              TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                            }

                            {
                              struct ui_css_rule *unknown_rule;
                              {
                                ui_error_t rc_cleanup = ui_css_rule_create(
                                    (enum ui_css_rule_type)999, &unknown_rule);
                                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                              }
                              {
                                ui_error_t rc_cleanup =
                                    ui_css_rule_destroy(unknown_rule);
                                TEST_ASSERT(rc_cleanup == UI_ERROR_NONE);
                              }

                              /* Selectors */
                              TEST_ASSERT(
                                  ui_css_rule_append_selector(
                                      NULL, UI_CSS_SELECTOR_TYPE_TAG, "div") ==
                                  UI_ERROR_INVALID_ARGUMENT);
                              TEST_ASSERT(
                                  ui_css_rule_append_selector(
                                      rule, UI_CSS_SELECTOR_TYPE_TAG, NULL) ==
                                  UI_ERROR_INVALID_ARGUMENT);

                              rc = ui_css_rule_append_selector(
                                  rule, UI_CSS_SELECTOR_TYPE_UNIVERSAL, NULL);
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector(
                                  rule, UI_CSS_SELECTOR_TYPE_TAG, "div");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector(
                                  rule, UI_CSS_SELECTOR_TYPE_CLASS, "btn");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector(
                                  rule, UI_CSS_SELECTOR_TYPE_ID, "main");
                              TEST_ASSERT(rc == UI_ERROR_NONE);

                              /* Attribute Selectors */
                              TEST_ASSERT(ui_css_rule_append_selector_attr(
                                              NULL, "type",
                                              UI_CSS_ATTR_OP_EQUALS, "text") ==
                                          UI_ERROR_INVALID_ARGUMENT);
                              TEST_ASSERT(ui_css_rule_append_selector_attr(
                                              rule, NULL, UI_CSS_ATTR_OP_EQUALS,
                                              "text") ==
                                          UI_ERROR_INVALID_ARGUMENT);
                              TEST_ASSERT(ui_css_rule_append_selector_attr(
                                              NULL, NULL, UI_CSS_ATTR_OP_EQUALS,
                                              "text") ==
                                          UI_ERROR_INVALID_ARGUMENT);

                              rc = ui_css_rule_append_selector_attr(
                                  rule, "data-val", UI_CSS_ATTR_OP_NONE, NULL);
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "data-val2", UI_CSS_ATTR_OP_NONE,
                                  "val");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "type", UI_CSS_ATTR_OP_EQUALS, "text");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "class", UI_CSS_ATTR_OP_INCLUDES,
                                  "active");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "lang", UI_CSS_ATTR_OP_DASH, "en");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "href", UI_CSS_ATTR_OP_PREFIX, "https");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "href", UI_CSS_ATTR_OP_SUFFIX, ".pdf");
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_selector_attr(
                                  rule, "title", UI_CSS_ATTR_OP_SUBSTRING,
                                  "hello");
                              TEST_ASSERT(rc == UI_ERROR_NONE);

                              /* Declarations */
                              TEST_ASSERT(ui_css_rule_append_declaration(
                                              NULL, "color", "red", 0) ==
                                          UI_ERROR_INVALID_ARGUMENT);
                              TEST_ASSERT(ui_css_rule_append_declaration(
                                              rule, NULL, "red", 0) ==
                                          UI_ERROR_INVALID_ARGUMENT);
                              TEST_ASSERT(ui_css_rule_append_declaration(
                                              rule, "color", NULL, 0) ==
                                          UI_ERROR_INVALID_ARGUMENT);
                              TEST_ASSERT(ui_css_rule_append_declaration(
                                              NULL, NULL, NULL, 0) ==
                                          UI_ERROR_INVALID_ARGUMENT);

                              rc = ui_css_rule_append_declaration(rule, "color",
                                                                  "red", 0);
                              TEST_ASSERT(rc == UI_ERROR_NONE);
                              rc = ui_css_rule_append_declaration(
                                  rule, "display", "block", 1); /* important */
                              TEST_ASSERT(rc == UI_ERROR_NONE);

                              return test_cssom_part1b_selectors(sheet);
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
}
