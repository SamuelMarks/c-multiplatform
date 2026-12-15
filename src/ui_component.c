/**
 * @file ui_component.c
 * @brief ui_component.c implementation.
 */
/* clang-format off */
#include "ui_component.h"
#include "ui_internal_mem.h"
#include <stddef.h>

#include "ui_css_parser.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

/** @brief Global scope counter for generating unique IDs */
static int g_scope_counter = 0;

#ifdef UI_TEST_MOCK_ALLOC
int g_component_mock_fail = 0;
extern ui_error_t ui_dom_node_destroy(struct ui_dom_node *n);
/**
 * @brief mock_dom_node_destroy_component.
 * @param n Node.
 * @return Return code.
 */
static ui_error_t mock_dom_node_destroy_component(struct ui_dom_node *n) {
  if (g_component_mock_fail == 20) {
    return ui_error_coalesce_destroy(UI_ERROR_UNKNOWN, ui_dom_node_destroy(n));
  }
  return ui_dom_node_destroy(n);
}
#define ui_dom_node_destroy mock_dom_node_destroy_component

extern ui_error_t ui_css_stylesheet_destroy(struct ui_css_stylesheet *s);
/**
 * @brief mock_css_stylesheet_destroy_component.
 * @param s Stylesheet.
 * @return Return code.
 */
static ui_error_t
mock_css_stylesheet_destroy_component(struct ui_css_stylesheet *s) {
  if (g_component_mock_fail == 21 || g_component_mock_fail == 22 ||
      g_component_mock_fail == 23 || g_component_mock_fail == 24 ||
      g_component_mock_fail == 25) {
    return ui_error_coalesce_destroy(UI_ERROR_UNKNOWN,
                                     ui_css_stylesheet_destroy(s));
  }
  return ui_css_stylesheet_destroy(s);
}
#define ui_css_stylesheet_destroy mock_css_stylesheet_destroy_component

extern ui_error_t ui_css_stylesheet_append_rule(struct ui_css_stylesheet *s,
                                                struct ui_css_rule *r);
/**
 * @brief mock_css_stylesheet_append_rule_component.
 * @param s Stylesheet.
 * @param r Rule.
 * @return Return code.
 */
static ui_error_t
mock_css_stylesheet_append_rule_component(struct ui_css_stylesheet *s,
                                          struct ui_css_rule *r) {
  if (g_component_mock_fail == 26)
    return UI_ERROR_UNKNOWN;
  return ui_css_stylesheet_append_rule(s, r);
}
#define ui_css_stylesheet_append_rule mock_css_stylesheet_append_rule_component

extern ui_error_t ui_dom_node_set_attribute(struct ui_dom_node *node,
                                            const char *key, const char *val);
/**
 * @brief mock_dom_node_set_attribute_component.
 * @param node Node.
 * @param key Attribute key.
 * @param val Attribute value.
 * @return Return code.
 */
static ui_error_t
mock_dom_node_set_attribute_component(struct ui_dom_node *node, const char *key,
                                      const char *val) {
  if (g_component_mock_fail == 27)
    return UI_ERROR_UNKNOWN;
  return ui_dom_node_set_attribute(node, key, val);
}
#define ui_dom_node_set_attribute mock_dom_node_set_attribute_component
#endif

/**
 * @brief rewrite_classes_for_node.
 * @param node Parameter node.
 * @param scope_id Parameter scope_id.
 * @return Return value.
 */
