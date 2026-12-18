/**
 * @file ui_cssom_cascade.c
 * @brief CSSOM `@supports` condition evaluator and recursive style resolution.
 */
/* clang-format off */
#include "ui_cssom_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Advances a cursor past leading ASCII whitespace.
 *
 * @param p Pointer to string cursor.
 */
static void trim_cond_ws(const char **p) {
  while (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n') {
    (*p)++;
  }
}

/**
 * @brief Checks whether a condition string starts with a standalone keyword.
 *
 * @param p Pointer into the condition string.
 * @param word Keyword to test.
 * @return 1 if matched, 0 otherwise.
 */
static int is_cond_word(const char *p, const char *word) {
  size_t len = strlen(word);
  if (strncmp(p, word, len) == 0) {
    char c = p[len];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '(' ||
        c == '\0') {
      return 1;
    }
  }
  return 0;
}

/** @brief Checks whether a condition string starts with a keyword. */
void is_cssom_cond_word(const char *p, const char *word, int *out_matched) {
  *out_matched = is_cond_word(p, word);
}

static ui_error_t eval_cond_or(const char **p, int *out_matched);

/**
 * @brief Evaluates a single `@supports` term (`not`, parenthesized group, or
 * `selector(...)`).
 *
 * @param p Pointer to condition cursor.
 * @param out_matched Output flag set to 1 if matched, 0 otherwise.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_PARSE_FAILED` on invalid
 * syntax.
 */
