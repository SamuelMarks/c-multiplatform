/**
 * @file ui_cssom_rules_sheets.c
 * @brief CSSOM stylesheet, namespace, cascade layer, and rule lifecycle.
 */
/* clang-format off */
#include "ui_cssom.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Creates a new CSS stylesheet. */
ui_error_t ui_css_stylesheet_create(struct ui_css_stylesheet **out_stylesheet) {
  struct ui_css_stylesheet *sheet;

  if (!out_stylesheet) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  sheet = (struct ui_css_stylesheet *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_stylesheet));
  if (!sheet) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  sheet->rules = NULL;
  sheet->layers = NULL;
  sheet->namespaces = NULL;
  sheet->next_layer_order = 0;
  *out_stylesheet = sheet;
  return UI_ERROR_NONE;
}

/** @brief Registers a namespace by prefix in the stylesheet. */
ui_error_t
ui_css_stylesheet_register_namespace(struct ui_css_stylesheet *stylesheet,
                                     const char *prefix, const char *uri) {
  struct ui_css_namespace *ns = NULL;
  struct ui_css_namespace *curr;
  char *prefix_copy = NULL;
  char *uri_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!stylesheet || !uri) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (prefix) {
    prefix_copy = C_MULTIPLATFORM_STRDUP(prefix);
    if (!prefix_copy) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
  }

  uri_copy = C_MULTIPLATFORM_STRDUP(uri);
  if (!uri_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  ns = (struct ui_css_namespace *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_namespace));
  if (!ns) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  ns->prefix = prefix_copy;
  ns->uri = uri_copy;
  ns->next = NULL;

  if (!stylesheet->namespaces) {
    stylesheet->namespaces = ns;
  } else {
    curr = stylesheet->namespaces;
    while (curr->next) {
      curr = curr->next;
    }
    curr->next = ns;
  }

  return UI_ERROR_NONE;

cleanup:
  if (prefix_copy) {
    C_MULTIPLATFORM_FREE(prefix_copy);
  }
  if (uri_copy) {
    C_MULTIPLATFORM_FREE(uri_copy);
  }
  return rc;
}

/** @brief Destroys a CSS stylesheet and all its rules. */
ui_error_t ui_css_stylesheet_destroy(struct ui_css_stylesheet *stylesheet) {
  struct ui_css_rule *rule;
  struct ui_css_rule *next_rule;
  struct ui_css_layer *layer;
  struct ui_css_layer *next_layer;
  struct ui_css_namespace *ns;
  struct ui_css_namespace *next_ns;
  ui_error_t ret_rc = UI_ERROR_NONE;

  if (!stylesheet) {
    return UI_ERROR_NONE;
  }

  rule = stylesheet->rules;
  while (rule) {
    next_rule = rule->next;
    ret_rc = ui_error_coalesce_destroy(ret_rc, ui_css_rule_destroy(rule));
    rule = next_rule;
  }

  layer = stylesheet->layers;
  while (layer) {
    next_layer = layer->next;
    C_MULTIPLATFORM_FREE(layer->name);
    C_MULTIPLATFORM_FREE(layer);
    layer = next_layer;
  }

  ns = stylesheet->namespaces;
  while (ns) {
    next_ns = ns->next;
    if (ns->prefix) {
      C_MULTIPLATFORM_FREE(ns->prefix);
    }
    C_MULTIPLATFORM_FREE(ns->uri);
    C_MULTIPLATFORM_FREE(ns);
    ns = next_ns;
  }

  C_MULTIPLATFORM_FREE(stylesheet);
  return ret_rc;
}

/** @brief Appends a rule to the stylesheet. */
ui_error_t ui_css_stylesheet_append_rule(struct ui_css_stylesheet *stylesheet,
                                         struct ui_css_rule *rule) {
  struct ui_css_rule *curr;

  if (!stylesheet || !rule) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!stylesheet->rules) {
    stylesheet->rules = rule;
  } else {
    curr = stylesheet->rules;
    while (curr->next) {
      curr = curr->next;
    }
    curr->next = rule;
  }

  return UI_ERROR_NONE;
}

