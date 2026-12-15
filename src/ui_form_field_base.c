/**
 * @file ui_form_field_base.c
 * @brief Implementation of the base form field widget.
 */

/* clang-format off */
#include "ui_form_field_base.h"
#include "ui_internal_mem.h"
#include "ui_css_parser.h"
#include "ui_effect.h"
#include "ui_form_control.h"
#include "ui_signal.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Countdown fault-injection selector for form field tests. */
int g_form_field_mock_fail = -1;
/** @brief Fault-injection flag for ui_form_control_get_errors_signal. */
int g_form_field_mock_err_sig_fail = 0;

/**
 * @brief Fault-injection wrapper for ui_dom_node_append_child.
 * @param[in,out] parent Parent DOM node.
 * @param[in,out] child Child DOM node.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when mocked.
 */
static ui_error_t mock_dom_node_append_child(struct ui_dom_node *parent,
                                             struct ui_dom_node *child) {
  if (g_form_field_mock_fail == 0) {
    g_form_field_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_form_field_mock_fail > 0) {
    g_form_field_mock_fail--;
  }
  return (ui_dom_node_append_child)(parent, child);
}
#undef ui_dom_node_append_child
/** @cond */
#define ui_dom_node_append_child mock_dom_node_append_child
/** @endcond */

/**
 * @brief Fault-injection wrapper for ui_dom_node_remove_attribute.
 * @param[in,out] node Target DOM node.
 * @param[in] name Attribute name.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when mocked.
 */
static ui_error_t mock_dom_node_remove_attribute(struct ui_dom_node *node,
                                                 const char *name) {
  if (g_form_field_mock_fail == 0) {
    g_form_field_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_form_field_mock_fail > 0) {
    g_form_field_mock_fail--;
  }
  return (ui_dom_node_remove_attribute)(node, name);
}
#undef ui_dom_node_remove_attribute
/** @cond */
#define ui_dom_node_remove_attribute mock_dom_node_remove_attribute
/** @endcond */

/**
 * @brief Fault-injection wrapper for ui_component_set_default_style.
 * @param[in,out] component Target component.
 * @param[in,out] stylesheet Parsed stylesheet.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when mocked.
 */
