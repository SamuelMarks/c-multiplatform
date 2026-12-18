/**
 * @file ui_cssom_selectors.c
 * @brief CSSOM selector lifecycle, DOM element matching, and specificity.
 */
/* clang-format off */
#include "ui_cssom_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Destroys a CSS selector and its linked elements. */
ui_error_t ui_css_selector_destroy(struct ui_css_selector *sel) {
  struct ui_css_selector *next_sel;
  ui_error_t ret_rc = UI_ERROR_NONE;
  while (sel) {
    next_sel = sel->next;
    if (sel->value) {
      C_MULTIPLATFORM_FREE(sel->value);
    }
    if (sel->attr_value) {
      C_MULTIPLATFORM_FREE(sel->attr_value);
    }
    if (sel->nested_selector) {
      ret_rc = ui_error_coalesce_destroy(
          ret_rc, ui_css_selector_destroy(sel->nested_selector));
    }
    C_MULTIPLATFORM_FREE(sel);
    sel = next_sel;
  }
  return ret_rc;
}

/** @brief Appends a selector to a rule. */
ui_error_t ui_css_rule_append_selector(struct ui_css_rule *rule,
                                       enum ui_css_selector_type type,
                                       const char *value) {
  struct ui_css_selector *sel = NULL;
  struct ui_css_selector *curr;
  char *val_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!rule || (type != UI_CSS_SELECTOR_TYPE_UNIVERSAL && !value)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (value) {
    val_copy = C_MULTIPLATFORM_STRDUP(value);
    if (!val_copy) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
  }

  sel = (struct ui_css_selector *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_selector));
  if (!sel) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  sel->type = type;
  sel->value = val_copy;
  sel->attr_value = NULL;
  sel->attr_op = UI_CSS_ATTR_OP_NONE;
  sel->nested_selector = NULL;
  sel->next = NULL;

  if (!rule->selectors) {
    rule->selectors = sel;
  } else {
    curr = rule->selectors;
    while (curr->next) {
      curr = curr->next;
    }
    curr->next = sel;
  }

  return UI_ERROR_NONE;

cleanup:
  if (val_copy) {
    C_MULTIPLATFORM_FREE(val_copy);
  }
  return rc;
}

/** @brief Appends an attribute selector to a rule. */
ui_error_t ui_css_rule_append_selector_attr(struct ui_css_rule *rule,
                                            const char *attr_name,
                                            enum ui_css_attr_operator attr_op,
                                            const char *attr_value) {
  struct ui_css_selector *sel = NULL;
  struct ui_css_selector *curr;
  char *name_copy = NULL;
  char *val_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!rule || !attr_name) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  name_copy = C_MULTIPLATFORM_STRDUP(attr_name);
  if (!name_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  if (attr_value && attr_op != UI_CSS_ATTR_OP_NONE) {
    val_copy = C_MULTIPLATFORM_STRDUP(attr_value);
    if (!val_copy) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
  }

  sel = (struct ui_css_selector *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_selector));
  if (!sel) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  sel->type = UI_CSS_SELECTOR_TYPE_ATTRIBUTE;
  sel->value = name_copy;
  sel->attr_value = val_copy;
  sel->attr_op = attr_op;
  sel->nested_selector = NULL;
  sel->next = NULL;

  if (!rule->selectors) {
    rule->selectors = sel;
  } else {
    curr = rule->selectors;
    while (curr->next) {
      curr = curr->next;
    }
    curr->next = sel;
  }

  return UI_ERROR_NONE;

cleanup:
  if (name_copy) {
    C_MULTIPLATFORM_FREE(name_copy);
  }
  if (val_copy) {
    C_MULTIPLATFORM_FREE(val_copy);
  }
  return rc;
}

/**
 * @brief Checks whether a whitespace-delimited class list contains a class.
 *
 * @param class_list Whitespace-delimited class attribute string.
 * @param class_name Target class name to search for.
 * @return 1 if found, 0 otherwise.
 */
static int is_class_in_list(const char *class_list, const char *class_name) {
  const char *p;
  size_t len;

  len = strlen(class_name);
  p = class_list;

  while (*p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
      p++;
    }
    if (strncmp(p, class_name, len) == 0 &&
        (p[len] == ' ' || p[len] == '\t' || p[len] == '\r' || p[len] == '\n' ||
         p[len] == '\0')) {
      return 1;
    }
    while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') {
      p++;
    }
  }
  return 0;
}

/** @brief Checks whether a whitespace-delimited class list contains a class. */
void is_cssom_class_in_list(const char *class_list, const char *class_name,
                            int *out_found) {
  *out_found = is_class_in_list(class_list, class_name);
}

/**
 * @brief Checks if a string begins with the given prefix.
 *
 * @param str Input string.
 * @param prefix Prefix string.
 * @return 1 if `str` starts with `prefix`, 0 otherwise.
 */
