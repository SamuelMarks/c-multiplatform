/**
 * @file ui_runtime_eject_c89.c
 * @brief Ahead-of-Time (AoT) C89 source and header file generator for UI Schema
 * ASTs.
 */

/* clang-format off */
#include "ui_runtime_eject_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include "c89stringutils_string_extras.h"
/* clang-format on */

ui_error_t ui_eject_emit_printf(struct emit_buffer *eb, const char *format,
                                ...) {
  va_list args;
  int written;
  size_t available;

  available = eb->capacity - eb->length;
  va_start(args, format);
#if defined(_MSC_VER)
  written =
      vsnprintf_s(eb->buf + eb->length, available, _TRUNCATE, format, args);
#else
  written =
      c89stringutils_vsnprintf(eb->buf + eb->length, available, format, args);
#endif
  va_end(args);

  if ((size_t)written >= available) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  eb->length += (size_t)written;
  return UI_ERROR_NONE;
}

ui_error_t ui_runtime_eject_tree_to_c_buffer(const struct ui_runtime_node *node,
                                             const char *func_name, char *c_buf,
                                             size_t c_buf_size, char *h_buf,
                                             size_t h_buf_size) {
  struct emit_buffer eb_h;
  struct emit_buffer eb_c;
  char upper_name[128];
  char root_dom_var[64];
  size_t i;
  int decl_counter = 0;
  int body_counter = 0;
  int cleanup_counter = 0;
  ui_error_t rc;

  if (!node || !func_name || !c_buf || !h_buf || c_buf_size == 0 ||
      h_buf_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Generate UPPER_CASE header guard name */
  rc = UI_EJECT_SAFE_COPY(upper_name, sizeof(upper_name), func_name);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  for (i = 0; upper_name[i] != '\0'; i++) {
    upper_name[i] = (char)toupper((unsigned char)upper_name[i]);
  }

  /* Emit Header (.h) */
  eb_h.buf = h_buf;
  eb_h.capacity = h_buf_size;
  eb_h.length = 0;
  h_buf[0] = '\0';

  rc = ui_eject_emit_printf(
      &eb_h,
      "/**\n * @file %s.h\n * @brief Ahead-of-Time generated UI "
      "definition.\n */\n\n",
      func_name);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "#ifndef %s_H\n#define %s_H\n\n", upper_name,
                            upper_name);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h,
                            "#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "/* clang-"
                                   "format off */\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "#include \"ui_error.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "#include \"ui_dom_node.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "#include \"ui_dynamic_context.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "#include \"ui_app_state_registry.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h, "/* clang-"
                                   "format on */\n\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_eject_emit_printf(&eb_h,
                            "/**\n * @brief Mounts the generated UI tree.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_h, " * @param parent_node The parent DOM node to attach to.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h,
                            " * @param ctx The scoped dynamic context.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h,
                            " * @param app_state The global state registry.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_h, " * @param out_root Pointer to receive the root DOM node.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_h, " * @return UI_ERROR_NONE on success, or error enum.\n */\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc =
      ui_eject_emit_printf(&eb_h, "extern C_MULTIPLATFORM_EXPORT ui_error_t\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_h, "%s_create(struct ui_dom_node *parent_node,\n", func_name);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h,
                            "          struct ui_dynamic_context *ctx,\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_h, "          struct ui_app_state_registry *app_state,\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_h,
                            "          struct ui_dom_node **out_root);\n\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_eject_emit_printf(
      &eb_h,
      "#ifdef __cplusplus\n}\n#endif /* __cplusplus */\n\n#endif /* %s_H */\n",
      upper_name);
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Emit Source (.c) */
  eb_c.buf = c_buf;
  eb_c.capacity = c_buf_size;
  eb_c.length = 0;
  c_buf[0] = '\0';

  rc = ui_eject_emit_printf(
      &eb_c,
      "/**\n * @file %s.c\n * @brief Ahead-of-Time generated UI "
      "implementation.\n */\n\n",
      func_name);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "/* clang-"
                                   "format off */\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"%s.h\"\n", func_name);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_button_base.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_input_base.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_card_base.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_checkbox_base.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_label_base.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_slider_base.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_form_validators.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include \"ui_form_control.h\"\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "#include <stddef.h>\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "/* clang-"
                                   "format on */\n\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_eject_emit_printf(
      &eb_c,
      "/**\n"
      " * @brief Detaches a child DOM node during generated error rollback.\n"
      " * @param parent Parent DOM node.\n"
      " * @param child Child DOM node to remove.\n"
      " * @return UI_ERROR_NONE on success, or error code.\n"
      " */\n"
      "static ui_error_t %s_detach_node_destroy(struct ui_dom_node *parent,\n"
      "                                         struct ui_dom_node *child) {\n"
      "  return ui_dom_node_remove_child(parent, child);\n"
      "}\n\n",
      func_name);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (tree_has_ui_eject_input_cva(node)) {
    rc = ui_eject_emit_printf(
        &eb_c,
        "/**\n"
        " * @brief Unbinds a form control CVA during generated error "
        "rollback.\n"
        " * @param ctrl Form control to unbind.\n"
        " * @return UI_ERROR_NONE on success, or error code.\n"
        " */\n"
        "static ui_error_t %s_unbind_cva_destroy(ui_form_control_t *ctrl) {\n"
        "  return ui_form_control_bind_cfc_cva(ctrl, NULL);\n"
        "}\n\n",
        func_name);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  rc = ui_eject_emit_printf(&eb_c,
                            "/**\n * @brief Mounts the generated UI tree.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c,
                            " * @param parent_node Parameter parent_node.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, " * @param ctx Parameter ctx.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc =
      ui_eject_emit_printf(&eb_c, " * @param app_state Parameter app_state.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, " * @param out_root Parameter out_root.\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c,
                            " * @return UI_ERROR_NONE on success.\n */\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_c, "ui_error_t %s_create(struct ui_dom_node *parent_node,\n",
      func_name);
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_c, "                     struct ui_dynamic_context *ctx,\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_c, "                     struct ui_app_state_registry *app_state,\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(
      &eb_c, "                     struct ui_dom_node **out_root) {\n");
  if (rc != UI_ERROR_NONE)
    return rc;
  rc = ui_eject_emit_printf(&eb_c, "  ui_error_t rc = UI_ERROR_NONE;\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Declarations at top of function */
  rc = ui_eject_emit_declarations_recursive(&eb_c, node, &decl_counter);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_eject_emit_printf(
      &eb_c,
      "\n  if (!out_root) {\n    return UI_ERROR_INVALID_ARGUMENT;\n  }\n\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Body execution */
  rc = ui_eject_emit_body_recursive(&eb_c, node, NULL, &body_counter,
                                    root_dom_var, sizeof(root_dom_var));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Mount to parent if provided */
  rc = ui_eject_emit_printf(
      &eb_c,
      "  if (parent_node && %s) {\n"
      "    rc = ui_dom_node_append_child(parent_node, %s);\n"
      "    if (rc != UI_ERROR_NONE) goto cleanup;\n"
      "  }\n\n",
      root_dom_var, root_dom_var);
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_eject_emit_printf(&eb_c, "  *out_root = %s;\n", root_dom_var);
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Cleanup block */
  rc =
      ui_eject_emit_printf(&eb_c, "\ncleanup:\n  if (rc != UI_ERROR_NONE) {\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  rc =
      ui_eject_emit_cleanup_recursive(&eb_c, node, func_name, &cleanup_counter);
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_eject_emit_printf(&eb_c, "  }\n  return rc;\n}\n");
  if (rc != UI_ERROR_NONE)
    return rc;

  return UI_ERROR_NONE;
}

ui_error_t ui_runtime_eject_to_c(const struct ui_runtime_app_manifest *manifest,
                                 const char *func_name,
                                 const char *output_c_path,
                                 const char *output_h_path) {
  if (!manifest || !manifest->routes || !manifest->routes->root_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_runtime_eject_node_to_c(manifest->routes->root_node, func_name,
                                    output_c_path, output_h_path);
}

ui_error_t ui_runtime_eject_node_to_c(const struct ui_runtime_node *node,
                                      const char *func_name,
                                      const char *output_c_path,
                                      const char *output_h_path) {
  char *c_buf;
  char *h_buf;
  FILE *fc;
  FILE *fh;
  size_t c_size = 65536;
  size_t h_size = 16384;
  ui_error_t rc;

  if (!node || !func_name || !output_c_path || !output_h_path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  c_buf = (char *)C_MULTIPLATFORM_MALLOC(c_size);
  if (!c_buf) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  h_buf = (char *)C_MULTIPLATFORM_MALLOC(h_size);
  if (!h_buf) {
    C_MULTIPLATFORM_FREE(c_buf);
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = ui_runtime_eject_tree_to_c_buffer(node, func_name, c_buf, c_size, h_buf,
                                         h_size);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(c_buf);
    C_MULTIPLATFORM_FREE(h_buf);
    return rc;
  }

#if defined(_MSC_VER)
  if (fopen_s(&fc, output_c_path, "w") != 0 || !fc) {
    fc = NULL;
  }
#else
  fc = fopen(output_c_path, "w");
#endif
  if (!fc) {
    C_MULTIPLATFORM_FREE(c_buf);
    C_MULTIPLATFORM_FREE(h_buf);
    return UI_ERROR_UNKNOWN;
  }
  fputs(c_buf, fc);
  fclose(fc);

#if defined(_MSC_VER)
  if (fopen_s(&fh, output_h_path, "w") != 0 || !fh) {
    fh = NULL;
  }
#else
  fh = fopen(output_h_path, "w");
#endif
  if (!fh) {
    C_MULTIPLATFORM_FREE(c_buf);
    C_MULTIPLATFORM_FREE(h_buf);
    return UI_ERROR_UNKNOWN;
  }
  fputs(h_buf, fh);
  fclose(fh);

  C_MULTIPLATFORM_FREE(c_buf);
  C_MULTIPLATFORM_FREE(h_buf);
  return UI_ERROR_NONE;
}