static ui_error_t
mock_component_set_default_style(struct ui_component *component,
                                 struct ui_css_stylesheet *stylesheet) {
  if (g_form_field_mock_fail == 0) {
    g_form_field_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_form_field_mock_fail > 0) {
    g_form_field_mock_fail--;
  }
  return (ui_component_set_default_style)(component, stylesheet);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_component_set_default_style
/** @endcond */

/**
 * @brief Fault-injection wrapper for ui_form_control_get_errors_signal.
 * @param[in,out] control Form control instance.
 * @param[out] out_signal Output receiving errors signal.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when mocked.
 */
static ui_error_t
mock_form_control_get_errors_signal(ui_form_control_t *control,
                                    ui_signal_t **out_signal) {
  if (g_form_field_mock_err_sig_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_form_control_get_errors_signal)(control, out_signal);
}
#undef ui_form_control_get_errors_signal
/** @cond */
#define ui_form_control_get_errors_signal mock_form_control_get_errors_signal
/** @endcond */
#endif

/** @brief Default CSS stylesheet for form field base component */
static const char ui_form_field_base_default_css[] = {
    58,  104, 111, 115, 116, 32,  123, 32,  100, 105, 115, 112, 108, 97,  121,
    58,  32,  98,  108, 111, 99,  107, 59,  32,  112, 111, 115, 105, 116, 105,
    111, 110, 58,  32,  114, 101, 108, 97,  116, 105, 118, 101, 59,  32,  125,
    32,  46,  119, 114, 97,  112, 112, 101, 114, 32,  123, 32,  100, 105, 115,
    112, 108, 97,  121, 58,  32,  102, 108, 101, 120, 59,  32,  97,  108, 105,
    103, 110, 45,  105, 116, 101, 109, 115, 58,  32,  99,  101, 110, 116, 101,
    114, 59,  32,  98,  111, 114, 100, 101, 114, 45,  98,  111, 116, 116, 111,
    109, 58,  32,  49,  112, 120, 32,  115, 111, 108, 105, 100, 32,  118, 97,
    114, 40,  45,  45,  102, 111, 114, 109, 45,  102, 105, 101, 108, 100, 45,
    98,  111, 114, 100, 101, 114, 44,  32,  35,  99,  99,  99,  41,  59,  32,
    125, 32,  46,  102, 111, 99,  117, 115, 101, 100, 32,  46,  119, 114, 97,
    112, 112, 101, 114, 32,  123, 32,  98,  111, 114, 100, 101, 114, 45,  98,
    111, 116, 116, 111, 109, 45,  99,  111, 108, 111, 114, 58,  32,  118, 97,
    114, 40,  45,  45,  102, 111, 114, 109, 45,  102, 105, 101, 108, 100, 45,
    102, 111, 99,  117, 115, 45,  99,  111, 108, 111, 114, 44,  32,  35,  48,
    48,  102, 41,  59,  32,  125, 32,  46,  101, 114, 114, 111, 114, 32,  46,
    119, 114, 97,  112, 112, 101, 114, 32,  123, 32,  98,  111, 114, 100, 101,
    114, 45,  98,  111, 116, 116, 111, 109, 45,  99,  111, 108, 111, 114, 58,
    32,  118, 97,  114, 40,  45,  45,  102, 111, 114, 109, 45,  102, 105, 101,
    108, 100, 45,  101, 114, 114, 111, 114, 45,  99,  111, 108, 111, 114, 44,
    32,  35,  102, 48,  48,  41,  59,  32,  125, 32,  46,  108, 97,  98,  101,
    108, 32,  123, 32,  112, 111, 115, 105, 116, 105, 111, 110, 58,  32,  97,
    98,  115, 111, 108, 117, 116, 101, 59,  32,  116, 114, 97,  110, 115, 105,
    116, 105, 111, 110, 58,  32,  97,  108, 108, 32,  48,  46,  50,  115, 32,
    101, 97,  115, 101, 59,  32,  99,  111, 108, 111, 114, 58,  32,  118, 97,
    114, 40,  45,  45,  102, 111, 114, 109, 45,  102, 105, 101, 108, 100, 45,
    108, 97,  98,  101, 108, 45,  99,  111, 108, 111, 114, 44,  32,  35,  57,
    57,  57,  41,  59,  32,  125, 32,  46,  102, 108, 111, 97,  116, 101, 100,
    32,  46,  108, 97,  98,  101, 108, 32,  123, 32,  116, 114, 97,  110, 115,
    102, 111, 114, 109, 58,  32,  116, 114, 97,  110, 115, 108, 97,  116, 101,
    89,  40,  45,  49,  48,  48,  37,  41,  32,  115, 99,  97,  108, 101, 40,
    48,  46,  55,  53,  41,  59,  32,  125, 32,  46,  115, 117, 98,  115, 99,
    114, 105, 112, 116, 32,  123, 32,  102, 111, 110, 116, 45,  115, 105, 122,
    101, 58,  32,  48,  46,  55,  53,  101, 109, 59,  32,  109, 97,  114, 103,
    105, 110, 45,  116, 111, 112, 58,  32,  52,  112, 120, 59,  32,  125, 32,
    46,  104, 105, 110, 116, 32,  123, 32,  99,  111, 108, 111, 114, 58,  32,
    118, 97,  114, 40,  45,  45,  102, 111, 114, 109, 45,  102, 105, 101, 108,
    100, 45,  104, 105, 110, 116, 45,  99,  111, 108, 111, 114, 44,  32,  35,
    54,  54,  54,  41,  59,  32,  125, 32,  46,  101, 114, 114, 111, 114, 45,
    116, 101, 120, 116, 32,  123, 32,  99,  111, 108, 111, 114, 58,  32,  118,
    97,  114, 40,  45,  45,  102, 111, 114, 109, 45,  102, 105, 101, 108, 100,
    45,  101, 114, 114, 111, 114, 45,  99,  111, 108, 111, 114, 44,  32,  35,
    102, 48,  48,  41,  59,  32,  125, 0};

/**
 * @struct ui_form_field_base
 * @brief State and DOM structure for a form field base component.
 */
struct ui_form_field_base {
  struct ui_component *component; /**< component */

  char *label_text; /**< label_text */
  char *hint_text;  /**< hint_text */
  char *error_text; /**< error_text */

  struct ui_dom_node *root_node;         /**< root_node */
  struct ui_dom_node *wrapper_node;      /**< wrapper_node */
  struct ui_dom_node *label_node;        /**< label_node */
  struct ui_dom_node *control_container; /**< control_container */
  struct ui_dom_node *prefix_container;  /**< prefix_container */
  struct ui_dom_node *suffix_container;  /**< suffix_container */
  struct ui_dom_node *subscript_node;    /**< subscript_node */
  struct ui_dom_node *hint_node;         /**< hint_node */
  struct ui_dom_node *error_node;        /**< error_node */

  struct ui_component *control; /**< control */
  struct ui_component *prefix;  /**< prefix */
  struct ui_component *suffix;  /**< suffix */

  int is_focused; /**< is_focused */
  int has_value;  /**< has_value */

  struct ui_arena *binding_arena;         /**< binding_arena */
  ui_effect_t *binding_effect;            /**< binding_effect */
  struct field_effect_data *binding_data; /**< binding_data */
  struct ui_signal *data_signal;          /**< data_signal */
};

/**
 * @brief Updates the DOM nodes based on the current field state.
 * @param[in,out] field The form field.
 * @return UI_ERROR_NONE on success.
 */

static ui_error_t update_dom_state(struct ui_form_field_base *field) {
  int should_float;
  ui_error_t rc = UI_ERROR_NONE;

  should_float = field->is_focused || field->has_value;

  if (should_float) {
    rc = ui_dom_node_set_attribute(field->root_node, "class", "floated");
    if (rc != UI_ERROR_NONE)
      goto cleanup;
  } else {
    rc = ui_dom_node_remove_attribute(field->root_node, "class");
    if (rc != UI_ERROR_NONE)
      goto cleanup;
  }

  if (field->error_text && field->error_text[0] != '\0') {
    rc = ui_dom_node_set_attribute(field->root_node, "data-error", "true");
    if (rc != UI_ERROR_NONE)
      goto cleanup;
  } else {
    rc = ui_dom_node_remove_attribute(field->root_node, "data-error");
    if (rc != UI_ERROR_NONE)
      goto cleanup;
  }

  rc = ui_dom_node_set_text_content(field->label_node->first_child,
                                    field->label_text ? field->label_text : "");
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_set_text_content(field->hint_node->first_child,
                                    field->hint_text ? field->hint_text : "");
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_set_text_content(field->error_node->first_child,
                                    field->error_text ? field->error_text : "");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  return UI_ERROR_NONE;

cleanup:
  return rc;
}

/**
 * @brief Destroys a DOM node if it is non-NULL and has no parent attached.
 * @param[in,out] node Candidate orphan DOM node.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t form_field_orphan_node_destroy(struct ui_dom_node *node) {
  if (node && node->parent == NULL) {
    return ui_dom_node_destroy(node);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Creates a new form field base component.
 * @param[out] out_field Pointer to store the created component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_create(struct ui_form_field_base **out_field) {
  struct ui_form_field_base *field = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_css_stylesheet *default_style = NULL;
  struct ui_dom_node *text_node = NULL;

  if (!out_field)
    return UI_ERROR_INVALID_ARGUMENT;

  field = (struct ui_form_field_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_form_field_base));
  if (!field)
    return UI_ERROR_OUT_OF_MEMORY;

  memset(field, 0, sizeof(struct ui_form_field_base));

  rc = ui_component_create(&field->component);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->root_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->root_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->wrapper_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->wrapper_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->wrapper_node, "class", "wrapper");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->root_node, field->wrapper_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->prefix_container);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->prefix_container, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->prefix_container, "class", "prefix");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->wrapper_node, field->prefix_container);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->control_container);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->control_container, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->control_container, "class",
                                 "control-container");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->wrapper_node, field->control_container);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->suffix_container);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->suffix_container, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->suffix_container, "class", "suffix");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->wrapper_node, field->suffix_container);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->label_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->label_node, "label");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->label_node, "class", "label");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->label_node, text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  text_node = NULL;
  rc = ui_dom_node_append_child(field->wrapper_node, field->label_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->subscript_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->subscript_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->subscript_node, "class", "subscript");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->root_node, field->subscript_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->hint_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->hint_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->hint_node, "class", "hint");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->hint_node, text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  text_node = NULL;
  rc = ui_dom_node_append_child(field->subscript_node, field->hint_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &field->error_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(field->error_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(field->error_node, "class", "error-text");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(field->error_node, text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  text_node = NULL;
  rc = ui_dom_node_append_child(field->subscript_node, field->error_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_css_parse_stylesheet(ui_form_field_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_component_set_default_style(field->component, default_style);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  default_style = NULL;

  field->component->shadow_root = field->root_node;

  *out_field = field;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  rc = ui_error_coalesce_destroy(rc, form_field_orphan_node_destroy(text_node));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->error_node));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->hint_node));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->subscript_node));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->label_node));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->suffix_container));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->control_container));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->prefix_container));
  rc = ui_error_coalesce_destroy(
      rc, form_field_orphan_node_destroy(field->wrapper_node));
  if (field->root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(field->root_node));
  }
  if (field->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(field->component));
  }
  C_MULTIPLATFORM_FREE(field);
  return rc;
}

/**
 * @brief Destroys a form field base component.
 * @param[in,out] field The component to destroy.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_destroy(struct ui_form_field_base *field) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!field)
    return UI_ERROR_NONE;
  field->prefix = NULL;
  field->suffix = NULL;
  field->control = NULL;
  if (field->binding_effect) {
    rc =
        ui_error_coalesce_destroy(rc, ui_effect_destroy(field->binding_effect));
  }
  if (field->binding_arena) {
    rc = ui_error_coalesce_destroy(rc, ui_arena_destroy(field->binding_arena));
  }
  if (field->label_text)
    C_MULTIPLATFORM_FREE(field->label_text);
  if (field->hint_text)
    C_MULTIPLATFORM_FREE(field->hint_text);
  if (field->error_text)
    C_MULTIPLATFORM_FREE(field->error_text);
  if (field->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(field->component));
  }
  C_MULTIPLATFORM_FREE(field);
  return rc;
}

/**
 * @brief Sets the label text for the form field.
 * @param[in,out] field The form field.
 * @param[in] label The label text.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_label(struct ui_form_field_base *field,
                                        const char *label) {
  char *new_label = NULL;
  char *old_label = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;

  if (label) {
    rc = ((new_label = C_MULTIPLATFORM_STRDUP(label)) ? UI_ERROR_NONE
                                                      : UI_ERROR_OUT_OF_MEMORY);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  old_label = field->label_text;
  field->label_text = new_label;
  rc = update_dom_state(field);
  if (rc != UI_ERROR_NONE) {
    field->label_text = old_label;
    if (new_label) {
      C_MULTIPLATFORM_FREE(new_label);
    }
    return rc;
  }

  if (old_label)
    C_MULTIPLATFORM_FREE(old_label);
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the hint text for the form field.
 * @param[in,out] field The form field.
 * @param[in] hint The hint text.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_hint(struct ui_form_field_base *field,
                                       const char *hint) {
  char *new_hint = NULL;
  char *old_hint = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;

  if (hint) {
    rc = ((new_hint = C_MULTIPLATFORM_STRDUP(hint)) ? UI_ERROR_NONE
                                                    : UI_ERROR_OUT_OF_MEMORY);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  old_hint = field->hint_text;
  field->hint_text = new_hint;
  rc = update_dom_state(field);
  if (rc != UI_ERROR_NONE) {
    field->hint_text = old_hint;
    if (new_hint) {
      C_MULTIPLATFORM_FREE(new_hint);
    }
    return rc;
  }

  if (old_hint)
    C_MULTIPLATFORM_FREE(old_hint);
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the error message for the form field.
 * @param[in,out] field The form field.
 * @param[in] error_msg The error message.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_error(struct ui_form_field_base *field,
                                        const char *error_msg) {
  char *new_err = NULL;
  char *old_err = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;

  if (error_msg) {
    rc = ((new_err = C_MULTIPLATFORM_STRDUP(error_msg))
              ? UI_ERROR_NONE
              : UI_ERROR_OUT_OF_MEMORY);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  old_err = field->error_text;
  field->error_text = new_err;
  rc = update_dom_state(field);
  if (rc != UI_ERROR_NONE) {
    field->error_text = old_err;
    if (new_err) {
      C_MULTIPLATFORM_FREE(new_err);
    }
    return rc;
  }

  if (old_err)
    C_MULTIPLATFORM_FREE(old_err);
  return UI_ERROR_NONE;
}

/**
 * @brief Mounts a prefix component within the form field.
 * @param[in,out] field The form field.
 * @param[in,out] prefix The prefix component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_prefix(struct ui_form_field_base *field,
                                         struct ui_component *prefix) {
  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;
  field->prefix = prefix;
  if (prefix) {
    return ui_component_mount(prefix, field->prefix_container);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Mounts a suffix component within the form field.
 * @param[in,out] field The form field.
 * @param[in,out] suffix The suffix component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_suffix(struct ui_form_field_base *field,
                                         struct ui_component *suffix) {
  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;
  field->suffix = suffix;
  if (suffix) {
    return ui_component_mount(suffix, field->suffix_container);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Mounts a control component within the form field.
 * @param[in,out] field The form field.
 * @param[in,out] control The control component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_control(struct ui_form_field_base *field,
                                          struct ui_component *control) {
  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;
  field->control = control;
  if (control) {
    return ui_component_mount(control, field->control_container);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the focused visual state of the form field.
 * @param[in,out] field The form field.
 * @param[in] is_focused Non-zero if focused.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_focused(struct ui_form_field_base *field,
                                          int is_focused) {
  ui_error_t rc;
  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;
  field->is_focused = is_focused;
  rc = update_dom_state(field);
  if (rc != UI_ERROR_NONE)
    return rc;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets whether the form field has a value (for styling labels).
 * @param[in,out] field The form field.
 * @param[in] has_value Non-zero if a value is present.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_set_has_value(struct ui_form_field_base *field,
                                            int has_value) {
  ui_error_t rc;
  if (!field)
    return UI_ERROR_INVALID_ARGUMENT;
  field->has_value = has_value;
  rc = update_dom_state(field);
  if (rc != UI_ERROR_NONE)
    return rc;
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the underlying generic component for the form field.
 * @param[in,out] field The form field.
 * @param[out] out_component Pointer to store the component.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_form_field_base_get_component(struct ui_form_field_base *field,
                                 struct ui_component **out_component) {
  if (!field || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = field->component;
  return UI_ERROR_NONE;
}

/* @brief field_effect_data
 */
/**
 * @struct field_effect_data
 * @brief Data context for field reactive effects.
 */
struct field_effect_data {
  struct ui_form_field_base *field; /**< field */
  ui_signal_t *errors_signal;       /**< errors_signal */
};

/**
 * @brief Effect runner for syncing errors to the field.
 * @param[in,out] user_data Pointer to field effect data.
 * @return UI_ERROR_NONE on success.
 */

static ui_error_t error_effect_runner(void *user_data) {
  struct field_effect_data *data = (struct field_effect_data *)user_data;
  union ui_signal_payload val;
  ui_error_t rc;
  val.ptr_val = NULL;

  rc = ui_signal_get(data->errors_signal, &val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_form_field_base_set_error(data->field, (const char *)val.ptr_val);
}

/**
 * @brief Binds a logical form control to this visual field base.
 * @param[in,out] field The visual form field.
 * @param[in,out] form_control The logical form control.
 * @param[in,out] reactor The reactor to handle state updates.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_form_field_base_bind_form_control(struct ui_form_field_base *field,
                                     struct ui_form_control *form_control,
                                     struct ui_reactor *reactor) {
  ui_signal_t *err_sig = NULL;
  struct field_effect_data *data = NULL;
  ui_effect_t *eff = NULL;
  struct ui_arena *arena = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!field || !form_control || !reactor)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = ui_form_control_get_errors_signal(form_control, &err_sig);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (field->binding_effect) {
    field->binding_data->errors_signal = err_sig;
    return UI_ERROR_NONE;
  }

  rc = ui_arena_create(8, &arena);
  if (rc != UI_ERROR_NONE)
    return rc;

  rc = ui_arena_alloc(arena, sizeof(*data), 8, (void **)&data);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  data->field = field;
  data->errors_signal = err_sig;

  rc = ui_effect_create(arena, error_effect_runner, data, reactor, &eff);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  field->binding_arena = arena;
  field->binding_effect = eff;
  field->binding_data = data;

  return UI_ERROR_NONE;

cleanup:
  if (arena) {
    rc = ui_error_coalesce_destroy(rc, ui_arena_destroy(arena));
  }
  return rc;
}

/**
 * @brief Binds arbitrary data to the form field.
 * @param[in,out] widget The form field.
 * @param[in,out] signal The data signal.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_form_field_base_bind_data(struct ui_form_field_base *widget,
                                        struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}