static int is_string_starting_with(const char *str, const char *prefix) {
  size_t prefix_len = strlen(prefix);
  if (strlen(str) < prefix_len) {
    return 0;
  }
  return (strncmp(str, prefix, prefix_len) == 0);
}

/**
 * @brief Checks if a string ends with the given suffix.
 *
 * @param str Input string.
 * @param suffix Suffix string.
 * @return 1 if `str` ends with `suffix`, 0 otherwise.
 */
static int is_string_ending_with(const char *str, const char *suffix) {
  size_t str_len = strlen(str);
  size_t suffix_len = strlen(suffix);
  if (str_len < suffix_len) {
    return 0;
  }
  return (strcmp(str + str_len - suffix_len, suffix) == 0);
}

/**
 * @brief Checks if a string contains a substring.
 *
 * @param str Input string.
 * @param substr Substring to search for.
 * @return 1 if found, 0 otherwise.
 */
static int is_string_containing(const char *str, const char *substr) {
  return (strstr(str, substr) != NULL);
}

/**
 * @brief Checks CSS `[attr|=val]` dash-separated prefix matching.
 *
 * @param str Attribute value string.
 * @param val Target prefix string.
 * @return 1 if `str` equals `val` or begins with `val-`, 0 otherwise.
 */
static int is_string_dash_matching(const char *str, const char *val) {
  size_t val_len = strlen(val);
  if (strncmp(str, val, val_len) == 0) {
    if (str[val_len] == '\0' || str[val_len] == '-') {
      return 1;
    }
  }
  return 0;
}

/**
 * @brief Evaluates an attribute selector operator against an attribute value.
 *
 * @param selector Attribute selector node.
 * @param attr_val DOM element attribute value.
 * @return 1 if matched, 0 otherwise.
 */
static int is_attribute_matching(const struct ui_css_selector *selector,
                                 const char *attr_val) {
  if (selector->attr_op == UI_CSS_ATTR_OP_NONE) {
    return 1;
  }

  switch (selector->attr_op) {
  case UI_CSS_ATTR_OP_EQUALS:
    return (strcmp(attr_val, selector->attr_value) == 0);
  case UI_CSS_ATTR_OP_INCLUDES:
    return is_class_in_list(attr_val, selector->attr_value);
  case UI_CSS_ATTR_OP_DASH:
    return is_string_dash_matching(attr_val, selector->attr_value);
  case UI_CSS_ATTR_OP_PREFIX:
    return is_string_starting_with(attr_val, selector->attr_value);
  case UI_CSS_ATTR_OP_SUFFIX:
    return is_string_ending_with(attr_val, selector->attr_value);
  case UI_CSS_ATTR_OP_SUBSTRING:
    return is_string_containing(attr_val, selector->attr_value);
  default:
    return 0;
  }
}

static int is_selector_matching(const struct ui_css_selector *selector,
                                const struct ui_dom_node *node);

/**
 * @brief Checks whether any selector in a linked list matches a DOM node.
 *
 * @param selectors_list Head of selector list.
 * @param node DOM node to test.
 * @return 1 if any selector matches, 0 otherwise.
 */
static int
is_any_selector_matching(const struct ui_css_selector *selectors_list,
                         const struct ui_dom_node *node) {
  const struct ui_css_selector *curr = selectors_list;
  while (curr) {
    if (is_selector_matching(curr, node)) {
      return 1;
    }
    curr = curr->next;
  }
  return 0;
}

/**
 * @brief Recursively checks whether any element descendant matches a selector
 * list.
 *
 * @param selectors_list Head of selector list.
 * @param node Ancestor DOM node.
 * @return 1 if a descendant matches, 0 otherwise.
 */
static int has_matching_descendant(const struct ui_css_selector *selectors_list,
                                   const struct ui_dom_node *node) {
  const struct ui_dom_node *child = node->first_child;
  while (child) {
    if (child->type == UI_DOM_NODE_TYPE_ELEMENT) {
      if (is_any_selector_matching(selectors_list, child)) {
        return 1;
      }
      if (has_matching_descendant(selectors_list, child)) {
        return 1;
      }
    }
    child = child->next_sibling;
  }
  return 0;
}

/**
 * @brief Looks up an attribute value by name on a DOM node.
 *
 * @param node DOM node to inspect.
 * @param name Attribute name.
 * @return Attribute value string, or `NULL` if absent.
 */
static const char *find_dom_attr(const struct ui_dom_node *node,
                                 const char *name) {
  const struct ui_dom_attribute *attr;
  if (!name) {
    return NULL;
  }
  attr = node->attributes;
  while (attr) {
    if (strcmp(attr->name, name) == 0) {
      return attr->value;
    }
    attr = attr->next;
  }
  return NULL;
}