/** @brief Registers a layer by name in the stylesheet. */
ui_error_t
ui_css_stylesheet_register_layer(struct ui_css_stylesheet *stylesheet,
                                 const char *name, int *out_order) {
  struct ui_css_layer *curr;
  struct ui_css_layer *new_layer = NULL;
  char *name_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!stylesheet || !out_order) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!name) {
    *out_order = 0x7FFFFFFF;
    return UI_ERROR_NONE;
  }

  curr = stylesheet->layers;
  while (curr) {
    if (strcmp(curr->name, name) == 0) {
      *out_order = curr->order;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }

  name_copy = C_MULTIPLATFORM_STRDUP(name);
  if (!name_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  new_layer = (struct ui_css_layer *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_layer));
  if (!new_layer) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  new_layer->name = name_copy;
  new_layer->order = stylesheet->next_layer_order++;
  new_layer->next = NULL;

  if (!stylesheet->layers) {
    stylesheet->layers = new_layer;
  } else {
    curr = stylesheet->layers;
    while (curr->next) {
      curr = curr->next;
    }
    curr->next = new_layer;
  }

  *out_order = new_layer->order;
  return UI_ERROR_NONE;

cleanup:
  if (name_copy) {
    C_MULTIPLATFORM_FREE(name_copy);
  }
  return rc;
}

/** @brief Creates a new CSS rule. */
ui_error_t ui_css_rule_create(enum ui_css_rule_type type,
                              struct ui_css_rule **out_rule) {
  struct ui_css_rule *rule;

  if (!out_rule) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rule =
      (struct ui_css_rule *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_css_rule));
  if (!rule) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rule->type = type;
  rule->selectors = NULL;
  rule->declarations = NULL;
  rule->media_condition = NULL;
  rule->nested_rules = NULL;
  rule->supports_condition = NULL;
  rule->container_condition = NULL;
  rule->layer_name = NULL;
  rule->scope_start = NULL;
  rule->scope_end = NULL;
  rule->property_name = NULL;
  rule->property_syntax = NULL;
  rule->property_inherits = 0;
  rule->property_initial_value = NULL;
  rule->next = NULL;

  *out_rule = rule;
  return UI_ERROR_NONE;
}

/** @brief Destroys a CSS rule, including its selectors and declarations. */
ui_error_t ui_css_rule_destroy(struct ui_css_rule *rule) {
  struct ui_css_declaration *decl;
  struct ui_css_declaration *next_decl;
  struct ui_css_rule *nested;
  struct ui_css_rule *next_nested;
  ui_error_t rc = UI_ERROR_NONE;

  if (!rule) {
    return UI_ERROR_NONE;
  }

  if (rule->selectors) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_selector_destroy(rule->selectors));
  }

  decl = rule->declarations;
  while (decl) {
    next_decl = decl->next;
    C_MULTIPLATFORM_FREE(decl->property_name);
    C_MULTIPLATFORM_FREE(decl->property_value);
    C_MULTIPLATFORM_FREE(decl);
    decl = next_decl;
  }

  if (rule->media_condition) {
    C_MULTIPLATFORM_FREE(rule->media_condition);
  }
  if (rule->supports_condition) {
    C_MULTIPLATFORM_FREE(rule->supports_condition);
  }
  if (rule->container_condition) {
    C_MULTIPLATFORM_FREE(rule->container_condition);
  }
  if (rule->layer_name) {
    C_MULTIPLATFORM_FREE(rule->layer_name);
  }
  if (rule->scope_start) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_css_selector_destroy(rule->scope_start));
  }
  if (rule->scope_end) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_selector_destroy(rule->scope_end));
  }
  if (rule->property_name) {
    C_MULTIPLATFORM_FREE(rule->property_name);
  }
  if (rule->property_syntax) {
    C_MULTIPLATFORM_FREE(rule->property_syntax);
  }
  if (rule->property_initial_value) {
    C_MULTIPLATFORM_FREE(rule->property_initial_value);
  }

  nested = rule->nested_rules;
  while (nested) {
    next_nested = nested->next;
    rc = ui_error_coalesce_destroy(rc, ui_css_rule_destroy(nested));
    nested = next_nested;
  }

  C_MULTIPLATFORM_FREE(rule);
  return rc;
}
