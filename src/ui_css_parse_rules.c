/**
 * @file ui_css_parse_rules.c
 * @brief CSS stylesheet, at-rules, and style rule AST parser implementation.
 */
/* clang-format off */
#include "ui_css_parser_internal.h"
/* clang-format on */

/**
 * @brief Parses a sequence of CSS rules (top-level or nested inside `{ ... }`).
 *
 * @param tz Active tokenizer state.
 * @param inout_token Current lookahead token (updated on exit).
 * @param sheet Owning stylesheet (for layer and namespace registration).
 * @param out_rules Output linked list of parsed rules.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t parse_rule_list(struct ui_css_tokenizer *tz,
                                  struct ui_css_token *inout_token,
                                  struct ui_css_stylesheet *sheet,
                                  struct ui_css_rule **out_rules) {
  struct ui_css_token token = *inout_token;
  struct ui_css_rule *rule_head = NULL;
  struct ui_css_rule *rule_tail = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  while (token.type != TOKEN_EOF && token.type != TOKEN_RBRACE) {
    struct ui_css_rule *current_rule = NULL;
    char *layer_name = NULL;
    struct ui_css_rule *layer_rule = NULL;
    int order = 0;
    char *at_name = NULL;

    if (token.type == TOKEN_ERROR) {
      parse_css_lexer_next_tok(tz, &token);
      continue;
    }

    if (token.type == TOKEN_AT_KEYWORD) {
      at_name = NULL;
      rc = ui_css_lexer_dup_token_str(&token, &at_name);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }

      if (strcmp(at_name, "@layer") == 0) {
        C_MULTIPLATFORM_FREE(at_name);
        parse_css_lexer_next_tok(tz, &token);

        if (token.type == TOKEN_IDENT) {
          layer_name = NULL;
          rc = ui_css_lexer_dup_token_str(&token, &layer_name);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          parse_css_lexer_next_tok(tz, &token);

          if (token.type == TOKEN_COMMA || token.type == TOKEN_SEMICOLON) {
            rc = ui_css_stylesheet_register_layer(sheet, layer_name, &order);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(layer_name);
              goto cleanup;
            }
            C_MULTIPLATFORM_FREE(layer_name);
            while (token.type == TOKEN_COMMA) {
              parse_css_lexer_next_tok(tz, &token);
              if (token.type == TOKEN_IDENT) {
                layer_name = NULL;
                rc = ui_css_lexer_dup_token_str(&token, &layer_name);
                if (rc != UI_ERROR_NONE) {
                  goto cleanup;
                }
                rc =
                    ui_css_stylesheet_register_layer(sheet, layer_name, &order);
                if (rc != UI_ERROR_NONE) {
                  C_MULTIPLATFORM_FREE(layer_name);
                  goto cleanup;
                }
                C_MULTIPLATFORM_FREE(layer_name);
                parse_css_lexer_next_tok(tz, &token);
              }
            }
            if (token.type == TOKEN_SEMICOLON) {
              parse_css_lexer_next_tok(tz, &token);
            }
            continue;
          }
        }

        rc = ui_css_rule_create(UI_CSS_RULE_TYPE_LAYER, &layer_rule);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(layer_name);
          goto cleanup;
        }

        layer_rule->layer_name = layer_name;
        if (layer_name) {
          rc = ui_css_stylesheet_register_layer(sheet, layer_name, &order);
          if (rc != UI_ERROR_NONE) {
            ui_css_rule_destroy(layer_rule);
            goto cleanup;
          }
        }

        if (token.type == TOKEN_LBRACE) {
          parse_css_lexer_next_tok(tz, &token);
          rc = parse_rule_list(tz, &token, sheet, &layer_rule->nested_rules);
          if (rc != UI_ERROR_NONE) {
            ui_css_rule_destroy(layer_rule);
            goto cleanup;
          }
          if (token.type == TOKEN_RBRACE) {
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        if (!rule_head) {
          rule_head = layer_rule;
        } else {
          rule_tail->next = layer_rule;
        }
        rule_tail = layer_rule;
        continue;
      } else if (strcmp(at_name, "@scope") == 0) {
        struct ui_css_rule *scope_rule = NULL;
        struct ui_css_selector *scope_start = NULL;
        struct ui_css_selector *scope_end = NULL;

        C_MULTIPLATFORM_FREE(at_name);
        parse_css_lexer_next_tok(tz, &token);

        if (token.type == TOKEN_LPAREN) {
          rc = ui_css_parser_parse_selectors(tz, &token, &scope_start);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          parse_css_lexer_next_tok(tz, &token);
        }

        if (token.type == TOKEN_IDENT && strncmp(token.start, "to", 2) == 0 &&
            token.length == 2) {
          parse_css_lexer_next_tok(tz, &token);
          if (token.type == TOKEN_LPAREN) {
            rc = ui_css_parser_parse_selectors(tz, &token, &scope_end);
            if (rc != UI_ERROR_NONE) {
              ui_css_selector_destroy(scope_start);
              goto cleanup;
            }
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        while (token.type != TOKEN_LBRACE && token.type != TOKEN_EOF) {
          parse_css_lexer_next_tok(tz, &token);
        }

        rc = ui_css_rule_create(UI_CSS_RULE_TYPE_SCOPE, &scope_rule);
        if (rc != UI_ERROR_NONE) {
          ui_css_selector_destroy(scope_start);
          ui_css_selector_destroy(scope_end);
          goto cleanup;
        }
        scope_rule->scope_start = scope_start;
        scope_rule->scope_end = scope_end;

        if (token.type == TOKEN_LBRACE) {
          parse_css_lexer_next_tok(tz, &token);
          rc = parse_rule_list(tz, &token, sheet, &scope_rule->nested_rules);
          if (rc != UI_ERROR_NONE) {
            ui_css_rule_destroy(scope_rule);
            goto cleanup;
          }
          if (token.type == TOKEN_RBRACE) {
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        if (!rule_head) {
          rule_head = scope_rule;
        } else {
          rule_tail->next = scope_rule;
        }
        rule_tail = scope_rule;
        continue;
      } else if (strcmp(at_name, "@property") == 0) {
        struct ui_css_rule *prop_rule = NULL;
        char *prop_name = NULL;

        C_MULTIPLATFORM_FREE(at_name);
        parse_css_lexer_next_tok(tz, &token);

        if (token.type != TOKEN_LBRACE) {
          const char *s_start = token.start;
          while (token.type != TOKEN_LBRACE && token.type != TOKEN_EOF) {
            parse_css_lexer_next_tok(tz, &token);
          }
          {
            prop_name = NULL;
            rc = ui_css_lexer_dup_range_trim(s_start, token.start, &prop_name);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
          }
        }

        rc = ui_css_rule_create(UI_CSS_RULE_TYPE_PROPERTY, &prop_rule);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(prop_name);
          goto cleanup;
        }
        prop_rule->property_name = prop_name;

        if (token.type == TOKEN_LBRACE) {
          parse_css_lexer_next_tok(tz, &token);
          while (token.type != TOKEN_RBRACE && token.type != TOKEN_EOF) {
            if (token.type == TOKEN_IDENT) {
              char *desc_name = NULL;
              rc = ui_css_lexer_dup_token_str(&token, &desc_name);
              if (rc != UI_ERROR_NONE) {
                ui_css_rule_destroy(prop_rule);
                goto cleanup;
              }

              parse_css_lexer_next_tok(tz, &token);
              if (token.type == TOKEN_COLON) {
                const char *v_start;
                char *desc_val;

                parse_css_lexer_next_tok(tz, &token);
                v_start = token.start;
                while (token.type != TOKEN_SEMICOLON &&
                       token.type != TOKEN_RBRACE) {
                  if (token.type == TOKEN_EOF) {
                    break;
                  }
                  parse_css_lexer_next_tok(tz, &token);
                }
                desc_val = NULL;
                rc = ui_css_lexer_dup_range_trim(v_start, token.start,
                                                 &desc_val);
                if (rc != UI_ERROR_NONE) {
                  C_MULTIPLATFORM_FREE(desc_name);
                  ui_css_rule_destroy(prop_rule);
                  goto cleanup;
                }

                if (strcmp(desc_name, "syntax") == 0) {
                  if (prop_rule->property_syntax) {
                    C_MULTIPLATFORM_FREE(prop_rule->property_syntax);
                  }
                  prop_rule->property_syntax = desc_val;
                } else if (strcmp(desc_name, "inherits") == 0) {
                  if (strcmp(desc_val, "true") == 0) {
                    prop_rule->property_inherits = 1;
                  } else {
                    prop_rule->property_inherits = 0;
                  }
                  C_MULTIPLATFORM_FREE(desc_val);
                } else if (strcmp(desc_name, "initial-value") == 0) {
                  if (prop_rule->property_initial_value) {
                    C_MULTIPLATFORM_FREE(prop_rule->property_initial_value);
                  }
                  prop_rule->property_initial_value = desc_val;
                } else {
                  C_MULTIPLATFORM_FREE(desc_val);
                }

                if (token.type == TOKEN_SEMICOLON) {
                  parse_css_lexer_next_tok(tz, &token);
                }
              } else {
                while (token.type != TOKEN_SEMICOLON &&
                       token.type != TOKEN_RBRACE) {
                  if (token.type == TOKEN_EOF) {
                    break;
                  }
                  parse_css_lexer_next_tok(tz, &token);
                }
                if (token.type == TOKEN_SEMICOLON) {
                  parse_css_lexer_next_tok(tz, &token);
                }
              }
              C_MULTIPLATFORM_FREE(desc_name);
            } else {
              while (token.type != TOKEN_SEMICOLON &&
                     token.type != TOKEN_RBRACE) {
                if (token.type == TOKEN_EOF) {
                  break;
                }
                parse_css_lexer_next_tok(tz, &token);
              }
              parse_css_lexer_next_tok(tz, &token);
            }
          }
          if (token.type == TOKEN_RBRACE) {
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        if (!rule_head) {
          rule_head = prop_rule;
        } else {
          rule_tail->next = prop_rule;
        }
        rule_tail = prop_rule;
        continue;
      } else if (strcmp(at_name, "@namespace") == 0) {
        char *prefix = NULL;
        char *uri = NULL;
        C_MULTIPLATFORM_FREE(at_name);
        parse_css_lexer_next_tok(tz, &token);

        if (token.type == TOKEN_IDENT && strncmp(token.start, "url", 3) != 0) {
          prefix = NULL;
          rc = ui_css_lexer_dup_token_str(&token, &prefix);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          parse_css_lexer_next_tok(tz, &token);
        }

        if (token.type == TOKEN_STRING || token.type == TOKEN_IDENT) {
          if (token.type == TOKEN_STRING && token.length >= 2) {
            uri = (char *)C_MULTIPLATFORM_MALLOC(token.length - 1);
            if (!uri) {
              if (prefix) {
                C_MULTIPLATFORM_FREE(prefix);
              }
              rc = UI_ERROR_OUT_OF_MEMORY;
              goto cleanup;
            }
            memcpy(uri, token.start + 1, token.length - 2);
            uri[token.length - 2] = '\0';
          } else if (token.type == TOKEN_IDENT &&
                     strncmp(token.start, "url", 3) == 0) {
            const char *s_start = token.start;
            while (token.type != TOKEN_SEMICOLON && token.type != TOKEN_EOF) {
              parse_css_lexer_next_tok(tz, &token);
            }
            {
              const char *p1 = NULL;
              const char *p2 = NULL;
              const char *p;
              for (p = s_start; p < token.start; p++) {
                if (*p == '(') {
                  if (!p1) {
                    p1 = p;
                  }
                }
                if (*p == ')') {
                  p2 = p;
                }
              }
              if (p1 && p2 && p2 > p1) {
                p1++;
                while (isspace((unsigned char)*p1) || *p1 == '"' ||
                       *p1 == '\'') {
                  p1++;
                }
                while (isspace((unsigned char)*(p2 - 1)) || *(p2 - 1) == '"' ||
                       *(p2 - 1) == '\'') {
                  p2--;
                }
                if (p2 > p1) {
                  uri = NULL;
                  rc = ui_css_lexer_dup_range_trim(p1, p2, &uri);
                  if (rc != UI_ERROR_NONE) {
                    C_MULTIPLATFORM_FREE(prefix);
                    goto cleanup;
                  }
                }
              }
            }
          } else {
            uri = NULL;
            rc = ui_css_lexer_dup_token_str(&token, &uri);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(prefix);
              goto cleanup;
            }
          }
          if (token.type != TOKEN_SEMICOLON && token.type != TOKEN_EOF) {
            while (token.type != TOKEN_SEMICOLON && token.type != TOKEN_EOF) {
              parse_css_lexer_next_tok(tz, &token);
            }
          }
        }

        if (token.type == TOKEN_SEMICOLON) {
          parse_css_lexer_next_tok(tz, &token);
        }

        if (uri) {
          if (!prefix) {
            rc = ui_css_stylesheet_register_namespace(sheet, NULL, uri);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(uri);
              goto cleanup;
            }
          } else {
            rc = ui_css_stylesheet_register_namespace(sheet, prefix, uri);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(uri);
              C_MULTIPLATFORM_FREE(prefix);
              goto cleanup;
            }
          }
          C_MULTIPLATFORM_FREE(uri);
        }
        C_MULTIPLATFORM_FREE(prefix);
        continue;
      } else if (strcmp(at_name, "@media") == 0 ||
                 strcmp(at_name, "@supports") == 0 ||
                 strcmp(at_name, "@container") == 0) {
        struct ui_css_rule *cond_rule = NULL;
        char *condition_text = NULL;
        int is_media = (strcmp(at_name, "@media") == 0);
        int is_container = (strcmp(at_name, "@container") == 0);

        C_MULTIPLATFORM_FREE(at_name);
        parse_css_lexer_next_tok(tz, &token);

        if (token.type != TOKEN_LBRACE) {
          const char *c_start = token.start;
          while (token.type != TOKEN_LBRACE && token.type != TOKEN_EOF) {
            parse_css_lexer_next_tok(tz, &token);
          }
          {
            condition_text = NULL;
            rc = ui_css_lexer_dup_range_trim(c_start, token.start,
                                             &condition_text);
            if (rc != UI_ERROR_NONE) {
              goto cleanup;
            }
          }
        }

        rc = ui_css_rule_create(is_media ? UI_CSS_RULE_TYPE_MEDIA
                                         : (is_container
                                                ? UI_CSS_RULE_TYPE_CONTAINER
                                                : UI_CSS_RULE_TYPE_SUPPORTS),
                                &cond_rule);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(condition_text);
          goto cleanup;
        }

        if (is_media) {
          cond_rule->media_condition = condition_text;
        } else if (is_container) {
          cond_rule->container_condition = condition_text;
        } else {
          cond_rule->supports_condition = condition_text;
        }

        if (token.type == TOKEN_LBRACE) {
          parse_css_lexer_next_tok(tz, &token);
          rc = parse_rule_list(tz, &token, sheet, &cond_rule->nested_rules);
          if (rc != UI_ERROR_NONE) {
            ui_css_rule_destroy(cond_rule);
            goto cleanup;
          }
          if (token.type == TOKEN_RBRACE) {
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        if (!rule_head) {
          rule_head = cond_rule;
        } else {
          rule_tail->next = cond_rule;
        }
        rule_tail = cond_rule;
        continue;
      } else {
        C_MULTIPLATFORM_FREE(at_name);
        while (token.type != TOKEN_SEMICOLON && token.type != TOKEN_LBRACE &&
               token.type != TOKEN_EOF) {
          parse_css_lexer_next_tok(tz, &token);
        }
        if (token.type == TOKEN_LBRACE) {
          int brace_depth = 1;
          parse_css_lexer_next_tok(tz, &token);
          while (brace_depth > 0 && token.type != TOKEN_EOF) {
            if (token.type == TOKEN_LBRACE) {
              brace_depth++;
            }
            if (token.type == TOKEN_RBRACE) {
              brace_depth--;
            }
            parse_css_lexer_next_tok(tz, &token);
          }
        } else if (token.type == TOKEN_SEMICOLON) {
          parse_css_lexer_next_tok(tz, &token);
        }
        continue;
      }
    }

    rc = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &current_rule);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }

    rc = ui_css_parser_parse_selectors(tz, &token, &current_rule->selectors);
    if (rc != UI_ERROR_NONE) {
      ui_css_rule_destroy(current_rule);
      goto cleanup;
    }

    if (token.type == TOKEN_LBRACE) {
      parse_css_lexer_next_tok(tz, &token);

      while (token.type != TOKEN_RBRACE && token.type != TOKEN_EOF) {
        int is_nested = 0;
        is_css_parser_nested_rule(tz, token, &is_nested);
        if (is_nested) {
          struct ui_css_rule *nested_rules = NULL;
          rc = parse_rule_list(tz, &token, sheet, &nested_rules);
          if (rc != UI_ERROR_NONE) {
            ui_css_rule_destroy(current_rule);
            goto cleanup;
          }
          current_rule->nested_rules = nested_rules;
        } else if (token.type == TOKEN_IDENT) {
          char *prop = NULL;
          rc = ui_css_lexer_dup_token_str(&token, &prop);
          if (rc != UI_ERROR_NONE) {
            ui_css_rule_destroy(current_rule);
            goto cleanup;
          }

          parse_css_lexer_next_tok(tz, &token);
          if (token.type == TOKEN_COLON) {
            const char *val_start;
            const char *val_end;
            char *val;
            int is_important = 0;
            size_t vlen;

            parse_css_lexer_next_tok(tz, &token);
            val_start = token.start;

            while (token.type != TOKEN_SEMICOLON &&
                   token.type != TOKEN_RBRACE) {
              if (token.type == TOKEN_EOF) {
                break;
              }
              parse_css_lexer_next_tok(tz, &token);
            }

            val_end = token.start;
            val = NULL;
            rc = ui_css_lexer_dup_range_trim(val_start, val_end, &val);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(prop);
              ui_css_rule_destroy(current_rule);
              goto cleanup;
            }

            vlen = strlen(val);
            if (vlen > 10) {
              const char *suffix = val + vlen - 10;
              int match = 1;
              const char *imp = "!important";
              int i;
              for (i = 0; i < 10; i++) {
                if (tolower((unsigned char)suffix[i]) != imp[i]) {
                  match = 0;
                  break;
                }
              }
              if (match) {
                is_important = 1;
                vlen -= 10;
                while (isspace((unsigned char)val[vlen - 1])) {
                  vlen--;
                }
                val[vlen] = '\0';
              }
            }

            rc = ui_css_rule_append_declaration(current_rule, prop, val,
                                                is_important);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(prop);
              C_MULTIPLATFORM_FREE(val);
              ui_css_rule_destroy(current_rule);
              goto cleanup;
            }
            C_MULTIPLATFORM_FREE(prop);
            C_MULTIPLATFORM_FREE(val);

            if (token.type == TOKEN_SEMICOLON) {
              parse_css_lexer_next_tok(tz, &token);
            }
          } else {
            C_MULTIPLATFORM_FREE(prop);
            while (token.type != TOKEN_SEMICOLON &&
                   token.type != TOKEN_RBRACE) {
              if (token.type == TOKEN_EOF) {
                break;
              }
              parse_css_lexer_next_tok(tz, &token);
            }
            if (token.type == TOKEN_SEMICOLON) {
              parse_css_lexer_next_tok(tz, &token);
            }
          }
        } else {
          while (token.type != TOKEN_SEMICOLON && token.type != TOKEN_RBRACE &&
                 token.type != TOKEN_EOF) {
            parse_css_lexer_next_tok(tz, &token);
          }
          if (token.type == TOKEN_SEMICOLON) {
            parse_css_lexer_next_tok(tz, &token);
          }
        }
      }
      if (token.type == TOKEN_RBRACE) {
        parse_css_lexer_next_tok(tz, &token);
      }
    } else {
      while (token.type != TOKEN_SEMICOLON && token.type != TOKEN_RBRACE &&
             token.type != TOKEN_EOF && token.type != TOKEN_LBRACE) {
        parse_css_lexer_next_tok(tz, &token);
      }
      if (token.type == TOKEN_SEMICOLON) {
        parse_css_lexer_next_tok(tz, &token);
      } else if (token.type == TOKEN_LBRACE) {
        int brace_depth = 1;
        parse_css_lexer_next_tok(tz, &token);
        while (brace_depth > 0 && token.type != TOKEN_EOF) {
          if (token.type == TOKEN_LBRACE) {
            brace_depth++;
          }
          if (token.type == TOKEN_RBRACE) {
            brace_depth--;
          }
          parse_css_lexer_next_tok(tz, &token);
        }
      }
    }

    if (!rule_head) {
      rule_head = current_rule;
    } else {
      rule_tail->next = current_rule;
    }
    rule_tail = current_rule;
  }

  *out_rules = rule_head;
  *inout_token = token;
  return UI_ERROR_NONE;

cleanup: {
  struct ui_css_rule *curr = rule_head;
  while (curr) {
    struct ui_css_rule *next = curr->next;
    ui_css_rule_destroy(curr);
    curr = next;
  }
}
  *inout_token = token;
  return rc;
}

/** @brief Parses CSS text into a stylesheet AST. */
ui_error_t ui_css_parse_stylesheet(const char *css_text,
                                   struct ui_css_stylesheet **out_stylesheet) {
  struct ui_css_tokenizer tz;
  struct ui_css_token token;
  struct ui_css_stylesheet *sheet = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!css_text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!out_stylesheet) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tz.text = css_text;
  tz.pos = 0;
  tz.len = strlen(css_text);

  rc = ui_css_stylesheet_create(&sheet);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  parse_css_lexer_next_tok(&tz, &token);

  rc = parse_rule_list(&tz, &token, sheet, &sheet->rules);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_stylesheet = sheet;
  return UI_ERROR_NONE;

cleanup:
  if (sheet) {
    ui_css_stylesheet_destroy(sheet);
  }
  return rc;
}