/** @brief Checks whether a DOM node falls within an `@scope` boundary. */
void is_cssom_in_scope(const struct ui_css_selector *scope_start,
                       const struct ui_css_selector *scope_end,
                       const struct ui_dom_node *node, int *out_matched) {
  const struct ui_dom_node *curr;
  int start_matched = 0;
  int end_matched = 0;

  curr = node;
  while (curr) {
    if (scope_end) {
      if (is_any_selector_matching(scope_end, curr)) {
        end_matched = 1;
      }
    }
    if (scope_start) {
      if (is_any_selector_matching(scope_start, curr)) {
        start_matched = 1;
        break;
      }
    } else {
      if (!curr->parent) {
        start_matched = 1;
        break;
      }
    }
    curr = curr->parent;
  }

  *out_matched = (start_matched && !end_matched) ? 1 : 0;
}

/** @brief Checks whether any ancestor of a DOM node matches a selector list. */
void has_cssom_matching_ancestor(const struct ui_css_selector *selectors_list,
                                 const struct ui_dom_node *node,
                                 int *out_matched) {
  const struct ui_dom_node *parent = node->parent;
  while (parent) {
    if (is_any_selector_matching(selectors_list, parent)) {
      *out_matched = 1;
      return;
    }
    parent = parent->parent;
  }
  *out_matched = 0;
}

/**
 * @brief Evaluates a CSS pseudo-class selector against a DOM node.
 *
 * @param selector Pseudo-class selector node.
 * @param node DOM node to test.
 * @return 1 if matched, 0 otherwise.
 */
static int is_pseudo_class_matching(const struct ui_css_selector *selector,
                                    const struct ui_dom_node *node) {
  const char *attr_val = NULL;
  if (strcmp(selector->value, "first-child") == 0) {
    return (node->previous_sibling == NULL);
  } else if (strcmp(selector->value, "last-child") == 0) {
    return (node->next_sibling == NULL);
  } else if (strcmp(selector->value, "empty") == 0) {
    return (node->first_child == NULL);
  } else if (strcmp(selector->value, "is") == 0 ||
             strcmp(selector->value, "where") == 0) {
    return is_any_selector_matching(selector->nested_selector, node);
  } else if (strcmp(selector->value, "not") == 0) {
    if (!selector->nested_selector) {
      return 1;
    }
    return !is_any_selector_matching(selector->nested_selector, node);
  } else if (strcmp(selector->value, "has") == 0) {
    if (!selector->nested_selector) {
      return 0;
    }
    return has_matching_descendant(selector->nested_selector, node);
  } else if (strcmp(selector->value, "hover") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_HOVER) != 0);
  } else if (strcmp(selector->value, "active") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_ACTIVE) != 0);
  } else if (strcmp(selector->value, "focus") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_FOCUS) != 0);
  } else if (strcmp(selector->value, "focus-visible") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_FOCUS_VISIBLE) != 0);
  } else if (strcmp(selector->value, "focus-within") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_FOCUS_WITHIN) != 0);
  } else if (strcmp(selector->value, "target") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_TARGET) != 0);
  } else if (strcmp(selector->value, "target-within") == 0) {
    return ((node->state_flags & UI_DOM_NODE_STATE_TARGET_WITHIN) != 0);
  } else if (strcmp(selector->value, "checked") == 0) {
    if (find_dom_attr(node, "checked") != NULL) {
      return 1;
    }
    attr_val = find_dom_attr(node, "aria-checked");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 1;
      }
    }
    return 0;
  } else if (strcmp(selector->value, "disabled") == 0) {
    if (find_dom_attr(node, "disabled") != NULL) {
      return 1;
    }
    attr_val = find_dom_attr(node, "aria-disabled");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 1;
      }
    }
    return 0;
  } else if (strcmp(selector->value, "enabled") == 0) {
    if (find_dom_attr(node, "disabled") != NULL) {
      return 0;
    }
    attr_val = find_dom_attr(node, "aria-disabled");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 0;
      }
    }
    return 1;
  } else if (strcmp(selector->value, "required") == 0) {
    if (find_dom_attr(node, "required") != NULL) {
      return 1;
    }
    attr_val = find_dom_attr(node, "aria-required");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 1;
      }
    }
    return 0;
  } else if (strcmp(selector->value, "optional") == 0) {
    if (find_dom_attr(node, "required") != NULL) {
      return 0;
    }
    attr_val = find_dom_attr(node, "aria-required");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 0;
      }
    }
    return 1;
  } else if (strcmp(selector->value, "read-only") == 0) {
    if (find_dom_attr(node, "readonly") != NULL) {
      return 1;
    }
    attr_val = find_dom_attr(node, "aria-readonly");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 1;
      }
    }
    return 0;
  } else if (strcmp(selector->value, "read-write") == 0) {
    if (find_dom_attr(node, "readonly") != NULL) {
      return 0;
    }
    attr_val = find_dom_attr(node, "aria-readonly");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 0;
      }
    }
    if (find_dom_attr(node, "disabled") != NULL) {
      return 0;
    }
    attr_val = find_dom_attr(node, "aria-disabled");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 0;
      }
    }
    return 1;
  } else if (strcmp(selector->value, "indeterminate") == 0) {
    if (find_dom_attr(node, "indeterminate") != NULL) {
      return 1;
    }
    attr_val = find_dom_attr(node, "aria-checked");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 1;
      }
    }
    return 0;
  } else if (strcmp(selector->value, "default") == 0) {
    return (find_dom_attr(node, "default") != NULL);
  } else if (strcmp(selector->value, "invalid") == 0) {
    attr_val = find_dom_attr(node, "aria-invalid");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 1;
      }
    }
    return 0;
  } else if (strcmp(selector->value, "valid") == 0) {
    attr_val = find_dom_attr(node, "aria-invalid");
    if (attr_val != NULL) {
      if (strcmp(attr_val, "true") == 0) {
        return 0;
      }
    }
    return 1;
  }
  return 0;
}

