/**
 * @file ui_cssom_declarations.c
 * @brief CSSOM declarations, computed style cascade precedence, and custom
 * properties.
 */
/* clang-format off */
#include "ui_cssom_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Appends a declaration to a rule. */
ui_error_t ui_css_rule_append_declaration(struct ui_css_rule *rule,
                                          const char *property_name,
                                          const char *property_value,
                                          int is_important) {
  struct ui_css_declaration *decl = NULL;
  struct ui_css_declaration *curr;
  char *name_copy = NULL;
  char *val_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!rule || !property_name || !property_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  name_copy = C_MULTIPLATFORM_STRDUP(property_name);
  if (!name_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  val_copy = C_MULTIPLATFORM_STRDUP(property_value);
  if (!val_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  decl = (struct ui_css_declaration *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_declaration));
  if (!decl) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  decl->property_name = name_copy;
  decl->property_value = val_copy;
  decl->is_important = is_important;
  decl->next = NULL;

  if (!rule->declarations) {
    rule->declarations = decl;
  } else {
    curr = rule->declarations;
    while (curr->next) {
      curr = curr->next;
    }
    curr->next = decl;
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

/** @brief Inserts or updates a computed property according to cascade rules. */
ui_error_t ui_cssom_append_computed_declaration(
    struct ui_css_computed_style *style, const char *property_name,
    const char *property_value, int is_important, int layer_order, int spec_a,
    int spec_b, int spec_c, int source_order) {
  struct ui_css_computed_property *curr;
  struct ui_css_computed_property *new_prop = NULL;
  char *name_copy = NULL;
  char *val_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  curr = style->properties;
  while (curr) {
    if (strcmp(curr->property_name, property_name) == 0) {
      if (curr->is_important > is_important) {
        return UI_ERROR_NONE;
      }
      if (curr->is_important < is_important) {
        goto replace;
      }

      if (curr->is_important) {
        if (curr->layer_order != layer_order) {
          if (curr->layer_order < layer_order) {
            return UI_ERROR_NONE;
          }
          goto replace;
        }
      } else {
        if (curr->layer_order != layer_order) {
          if (curr->layer_order > layer_order) {
            return UI_ERROR_NONE;
          }
          goto replace;
        }
      }

      if (curr->spec_a != spec_a) {
        if (curr->spec_a > spec_a) {
          return UI_ERROR_NONE;
        }
        goto replace;
      }
      if (curr->spec_b != spec_b) {
        if (curr->spec_b > spec_b) {
          return UI_ERROR_NONE;
        }
        goto replace;
      }
      if (curr->spec_c != spec_c) {
        if (curr->spec_c > spec_c) {
          return UI_ERROR_NONE;
        }
        goto replace;
      }

    replace:
      val_copy = C_MULTIPLATFORM_STRDUP(property_value);
      if (!val_copy) {
        return UI_ERROR_OUT_OF_MEMORY;
      }
      C_MULTIPLATFORM_FREE(curr->property_value);
      curr->property_value = val_copy;
      curr->is_important = is_important;
      curr->layer_order = layer_order;
      curr->spec_a = spec_a;
      curr->spec_b = spec_b;
      curr->spec_c = spec_c;
      curr->source_order = source_order;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }

  name_copy = C_MULTIPLATFORM_STRDUP(property_name);
  if (!name_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  val_copy = C_MULTIPLATFORM_STRDUP(property_value);
  if (!val_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  new_prop = (struct ui_css_computed_property *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_computed_property));
  if (!new_prop) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  new_prop->property_name = name_copy;
  new_prop->property_value = val_copy;
  new_prop->is_important = is_important;
  new_prop->layer_order = layer_order;
  new_prop->spec_a = spec_a;
  new_prop->spec_b = spec_b;
  new_prop->spec_c = spec_c;
  new_prop->source_order = source_order;
  new_prop->next = style->properties;
  style->properties = new_prop;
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

/** @brief Retrieves the value of a property from a computed style. */
ui_error_t
ui_css_computed_style_get_property(const struct ui_css_computed_style *style,
                                   const char *property_name,
                                   const char **out_value) {
  struct ui_css_computed_property *prop;

  if (!style || !property_name || !out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  prop = style->properties;
  while (prop) {
    if (strcmp(prop->property_name, property_name) == 0) {
      if (strcmp(prop->property_value, "revert") == 0) {
        return UI_ERROR_NOT_FOUND;
      }
      *out_value = prop->property_value;
      return UI_ERROR_NONE;
    }
    prop = prop->next;
  }

  return UI_ERROR_NOT_FOUND;
}

/** @brief Allocates and zero-initializes an empty computed CSS style object. */
ui_error_t
ui_cssom_computed_style_create(struct ui_css_computed_style **out_style) {
  struct ui_css_computed_style *style;

  if (!out_style) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  style = (struct ui_css_computed_style *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_computed_style));
  if (!style) {
    *out_style = NULL;
    return UI_ERROR_OUT_OF_MEMORY;
  }

  style->properties = NULL;
  *out_style = style;
  return UI_ERROR_NONE;
}

/** @brief Destroys a computed style object. */
ui_error_t ui_css_computed_style_destroy(struct ui_css_computed_style *style) {
  struct ui_css_computed_property *prop;
  struct ui_css_computed_property *next_prop;

  if (!style) {
    return UI_ERROR_NONE;
  }

  prop = style->properties;
  while (prop) {
    next_prop = prop->next;
    C_MULTIPLATFORM_FREE(prop->property_name);
    C_MULTIPLATFORM_FREE(prop->property_value);
    C_MULTIPLATFORM_FREE(prop);
    prop = next_prop;
  }

  C_MULTIPLATFORM_FREE(style);
  return UI_ERROR_NONE;
}

/** @brief Creates a new CSS variable store. */
ui_error_t
ui_css_variable_store_create(struct ui_css_variable_store **out_store) {
  struct ui_css_variable_store *store;

  if (!out_store) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  store = (struct ui_css_variable_store *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_variable_store));
  if (!store) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  store->variables = NULL;
  *out_store = store;
  return UI_ERROR_NONE;
}

/** @brief Destroys a CSS variable store. */
ui_error_t ui_css_variable_store_destroy(struct ui_css_variable_store *store) {
  struct ui_css_variable *curr;
  struct ui_css_variable *next;

  if (!store) {
    return UI_ERROR_NONE;
  }

  curr = store->variables;
  while (curr) {
    next = curr->next;
    C_MULTIPLATFORM_FREE(curr->name);
    C_MULTIPLATFORM_FREE(curr->value);
    C_MULTIPLATFORM_FREE(curr);
    curr = next;
  }
  C_MULTIPLATFORM_FREE(store);
  return UI_ERROR_NONE;
}

/** @brief Sets a CSS variable in the store. */
ui_error_t ui_css_variable_store_set(struct ui_css_variable_store *store,
                                     const char *name, const char *value) {
  struct ui_css_variable *var = NULL;
  char *name_copy = NULL;
  char *val_copy = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!store || !name || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  var = store->variables;
  while (var) {
    if (strcmp(var->name, name) == 0) {
      char *new_val = C_MULTIPLATFORM_STRDUP(value);
      if (!new_val) {
        return UI_ERROR_OUT_OF_MEMORY;
      }
      C_MULTIPLATFORM_FREE(var->value);
      var->value = new_val;
      return UI_ERROR_NONE;
    }
    var = var->next;
  }

  var = (struct ui_css_variable *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_variable));
  if (!var) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  name_copy = C_MULTIPLATFORM_STRDUP(name);
  if (!name_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  val_copy = C_MULTIPLATFORM_STRDUP(value);
  if (!val_copy) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  var->name = name_copy;
  var->value = val_copy;
  var->next = store->variables;
  store->variables = var;
  return UI_ERROR_NONE;

cleanup:
  if (name_copy) {
    C_MULTIPLATFORM_FREE(name_copy);
  }
  if (var) {
    C_MULTIPLATFORM_FREE(var);
  }
  return rc;
}

/** @brief Resolves CSS variables within a property value string. */
ui_error_t ui_css_resolve_variables(const struct ui_css_variable_store *store,
                                    const char *property_value,
                                    char **out_resolved) {
  const char *start;
  const char *end;

  if (!out_resolved) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!store || !property_value) {
    *out_resolved = NULL;
    return UI_ERROR_INVALID_ARGUMENT;
  }

  start = strstr(property_value, "var(");
  if (start) {
    end = strchr(start, ')');
    if (end) {
      char var_name[64];
      size_t len = (size_t)(end - start) - 4;
      struct ui_css_variable *var;

      if (len < sizeof(var_name)) {
        UI_STRNCPY(var_name, sizeof(var_name), start + 4, len);
        var_name[len] = '\0';

        var = store->variables;
        while (var) {
          if (strcmp(var->name, var_name) == 0) {
            return (*out_resolved = C_MULTIPLATFORM_STRDUP(var->value))
                       ? UI_ERROR_NONE
                       : UI_ERROR_OUT_OF_MEMORY;
          }
          var = var->next;
        }
      }
    }
  }

  return (*out_resolved = C_MULTIPLATFORM_STRDUP(property_value))
             ? UI_ERROR_NONE
             : UI_ERROR_OUT_OF_MEMORY;
}