static ui_error_t rewrite_classes_for_node(struct ui_dom_node *node,
                                           const char *scope_id) {
  const char *attr_val;
  struct ui_dom_node *child;
  ui_error_t rc;
  rc = ui_dom_node_get_attribute(node, "class", &attr_val);
  if (rc != UI_ERROR_NONE) {
    if (rc != UI_ERROR_NOT_FOUND) {
      return rc;
    }
  } else {
    size_t word_count = 0;
    const char *p = attr_val;
    while (*p) {
      while (*p == ' ')
        p++;
      if (*p) {
        word_count++;
        while (*p && *p != ' ')
          p++;
      }
    }
    {
      size_t new_len =
          strlen(attr_val) + word_count * (strlen(scope_id) + 2) + 1;
      char *new_classes = (char *)C_MULTIPLATFORM_MALLOC(new_len);
      char *dst;
      ui_error_t set_rc;
      if (!new_classes)
        return UI_ERROR_OUT_OF_MEMORY;

      dst = new_classes;
      p = attr_val;
      while (*p) {
        while (*p == ' ')
          p++;
        if (*p) {
          if (dst != new_classes)
            *dst++ = ' ';
          while (*p && *p != ' ') {
            *dst++ = *p++;
          }
          *dst++ = '-';
#if defined(_MSC_VER)
          strcpy_s(dst, new_len - (dst - new_classes), scope_id);
#else
          strcpy(dst, scope_id);
#endif
          dst += strlen(scope_id);
        }
      }
      *dst = '\0';

      set_rc = ui_dom_node_set_attribute(node, "class", new_classes);
      if (set_rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(new_classes);
        return set_rc;
      }
      C_MULTIPLATFORM_FREE(new_classes);
    }
  }

  child = node->first_child;
  while (child) {
    rc = rewrite_classes_for_node(child, scope_id);
    if (rc != UI_ERROR_NONE)
      return rc;
    child = child->next_sibling;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief rewrite_stylesheet_selectors.
 * @param stylesheet Parameter stylesheet.
 * @param scope_id Parameter scope_id.
 * @return Return value.
 */
static ui_error_t
rewrite_stylesheet_selectors(struct ui_css_stylesheet *stylesheet,
                             const char *scope_id) {
  struct ui_css_rule *rule;
  struct ui_css_selector *sel;

  rule = stylesheet->rules;
  while (rule) {
    sel = rule->selectors;
    while (sel) {
      if (sel->type == UI_CSS_SELECTOR_TYPE_CLASS) {
        size_t new_len = strlen(sel->value) + strlen(scope_id) + 2;
        char *new_val = (char *)C_MULTIPLATFORM_MALLOC(new_len);
        if (!new_val)
          return UI_ERROR_OUT_OF_MEMORY;

#if defined(_MSC_VER)
        sprintf_s(new_val, new_len, "%s-%s", sel->value, scope_id);
#else
        sprintf(new_val, "%s-%s", sel->value, scope_id);
#endif
        C_MULTIPLATFORM_FREE(sel->value);
        sel->value = new_val;
      }
      sel = sel->next;
    }
    rule = rule->next;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief ui_component_create.
 * @param out_component Parameter out_component.
 * @return Return value.
 */
ui_error_t ui_component_create(struct ui_component **out_component) {
  struct ui_component *comp;

  if (!out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  comp = (struct ui_component *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_component));
  if (!comp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  comp->shadow_root = NULL;
  comp->internal_style = NULL;
  comp->override_style = NULL;
  comp->bound_properties = NULL;
  comp->host_node = NULL;
  comp->scope_id = NULL;

  *out_component = comp;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_component_destroy.
 * @param component Parameter component.
 * @return Return value.
 */
ui_error_t ui_component_destroy(struct ui_component *component) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (component->shadow_root) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_dom_node_destroy(component->shadow_root));
    component->shadow_root = NULL;
  }
  if (component->internal_style) {
    rc = ui_error_coalesce_destroy(
        rc, ui_css_stylesheet_destroy(component->internal_style));
    component->internal_style = NULL;
  }
  if (component->override_style) {
    rc = ui_error_coalesce_destroy(
        rc, ui_css_stylesheet_destroy(component->override_style));
    component->override_style = NULL;
  }
  if (component->bound_properties) {
    rc = ui_error_coalesce_destroy(
        rc, ui_css_stylesheet_destroy(component->bound_properties));
    component->bound_properties = NULL;
  }
  if (component->scope_id) {
    C_MULTIPLATFORM_FREE(component->scope_id);
    component->scope_id = NULL;
  }

  C_MULTIPLATFORM_FREE(component);
  return rc;
}

/**
 * @brief Sets the default stylesheet owned by the component.
 * @param component Target component.
 * @param stylesheet Stylesheet transferred to component on success.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t
ui_component_set_default_style(struct ui_component *component,
                               struct ui_css_stylesheet *stylesheet) {
  if (!component || !stylesheet) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (component->internal_style) {
    struct ui_css_stylesheet *old_internal = component->internal_style;
    ui_error_t rc_cleanup;
    component->internal_style = NULL;
    rc_cleanup = ui_css_stylesheet_destroy(old_internal);
    if (rc_cleanup != UI_ERROR_NONE) {
      return rc_cleanup;
    }
  }
  component->internal_style = stylesheet;

  return UI_ERROR_NONE;
}

/**
 * @brief ui_component_inject_style_override.
 * @param component Parameter component.
 * @param css_string Parameter css_string.
 * @return Return value.
 */
ui_error_t ui_component_inject_style_override(struct ui_component *component,
                                              const char *css_string) {
  struct ui_css_stylesheet *new_override = NULL;
  struct ui_css_stylesheet *old_override = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!component || !css_string) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_css_parse_stylesheet(css_string, &new_override);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  old_override = component->override_style;
  component->override_style = new_override;

  if (old_override) {
    rc = ui_css_stylesheet_destroy(old_override);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief ui_component_set_property.
 * @param component Parameter component.
 * @param property_name Parameter property_name.
 * @param property_value Parameter property_value.
 * @return Return value.
 */
ui_error_t ui_component_set_property(struct ui_component *component,
                                     const char *property_name,
                                     const char *property_value) {
  struct ui_css_rule *rule = NULL;
  int owns_rule = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!component || !property_name || !property_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!component->bound_properties) {
    rc = ui_css_stylesheet_create(&component->bound_properties);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  /* Check if we already have a universal rule for bound properties */
  if (component->bound_properties->rules) {
    rule = component->bound_properties->rules;
  } else {
    rc = ui_css_rule_create(UI_CSS_RULE_TYPE_STYLE, &rule);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    owns_rule = 1;
    rc =
        ui_css_rule_append_selector(rule, UI_CSS_SELECTOR_TYPE_UNIVERSAL, NULL);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_css_stylesheet_append_rule(component->bound_properties, rule);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    owns_rule = 0;
  }

  /* Note: A robust implementation would check if the declaration already exists
     and update it. For this engine, append_declaration adds to the linked list
     which will overwrite previous declarations in the cascade. */
  rc = ui_css_rule_append_declaration(rule, property_name, property_value, 0);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  if (owns_rule && rule) {
    rc = ui_error_coalesce_destroy(rc, ui_css_rule_destroy(rule));
  }
  return rc;
}

/**
 * @brief ui_component_mount.
 * @param component Parameter component.
 * @param host_node Parameter host_node.
 * @return Return value.
 */
ui_error_t ui_component_mount(struct ui_component *component,
                              struct ui_dom_node *host_node) {
  if (!component || !host_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* For now, just attach the reference. A real implementation might
   * append the shadow_root to a hidden slot or track it via layout engine.
   */
  component->host_node = host_node;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_component_scope_styles.
 * @param component Parameter component.
 * @return Return value.
 */
ui_error_t ui_component_scope_styles(struct ui_component *component) {
  char scope_buf[64];
  char *new_scope = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (component->scope_id) {
    return UI_ERROR_INVALID_ARGUMENT; /* Already scoped */
  }

  g_scope_counter++;
#if defined(_MSC_VER)
  sprintf_s(scope_buf, sizeof(scope_buf), "uiscope-%d", g_scope_counter);
#else
  sprintf(scope_buf, "uiscope-%d", g_scope_counter);
#endif

  new_scope = C_MULTIPLATFORM_STRDUP(scope_buf);
  if (!new_scope) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  if (component->shadow_root) {
    rc = rewrite_classes_for_node(component->shadow_root, new_scope);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  if (component->internal_style) {
    rc = rewrite_stylesheet_selectors(component->internal_style, new_scope);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  if (component->override_style) {
    rc = rewrite_stylesheet_selectors(component->override_style, new_scope);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  component->scope_id = new_scope;
  new_scope = NULL;

cleanup:
  if (new_scope) {
    C_MULTIPLATFORM_FREE(new_scope);
  }
  return rc;
}
