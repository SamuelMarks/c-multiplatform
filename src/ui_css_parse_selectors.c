/**
 * @file ui_css_parse_selectors.c
 * @brief CSS selector list parser and nested-rule lookahead helper.
 */
/* clang-format off */
#include "ui_css_parser_internal.h"
/* clang-format on */

/** @brief Parses a selector list up to `{`, `)`, or `EOF`. */
ui_error_t
ui_css_parser_parse_selectors(struct ui_css_tokenizer *tz,
                              struct ui_css_token *inout_token,
                              struct ui_css_selector **out_selectors) {
  struct ui_css_rule *dummy_rule = NULL;
  struct ui_css_token token = *inout_token;
  ui_error_t rc;

  rc = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &dummy_rule);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  while (token.type != TOKEN_LBRACE && token.type != TOKEN_RPAREN &&
         token.type != TOKEN_EOF) {
    if (token.type == TOKEN_DOT) {
      parse_css_lexer_next_tok(tz, &token);
      if (token.type == TOKEN_IDENT) {
        char *val = NULL;
        rc = ui_css_lexer_dup_token_str(&token, &val);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        rc = ui_css_rule_append_selector(dummy_rule, UI_CSS_SELECTOR_TYPE_CLASS,
                                         val);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(val);
          goto cleanup;
        }
        C_MULTIPLATFORM_FREE(val);
        parse_css_lexer_next_tok(tz, &token);
      }
    } else if (token.type == TOKEN_HASH) {
      parse_css_lexer_next_tok(tz, &token);
      if (token.type == TOKEN_IDENT) {
        char *val = NULL;
        rc = ui_css_lexer_dup_token_str(&token, &val);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        rc = ui_css_rule_append_selector(dummy_rule, UI_CSS_SELECTOR_TYPE_ID,
                                         val);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(val);
          goto cleanup;
        }
        C_MULTIPLATFORM_FREE(val);
        parse_css_lexer_next_tok(tz, &token);
      }
    } else if (token.type == TOKEN_IDENT) {
      char *val = NULL;
      rc = ui_css_lexer_dup_token_str(&token, &val);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = ui_css_rule_append_selector(dummy_rule, UI_CSS_SELECTOR_TYPE_TAG,
                                       val);
      if (rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(val);
        goto cleanup;
      }
      C_MULTIPLATFORM_FREE(val);
      parse_css_lexer_next_tok(tz, &token);
    } else if (token.type == TOKEN_ASTERISK) {
      rc = ui_css_rule_append_selector(dummy_rule,
                                       UI_CSS_SELECTOR_TYPE_UNIVERSAL, "*");
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      parse_css_lexer_next_tok(tz, &token);
    } else if (token.type == TOKEN_LBRACKET) {
      parse_css_lexer_next_tok(tz, &token);
      if (token.type == TOKEN_IDENT) {
        char *attr_name = NULL;
        enum ui_css_attr_operator op = UI_CSS_ATTR_OP_NONE;
        char *attr_val = NULL;
        rc = ui_css_lexer_dup_token_str(&token, &attr_name);

        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }

        parse_css_lexer_next_tok(tz, &token);
        if (token.type == TOKEN_EQUALS) {
          op = UI_CSS_ATTR_OP_EQUALS;
        } else if (token.type == TOKEN_INCLUDE_MATCH) {
          op = UI_CSS_ATTR_OP_INCLUDES;
        } else if (token.type == TOKEN_DASH_MATCH) {
          op = UI_CSS_ATTR_OP_DASH;
        } else if (token.type == TOKEN_PREFIX_MATCH) {
          op = UI_CSS_ATTR_OP_PREFIX;
        } else if (token.type == TOKEN_SUFFIX_MATCH) {
          op = UI_CSS_ATTR_OP_SUFFIX;
        } else if (token.type == TOKEN_SUBSTRING_MATCH) {
          op = UI_CSS_ATTR_OP_SUBSTRING;
        }

        if (op != UI_CSS_ATTR_OP_NONE) {
          parse_css_lexer_next_tok(tz, &token);
          if (token.type == TOKEN_IDENT || token.type == TOKEN_STRING) {
            if (token.type == TOKEN_STRING && token.length >= 2) {
              attr_val = (char *)C_MULTIPLATFORM_MALLOC(token.length - 1);
              if (!attr_val) {
                C_MULTIPLATFORM_FREE(attr_name);
                rc = UI_ERROR_OUT_OF_MEMORY;
                goto cleanup;
              }
              memcpy(attr_val, token.start + 1, token.length - 2);
              attr_val[token.length - 2] = '\0';
            } else {
              attr_val = NULL;
              rc = ui_css_lexer_dup_token_str(&token, &attr_val);
              if (rc != UI_ERROR_NONE) {
                C_MULTIPLATFORM_FREE(attr_name);
                goto cleanup;
              }
            }
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        if (token.type == TOKEN_RBRACKET) {
          rc = ui_css_rule_append_selector_attr(dummy_rule, attr_name, op,
                                                attr_val);
          if (rc != UI_ERROR_NONE) {
            C_MULTIPLATFORM_FREE(attr_name);
            if (attr_val) {
              C_MULTIPLATFORM_FREE(attr_val);
            }
            goto cleanup;
          }
          parse_css_lexer_next_tok(tz, &token);
        }

        C_MULTIPLATFORM_FREE(attr_name);
        if (attr_val) {
          C_MULTIPLATFORM_FREE(attr_val);
        }
      } else {
        while (token.type != TOKEN_RBRACKET && token.type != TOKEN_EOF &&
               token.type != TOKEN_LBRACE) {
          parse_css_lexer_next_tok(tz, &token);
        }
        if (token.type == TOKEN_RBRACKET) {
          parse_css_lexer_next_tok(tz, &token);
        }
      }
    } else if (token.type == TOKEN_COLON) {
      parse_css_lexer_next_tok(tz, &token);
      if (token.type == TOKEN_COLON) {
        parse_css_lexer_next_tok(tz, &token);
        if (token.type == TOKEN_IDENT) {
          char *pseudo_val = NULL;
          rc = ui_css_lexer_dup_token_str(&token, &pseudo_val);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }

          rc = ui_css_rule_append_selector(
              dummy_rule, UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT, pseudo_val);
          if (rc != UI_ERROR_NONE) {
            C_MULTIPLATFORM_FREE(pseudo_val);
            goto cleanup;
          }
          C_MULTIPLATFORM_FREE(pseudo_val);

          parse_css_lexer_next_tok(tz, &token);
        }
      } else if (token.type == TOKEN_IDENT) {
        char *pseudo_val = NULL;
        rc = ui_css_lexer_dup_token_str(&token, &pseudo_val);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }

        if (strcmp(pseudo_val, "before") == 0 ||
            strcmp(pseudo_val, "after") == 0 ||
            strcmp(pseudo_val, "first-line") == 0 ||
            strcmp(pseudo_val, "first-letter") == 0) {
          rc = ui_css_rule_append_selector(
              dummy_rule, UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT, pseudo_val);
          if (rc != UI_ERROR_NONE) {
            C_MULTIPLATFORM_FREE(pseudo_val);
            goto cleanup;
          }
        } else {
          rc = ui_css_rule_append_selector(
              dummy_rule, UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS, pseudo_val);
          if (rc != UI_ERROR_NONE) {
            C_MULTIPLATFORM_FREE(pseudo_val);
            goto cleanup;
          }
        }

        parse_css_lexer_next_tok(tz, &token);
        if (token.type == TOKEN_LPAREN) {
          if (strcmp(pseudo_val, "is") == 0 ||
              strcmp(pseudo_val, "where") == 0 ||
              strcmp(pseudo_val, "has") == 0 ||
              strcmp(pseudo_val, "not") == 0 ||
              strcmp(pseudo_val, "host") == 0 ||
              strcmp(pseudo_val, "host-context") == 0) {
            struct ui_css_selector *nested = NULL;
            struct ui_css_selector *last;
            parse_css_lexer_next_tok(tz, &token);
            rc = ui_css_parser_parse_selectors(tz, &token, &nested);
            if (rc != UI_ERROR_NONE) {
              C_MULTIPLATFORM_FREE(pseudo_val);
              goto cleanup;
            }
            last = dummy_rule->selectors;
            while (last->next) {
              last = last->next;
            }
            last->nested_selector = nested;
            parse_css_lexer_next_tok(tz, &token);
          } else {
            int paren_depth = 1;
            parse_css_lexer_next_tok(tz, &token);
            while (paren_depth > 0 && token.type != TOKEN_EOF) {
              if (token.type == TOKEN_LPAREN) {
                paren_depth++;
              }
              if (token.type == TOKEN_RPAREN) {
                paren_depth--;
              }
              if (paren_depth > 0) {
                parse_css_lexer_next_tok(tz, &token);
              }
            }
            parse_css_lexer_next_tok(tz, &token);
          }
        }

        C_MULTIPLATFORM_FREE(pseudo_val);
      }
    } else if (token.type == TOKEN_COMMA) {
      parse_css_lexer_next_tok(tz, &token);
    } else {
      parse_css_lexer_next_tok(tz, &token);
    }
  }

  *out_selectors = dummy_rule->selectors;
  dummy_rule->selectors = NULL;
  rc = UI_ERROR_NONE;

cleanup:
  ui_css_rule_destroy(dummy_rule);
  *inout_token = token;
  return rc;
}

/** @brief Peeks ahead to decide whether the next item is a nested rule. */
void is_css_parser_nested_rule(const struct ui_css_tokenizer *tz,
                               struct ui_css_token first_token,
                               int *out_is_nested) {
  struct ui_css_tokenizer temp_tz = *tz;
  struct ui_css_token t = first_token;

  if (t.type == TOKEN_AT_KEYWORD) {
    *out_is_nested = 1;
    return;
  }
  if (t.type == TOKEN_DOT || t.type == TOKEN_HASH || t.type == TOKEN_COLON ||
      t.type == TOKEN_LBRACKET || t.type == TOKEN_ASTERISK ||
      t.type == TOKEN_COMMA) {
    *out_is_nested = 1;
    return;
  }

  while (t.type != TOKEN_EOF && t.type != TOKEN_LBRACE &&
         t.type != TOKEN_SEMICOLON && t.type != TOKEN_RBRACE) {
    parse_css_lexer_next_tok(&temp_tz, &t);
  }

  *out_is_nested = (t.type == TOKEN_LBRACE) ? 1 : 0;
}