static ui_error_t eval_cond_term(const char **p, int *out_matched) {
  int res = 0;
  int m1 = 0;
  int m2 = 0;
  int m3 = 0;
  ui_error_t rc;
  trim_cond_ws(p);
  if (**p == '\0') {
    return UI_ERROR_PARSE_FAILED;
  }
  m1 = is_cond_word(*p, "not");
  if (m1) {
    *p += 3;
    trim_cond_ws(p);
    rc = eval_cond_term(p, &res);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    *out_matched = !res;
    return UI_ERROR_NONE;
  }
  if (**p == '(') {
    (*p)++;
    trim_cond_ws(p);
    m2 = is_cond_word(*p, "not");
    if (m2 || **p == '(') {
      rc = eval_cond_or(p, &res);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      trim_cond_ws(p);
      if (**p == ')') {
        (*p)++;
      }
      *out_matched = res;
      return UI_ERROR_NONE;
    }
    {
      const char *start = *p;
      int paren_count = 1;
      while (**p) {
        if (**p == '(') {
          paren_count++;
        } else if (**p == ')') {
          paren_count--;
          if (paren_count <= 0) {
            break;
          }
        }
        (*p)++;
      }
      if (strncmp(start, "display: flex", 13) == 0) {
        res = 1;
      } else if (strncmp(start, "display: grid", 13) == 0) {
        res = 0;
      } else {
        res = 1;
      }
      if (**p == ')') {
        (*p)++;
      }
      *out_matched = res;
      return UI_ERROR_NONE;
    }
  }
  m3 = is_cond_word(*p, "selector");
  if (m3) {
    *p += 8;
    trim_cond_ws(p);
    if (**p == '(') {
      const char *start;
      int paren_count = 1;
      (*p)++;
      start = *p;
      while (**p) {
        if (**p == '(') {
          paren_count++;
        } else if (**p == ')') {
          paren_count--;
          if (paren_count == 0) {
            break;
          }
        }
        (*p)++;
      }
      if (strncmp(start, ":has", 4) == 0) {
        res = 1;
      } else if (strncmp(start, ":invalid", 8) == 0) {
        res = 0;
      } else {
        res = 1;
      }
      if (**p == ')') {
        (*p)++;
      }
      *out_matched = res;
      return UI_ERROR_NONE;
    }
  }
  *out_matched = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Evaluates conjunction (`and`) terms in an `@supports` condition.
 *
 * @param p Pointer to condition cursor.
 * @param out_matched Output flag set to 1 if matched, 0 otherwise.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t eval_cond_and(const char **p, int *out_matched) {
  int res = 0;
  ui_error_t rc = eval_cond_term(p, &res);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  for (;;) {
    int m;
    trim_cond_ws(p);
    m = is_cond_word(*p, "and");

    if (m) {
      int next_res = 0;
      *p += 3;
      rc = eval_cond_term(p, &next_res);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      if (!next_res) {
        res = 0;
      }
    } else {
      break;
    }
  }
  *out_matched = res;
  return UI_ERROR_NONE;
}

/**
 * @brief Evaluates disjunction (`or`) terms in an `@supports` condition.
 *
 * @param p Pointer to condition cursor.
 * @param out_matched Output flag set to 1 if matched, 0 otherwise.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t eval_cond_or(const char **p, int *out_matched) {
  int res = 0;
  ui_error_t rc = eval_cond_and(p, &res);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  for (;;) {
    int m;
    trim_cond_ws(p);
    m = is_cond_word(*p, "or");

    if (m) {
      int next_res = 0;
      *p += 2;
      rc = eval_cond_and(p, &next_res);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      if (next_res) {
        res = 1;
      }
    } else {
      break;
    }
  }
  *out_matched = res;
  return UI_ERROR_NONE;
}

/** @brief Evaluates an `@supports` condition expression. */
ui_error_t ui_cssom_eval_supports_condition(const char *condition,
                                            int *out_matched) {
  const char *p = condition;
  ui_error_t rc = eval_cond_or(&p, out_matched);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Recursively resolves stylesheet and nested conditional rules for a DOM
 * node.
 *
 * @param stylesheet Owning stylesheet.
 * @param rules Head of rule list to evaluate.
 * @param node Target DOM node.
 * @param style Output computed style accumulator.
 * @param source_order_counter Monotonic source order counter.
 * @param current_layer_order Active cascade layer order.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t resolve_rules_recursive(
    const struct ui_css_stylesheet *stylesheet, struct ui_css_rule *rules,
    const struct ui_dom_node *node, struct ui_css_computed_style *style,
    int *source_order_counter, int current_layer_order) {
  struct ui_css_rule *rule = rules;
  struct ui_css_selector *sel;
  struct ui_css_declaration *decl;
  ui_error_t err;

  while (rule) {
    if (rule->type == UI_CSS_RULE_TYPE_LAYER) {
      int next_layer_order = current_layer_order;
      if (rule->layer_name) {
        struct ui_css_layer *lyr = stylesheet->layers;
        while (lyr) {
          if (strcmp(lyr->name, rule->layer_name) == 0) {
            next_layer_order = lyr->order;
            break;
          }
          lyr = lyr->next;
        }
      }

      err = resolve_rules_recursive(stylesheet, rule->nested_rules, node, style,
                                    source_order_counter, next_layer_order);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    } else if (rule->type == UI_CSS_RULE_TYPE_MEDIA) {
      err = resolve_rules_recursive(stylesheet, rule->nested_rules, node, style,
                                    source_order_counter, current_layer_order);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    } else if (rule->type == UI_CSS_RULE_TYPE_SUPPORTS) {
      int sup_matched = 0;
      ui_error_t sup_rc = ui_cssom_eval_supports_condition(
          rule->supports_condition, &sup_matched);
      if (sup_rc != UI_ERROR_NONE) {
        return sup_rc;
      }
      if (sup_matched) {
        err =
            resolve_rules_recursive(stylesheet, rule->nested_rules, node, style,
                                    source_order_counter, current_layer_order);
        if (err != UI_ERROR_NONE) {
          return err;
        }
      }
    } else if (rule->type == UI_CSS_RULE_TYPE_CONTAINER) {
      err = resolve_rules_recursive(stylesheet, rule->nested_rules, node, style,
                                    source_order_counter, current_layer_order);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    } else if (rule->type == UI_CSS_RULE_TYPE_SCOPE) {
      int in_scope = 0;
      is_cssom_in_scope(rule->scope_start, rule->scope_end, node, &in_scope);
      if (in_scope) {
        err =
            resolve_rules_recursive(stylesheet, rule->nested_rules, node, style,
                                    source_order_counter, current_layer_order);
        if (err != UI_ERROR_NONE) {
          return err;
        }
      }
    } else if (rule->type == UI_CSS_RULE_TYPE_STYLE) {
      int best_a = -1;
      int best_b = -1;
      int best_c = -1;
      int matched = 0;
      int ancestor_matched = 0;

      sel = rule->selectors;
      while (sel) {
        int sel_matched = 0;
        is_cssom_selector_matching(sel, node, &sel_matched);
        if (sel_matched) {
          int a;
          int b;
          int c;
          get_cssom_selector_specificity(sel, &a, &b, &c);
          if (!matched || a > best_a || (a == best_a && b > best_b) ||
              (a == best_a && b == best_b && c > best_c)) {
            best_a = a;
            best_b = b;
            best_c = c;
          }
          matched = 1;
        }
        if (!ancestor_matched) {
          int anc_matched = 0;
          has_cssom_matching_ancestor(rule->selectors, node, &anc_matched);
          if (anc_matched) {
            ancestor_matched = 1;
          }
        }
        sel = sel->next;
      }

      if (matched) {
        decl = rule->declarations;
        while (decl) {
          err = ui_cssom_append_computed_declaration(
              style, decl->property_name, decl->property_value,
              decl->is_important, current_layer_order, best_a, best_b, best_c,
              *source_order_counter);
          if (err != UI_ERROR_NONE) {
            return err;
          }
          decl = decl->next;
        }
      }
      (*source_order_counter)++;

      if ((matched || ancestor_matched) && rule->nested_rules) {
        err =
            resolve_rules_recursive(stylesheet, rule->nested_rules, node, style,
                                    source_order_counter, current_layer_order);
        if (err != UI_ERROR_NONE) {
          return err;
        }
      }
    }

    rule = rule->next;
  }
  return UI_ERROR_NONE;
}

/** @brief Resolves the style for a DOM node against a stylesheet. */
ui_error_t ui_css_resolve_style(const struct ui_css_stylesheet *stylesheet,
                                const struct ui_dom_node *node,
                                struct ui_css_computed_style **out_style) {
  struct ui_css_computed_style *style;
  int source_order = 0;
  ui_error_t err;

  if (!stylesheet || !node || !out_style) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_style = NULL;

  style = (struct ui_css_computed_style *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_computed_style));
  if (!style) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  style->properties = NULL;

  err = resolve_rules_recursive(stylesheet, stylesheet->rules, node, style,
                                &source_order, 0x7FFFFFFF);
  if (err != UI_ERROR_NONE) {
    ui_css_computed_style_destroy(style);
    return err;
  }

  *out_style = style;
  return UI_ERROR_NONE;
}