/**
 * @brief Evaluates whether a single CSS selector matches a DOM node.
 *
 * @param selector Selector to evaluate.
 * @param node DOM node to test.
 * @return 1 if matched, 0 otherwise.
 */
static int is_selector_matching(const struct ui_css_selector *selector,
                                const struct ui_dom_node *node) {
  const char *attr_val;

  if (node->type != UI_DOM_NODE_TYPE_ELEMENT) {
    return 0;
  }

  switch (selector->type) {
  case UI_CSS_SELECTOR_TYPE_UNIVERSAL: {
    return 1;
  }
  case UI_CSS_SELECTOR_TYPE_TAG: {
    if (node->tag_name && strcmp(node->tag_name, selector->value) == 0) {
      return 1;
    }
    break;
  }
  case UI_CSS_SELECTOR_TYPE_ID: {
    attr_val = find_dom_attr(node, "id");
    if (attr_val != NULL) {
      if (strcmp(attr_val, selector->value) == 0) {
        return 1;
      }
    }
    break;
  }
  case UI_CSS_SELECTOR_TYPE_CLASS: {
    attr_val = find_dom_attr(node, "class");
    if (attr_val != NULL) {
      if (is_class_in_list(attr_val, selector->value)) {
        return 1;
      }
    }
    break;
  }
  case UI_CSS_SELECTOR_TYPE_ATTRIBUTE: {
    attr_val = find_dom_attr(node, selector->value);
    if (!attr_val) {
      return 0;
    }
    return is_attribute_matching(selector, attr_val);
  }
  case UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS: {
    return is_pseudo_class_matching(selector, node);
  }
  case UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT: {
    return 0;
  }
  }
  return 0;
}

/** @brief Evaluates whether a single CSS selector matches a DOM node. */
void is_cssom_selector_matching(const struct ui_css_selector *selector,
                                const struct ui_dom_node *node,
                                int *out_matched) {
  *out_matched = is_selector_matching(selector, node);
}

/** @brief Computes CSS selector specificity tuple `(a, b, c)`. */
void get_cssom_selector_specificity(const struct ui_css_selector *sel, int *a,
                                    int *b, int *c) {
  *a = 0;
  *b = 0;
  *c = 0;

  if (sel->type == UI_CSS_SELECTOR_TYPE_ID) {
    *a = 1;
  } else if (sel->type == UI_CSS_SELECTOR_TYPE_CLASS ||
             sel->type == UI_CSS_SELECTOR_TYPE_ATTRIBUTE) {
    *b = 1;
  } else if (sel->type == UI_CSS_SELECTOR_TYPE_PSEUDO_CLASS) {
    if (strcmp(sel->value, "where") == 0) {
      *a = 0;
      *b = 0;
      *c = 0;
    } else if (strcmp(sel->value, "is") == 0 ||
               strcmp(sel->value, "not") == 0 ||
               strcmp(sel->value, "has") == 0) {
      struct ui_css_selector *nested = sel->nested_selector;
      int max_a = 0;
      int max_b = 0;
      int max_c = 0;
      if (nested) {
        get_cssom_selector_specificity(nested, &max_a, &max_b, &max_c);
      }
      *a = max_a;
      *b = max_b;
      *c = max_c;
    } else {
      *b = 1;
    }
  } else if (sel->type == UI_CSS_SELECTOR_TYPE_PSEUDO_ELEMENT ||
             sel->type == UI_CSS_SELECTOR_TYPE_TAG) {
    *c = 1;
  }
}
