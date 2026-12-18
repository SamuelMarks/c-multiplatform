/**
 * @file ui_runtime_eject_tree.c
 * @brief AST traversal, identifier generation, declaration, body, and rollback
 * emitters for Ahead-of-Time C89 UI schema ejection.
 */

/* clang-format off */
#include "ui_runtime_eject_internal.h"
#include <string.h>
#include <stdarg.h>
#include "c89stringutils_string_extras.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_eject_mock_format_fail = 0;
int g_eject_mock_copy_fail = 0;

ui_error_t ui_eject_mock_format(char *dest, size_t dest_size, const char *fmt,
                                ...) {
  va_list args;
  if (g_eject_mock_format_fail != 0) {
    if (g_eject_mock_format_fail > 1) {
      g_eject_mock_format_fail--;
    } else {
      g_eject_mock_format_fail = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  va_start(args, fmt);
  c89stringutils_vsnprintf(dest, dest_size, fmt, args);
  va_end(args);
  return UI_ERROR_NONE;
}

ui_error_t ui_eject_mock_copy(char *dest, size_t dest_size, const char *src) {
  if (g_eject_mock_copy_fail != 0) {
    if (g_eject_mock_copy_fail > 1) {
      g_eject_mock_copy_fail--;
    } else {
      g_eject_mock_copy_fail = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_safe_string_copy(dest, dest_size, src);
}
#endif

/**
 * @brief Assigns variable names to AST nodes.
 * @param meta Pointer to node metadata.
 * @param id_num Unique identifier number.
 * @param node Pointer to AST node.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t init_node_meta(struct node_meta *meta, int id_num,
                                 const struct ui_runtime_node *node) {
  const char *prefix = "layout";
  ui_error_t rc;

  if (!meta || !node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  meta->id_num = id_num;
  if (strcmp(node->type, "ui_button_base") == 0) {
    prefix = "btn";
  } else if (strcmp(node->type, "ui_input_base") == 0) {
    prefix = "input";
  } else if (strcmp(node->type, "ui_card_base") == 0) {
    prefix = "card";
  } else if (strcmp(node->type, "ui_checkbox_base") == 0) {
    prefix = "chk";
  } else if (strcmp(node->type, "ui_label_base") == 0) {
    prefix = "lbl";
  } else if (strcmp(node->type, "ui_slider_base") == 0) {
    prefix = "sld";
  }

  rc = UI_EJECT_SAFE_FORMAT(meta->inst_var, sizeof(meta->inst_var), "%s_%d",
                            prefix, id_num);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = UI_EJECT_SAFE_FORMAT(meta->comp_var, sizeof(meta->comp_var), "comp_%d",
                            id_num);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = UI_EJECT_SAFE_FORMAT(meta->dom_var, sizeof(meta->dom_var), "dom_%d",
                            id_num);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = UI_EJECT_SAFE_FORMAT(meta->cva_var, sizeof(meta->cva_var), "cva_%d",
                            id_num);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = UI_EJECT_SAFE_FORMAT(meta->ctrl_var, sizeof(meta->ctrl_var), "ctrl_%d",
                            id_num);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = UI_EJECT_SAFE_FORMAT(meta->sig_var, sizeof(meta->sig_var), "sig_%d",
                            id_num);
  if (rc != UI_ERROR_NONE)
    return rc;

  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t ui_test_eject_init_node_meta(struct node_meta *meta, int id_num,
                                        const struct ui_runtime_node *node) {
  return init_node_meta(meta, id_num, node);
}
#endif

int tree_has_ui_eject_input_cva(const struct ui_runtime_node *node) {
  const struct ui_runtime_binding *b;
  const struct ui_runtime_node *child;

  if (strcmp(node->type, "ui_input_base") == 0) {
    b = node->bindings;
    while (b) {
      if (b->type == UI_RUNTIME_BINDING_CVA) {
        return 1;
      }
      b = b->next;
    }
  }

  child = node->first_child;
  while (child) {
    if (tree_has_ui_eject_input_cva(child)) {
      return 1;
    }
    child = child->next_sibling;
  }
  return 0;
}

ui_error_t ui_eject_emit_declarations_recursive(
    struct emit_buffer *eb, const struct ui_runtime_node *node, int *counter) {
  struct node_meta meta;
  const struct ui_runtime_node *child;
  ui_error_t rc;

  (*counter)++;
  rc = init_node_meta(&meta, *counter, node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (strcmp(node->type, "ui_button_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  struct ui_button_base *%s = NULL;\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_component *%s = NULL;\n",
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_input_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  struct ui_input_base *%s = NULL;\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_component *%s = NULL;\n",
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_control_value_accessor %s;\n",
                              meta.cva_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  ui_form_control_t *%s = NULL;\n",
                              meta.ctrl_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_card_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  struct ui_card_base *%s = NULL;\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_component *%s = NULL;\n",
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_checkbox_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  struct ui_checkbox_base *%s = NULL;\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_component *%s = NULL;\n",
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_label_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  struct ui_label_base *%s = NULL;\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_component *%s = NULL;\n",
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_slider_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  struct ui_slider_base *%s = NULL;\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_component *%s = NULL;\n",
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  struct ui_control_value_accessor %s;\n",
                              meta.cva_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  rc = ui_eject_emit_printf(eb, "  struct ui_dom_node *%s = NULL;\n",
                            meta.dom_var);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (node->bindings) {
    rc = ui_eject_emit_printf(eb, "  struct ui_signal *%s = NULL;\n",
                              meta.sig_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  if (node->validators) {
    rc = ui_eject_emit_printf(eb, "  ui_validator_fn val_fn_%d = NULL;\n",
                              *counter);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  child = node->first_child;
  while (child) {
    rc = ui_eject_emit_declarations_recursive(eb, child, counter);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    child = child->next_sibling;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_eject_emit_body_recursive(struct emit_buffer *eb,
                                        const struct ui_runtime_node *node,
                                        const char *parent_dom_var,
                                        int *counter, char *out_dom_var,
                                        size_t out_dom_var_size) {
  struct node_meta meta;
  const struct ui_runtime_prop *p;
  const struct ui_runtime_binding *b;
  const struct ui_runtime_validator_def *v;
  const struct ui_runtime_node *child;
  ui_error_t rc;

  (*counter)++;
  rc = init_node_meta(&meta, *counter, node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = UI_EJECT_SAFE_COPY(out_dom_var, out_dom_var_size, meta.dom_var);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Instantiation */
  if (strcmp(node->type, "ui_button_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_button_base_create(&%s);\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb,
                              "  rc = ui_button_base_get_component(%s, &%s);\n",
                              meta.inst_var, meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  %s = %s->shadow_root;\n", meta.dom_var,
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_input_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_input_base_create(&%s);\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb,
                              "  rc = ui_input_base_get_component(%s, &%s);\n",
                              meta.inst_var, meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  %s = %s->shadow_root;\n", meta.dom_var,
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_card_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_card_base_create(&%s);\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb,
                              "  rc = ui_card_base_get_component(%s, &%s);\n",
                              meta.inst_var, meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  %s = %s->shadow_root;\n", meta.dom_var,
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_checkbox_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_checkbox_base_create(&%s);\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(
        eb, "  rc = ui_checkbox_base_get_component(%s, &%s);\n", meta.inst_var,
        meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  %s = %s->shadow_root;\n", meta.dom_var,
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_label_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_label_base_create(&%s);\n",
                              meta.inst_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb,
                              "  rc = ui_label_base_get_component(%s, &%s);\n",
                              meta.inst_var, meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  %s = %s->shadow_root;\n", meta.dom_var,
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (strcmp(node->type, "ui_slider_base") == 0) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_slider_base_create(&%s, &%s);\n",
                              meta.inst_var, meta.cva_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb,
                              "  rc = ui_slider_base_get_component(%s, &%s);\n",
                              meta.inst_var, meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  %s = %s->shadow_root;\n", meta.dom_var,
                              meta.comp_var);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else {
    /* Layout primitives */
    const char *layout_style = "display: block;";
    if (strcmp(node->type, "row") == 0) {
      layout_style = "display: flex; flex-direction: row;";
    } else if (strcmp(node->type, "column") == 0) {
      layout_style = "display: flex; flex-direction: column;";
    } else if (strcmp(node->type, "grid") == 0) {
      layout_style = "display: grid;";
    }

    rc = ui_eject_emit_printf(
        eb, "  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &%s);\n",
        meta.dom_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(
        eb, "  rc = ui_dom_node_set_tag_name(%s, \"div\");\n", meta.dom_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(
        eb, "  rc = ui_dom_node_set_attribute(%s, \"style\", \"%s\");\n",
        meta.dom_var, layout_style);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  if (node->id) {
    rc = ui_eject_emit_printf(
        eb, "  rc = ui_dom_node_set_attribute(%s, \"id\", \"%s\");\n",
        meta.dom_var, node->id);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  /* Properties */
  p = node->props;
  while (p) {
    if (strcmp(node->type, "ui_button_base") == 0) {
      if (strcmp(p->key, "text") == 0) {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_button_base_set_text(%s, \"%s\");\n", meta.inst_var,
            p->val);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      } else {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_dom_node_set_attribute(%s, \"%s\", \"%s\");\n",
            meta.dom_var, p->key, p->val);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      }
    } else if (strcmp(node->type, "ui_input_base") == 0) {
      if (strcmp(p->key, "placeholder") == 0) {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_input_base_set_placeholder(%s, \"%s\");\n",
            meta.inst_var, p->val);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      } else {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_dom_node_set_attribute(%s, \"%s\", \"%s\");\n",
            meta.dom_var, p->key, p->val);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      }
    } else if (strcmp(node->type, "ui_card_base") == 0) {
      if (strcmp(p->key, "title") == 0) {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_card_base_set_title(%s, \"%s\");\n", meta.inst_var,
            p->val);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      } else {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_dom_node_set_attribute(%s, \"%s\", \"%s\");\n",
            meta.dom_var, p->key, p->val);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      }
    } else {
      rc = ui_eject_emit_printf(
          eb, "  rc = ui_dom_node_set_attribute(%s, \"%s\", \"%s\");\n",
          meta.dom_var, p->key, p->val);
      if (rc != UI_ERROR_NONE)
        return rc;
      rc = ui_eject_emit_printf(eb,
                                "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
      if (rc != UI_ERROR_NONE)
        return rc;
    }
    p = p->next;
  }

  /* Bindings */
  b = node->bindings;
  while (b) {
    if (b->type == UI_RUNTIME_BINDING_CVA) {
      if (strcmp(node->type, "ui_input_base") == 0) {
        rc =
            ui_eject_emit_printf(eb, "  rc = ui_input_base_get_cva(%s, &%s);\n",
                                 meta.inst_var, meta.cva_var);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;

        rc = ui_eject_emit_printf(
            eb,
            "  rc = ui_dynamic_context_resolve_form_control(ctx, "
            "\"%s\", &%s);\n",
            b->source_path, meta.ctrl_var);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;

        rc = ui_eject_emit_printf(eb,
                                  "  rc = ui_form_control_bind_cva(%s, &%s);\n",
                                  meta.ctrl_var, meta.cva_var);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;

        /* Validators */
        v = node->validators;
        while (v) {
          if (v->type == UI_RUNTIME_VALIDATOR_REQUIRED) {
            rc = ui_eject_emit_printf(
                eb, "  rc = ui_validators_required(&val_fn_%d);\n",
                meta.id_num);
            if (rc != UI_ERROR_NONE)
              return rc;
            rc = ui_eject_emit_printf(
                eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
            if (rc != UI_ERROR_NONE)
              return rc;
            rc = ui_eject_emit_printf(
                eb,
                "  rc = ui_form_control_add_validator(%s, val_fn_%d, NULL);\n",
                meta.ctrl_var, meta.id_num);
            if (rc != UI_ERROR_NONE)
              return rc;
            rc = ui_eject_emit_printf(
                eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
            if (rc != UI_ERROR_NONE)
              return rc;
          } else if (v->type == UI_RUNTIME_VALIDATOR_PATTERN) {
            if (v->param) {
              rc = ui_eject_emit_printf(
                  eb, "  rc = ui_validators_pattern(&val_fn_%d);\n",
                  meta.id_num);
              if (rc != UI_ERROR_NONE)
                return rc;
              rc = ui_eject_emit_printf(
                  eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
              if (rc != UI_ERROR_NONE)
                return rc;
              rc = ui_eject_emit_printf(eb,
                                        "  rc = ui_form_control_add_validator("
                                        "%s, val_fn_%d, (void *)\"%s\");\n",
                                        meta.ctrl_var, meta.id_num, v->param);
              if (rc != UI_ERROR_NONE)
                return rc;
              rc = ui_eject_emit_printf(
                  eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
              if (rc != UI_ERROR_NONE)
                return rc;
            }
          }
          v = v->next;
        }
      }
    } else if (b->type == UI_RUNTIME_BINDING_TEXT) {
      rc = ui_eject_emit_printf(eb,
                                "  rc = ui_dynamic_context_resolve_signal(ctx, "
                                "app_state, \"%s\", &%s);\n",
                                b->source_path, meta.sig_var);
      if (rc != UI_ERROR_NONE)
        return rc;
      rc = ui_eject_emit_printf(eb,
                                "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
      if (rc != UI_ERROR_NONE)
        return rc;

      if (strcmp(node->type, "ui_button_base") == 0) {
        rc = ui_eject_emit_printf(eb,
                                  "  rc = ui_button_base_bind_text(%s, %s);\n",
                                  meta.inst_var, meta.sig_var);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      }
    } else if (b->type == UI_RUNTIME_BINDING_DISABLED) {
      rc = ui_eject_emit_printf(eb,
                                "  rc = ui_dynamic_context_resolve_signal(ctx, "
                                "app_state, \"%s\", &%s);\n",
                                b->source_path, meta.sig_var);
      if (rc != UI_ERROR_NONE)
        return rc;
      rc = ui_eject_emit_printf(eb,
                                "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
      if (rc != UI_ERROR_NONE)
        return rc;

      if (strcmp(node->type, "ui_button_base") == 0) {
        rc = ui_eject_emit_printf(
            eb, "  rc = ui_button_base_bind_disabled(%s, %s);\n", meta.inst_var,
            meta.sig_var);
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_eject_emit_printf(eb,
                                  "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
        if (rc != UI_ERROR_NONE)
          return rc;
      }
    }

    b = b->next;
  }

  /* Append to parent DOM node */
  if (parent_dom_var) {
    rc = ui_eject_emit_printf(eb, "  rc = ui_dom_node_append_child(%s, %s);\n",
                              parent_dom_var, meta.dom_var);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_eject_emit_printf(eb, "  if (rc != UI_ERROR_NONE) goto cleanup;\n");
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  /* Recurse on children */
  child = node->first_child;
  while (child) {
    char child_dom_var[64];
    rc = ui_eject_emit_body_recursive(eb, child, meta.dom_var, counter,
                                      child_dom_var, sizeof(child_dom_var));
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    child = child->next_sibling;
  }

  return UI_ERROR_NONE;
}

ui_error_t ui_eject_emit_cleanup_recursive(struct emit_buffer *eb,
                                           const struct ui_runtime_node *node,
                                           const char *func_name,
                                           int *counter) {
  struct node_meta meta;
  const struct ui_runtime_node *child;
  const struct ui_runtime_binding *b;
  const char *destroy_fn = NULL;
  int has_input_cva = 0;
  ui_error_t rc;

  (*counter)++;
  rc = init_node_meta(&meta, *counter, node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  child = node->first_child;
  while (child) {
    rc = ui_eject_emit_cleanup_recursive(eb, child, func_name, counter);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    child = child->next_sibling;
  }

  if (strcmp(node->type, "ui_button_base") == 0) {
    destroy_fn = "ui_button_base_destroy";
  } else if (strcmp(node->type, "ui_input_base") == 0) {
    destroy_fn = "ui_input_base_destroy";
    b = node->bindings;
    while (b) {
      if (b->type == UI_RUNTIME_BINDING_CVA) {
        has_input_cva = 1;
        break;
      }
      b = b->next;
    }
  } else if (strcmp(node->type, "ui_card_base") == 0) {
    destroy_fn = "ui_card_base_destroy";
  } else if (strcmp(node->type, "ui_checkbox_base") == 0) {
    destroy_fn = "ui_checkbox_base_destroy";
  } else if (strcmp(node->type, "ui_label_base") == 0) {
    destroy_fn = "ui_label_base_destroy";
  } else if (strcmp(node->type, "ui_slider_base") == 0) {
    destroy_fn = "ui_slider_base_destroy";
  }

  if (has_input_cva) {
    rc = ui_eject_emit_printf(
        eb,
        "    if (%s) {\n"
        "      rc = ui_error_coalesce_destroy(rc, %s_unbind_cva_destroy(%s));\n"
        "    }\n",
        meta.ctrl_var, func_name, meta.ctrl_var);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  rc = ui_eject_emit_printf(
      eb,
      "    if (%s && %s->parent) {\n"
      "      rc = ui_error_coalesce_destroy(\n"
      "          rc, %s_detach_node_destroy(%s->parent, %s));\n"
      "    }\n",
      meta.dom_var, meta.dom_var, func_name, meta.dom_var, meta.dom_var);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (destroy_fn) {
    rc = ui_eject_emit_printf(
        eb,
        "    if (%s) {\n"
        "      rc = ui_error_coalesce_destroy(rc, %s(%s));\n"
        "    }\n",
        meta.inst_var, destroy_fn, meta.inst_var);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  } else {
    rc = ui_eject_emit_printf(
        eb,
        "    if (%s) {\n"
        "      rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(%s));\n"
        "    }\n",
        meta.dom_var, meta.dom_var);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return UI_ERROR_NONE;
}
