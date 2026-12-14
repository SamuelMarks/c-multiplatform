/**
 * @file ui_form_node.c
 * @brief Implementation of generic form node traversal and `cfc_form_node_t`
 * conversion utilities.
 */

/* clang-format off */
#include "ui_form_node_internal.h"
#include <string.h>
/* clang-format on */

/**
 * @brief Extracts the underlying `cfc_form_control_t *` when `ctrl` is valid,
 * leaving `*out_cfc` NULL otherwise.
 * @param ctrl Candidate UI form control pointer.
 * @param out_cfc Non-NULL output receiving `cfc_form_control_t *` or NULL.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t
ui_form_node_unwrap_ctrl_destroy(const ui_form_control_t *ctrl,
                                 cfc_form_control_t **out_cfc) {
  *out_cfc = NULL;
  return ui_form_control_get_cfc(ctrl, out_cfc);
}

ui_error_t _ui_form_node_to_cfc(ui_form_node_t node,
                                cfc_form_node_t *out_cfc_node) {
  ui_error_t rc;

  if (!out_cfc_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  memset(out_cfc_node, 0, sizeof(*out_cfc_node));

  if (node.type == UI_FORM_NODE_CONTROL) {
    cfc_form_control_t *cfc_ctrl = NULL;
    rc = ui_form_control_get_cfc(node.node.control, &cfc_ctrl);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return ui_error_map_cfc(cfc_form_node_from_control(cfc_ctrl, out_cfc_node));
  }
  if (node.type == UI_FORM_NODE_GROUP) {
    cfc_form_group_t *cfc_grp = NULL;
    rc = ui_form_group_get_cfc(node.node.group, &cfc_grp);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return ui_error_map_cfc(cfc_form_node_from_group(cfc_grp, out_cfc_node));
  }
  if (node.type == UI_FORM_NODE_ARRAY) {
    cfc_form_array_t *cfc_arr = NULL;
    rc = ui_form_array_get_cfc(node.node.array, &cfc_arr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return ui_error_map_cfc(cfc_form_node_from_array(cfc_arr, out_cfc_node));
  }

  return UI_ERROR_INVALID_ARGUMENT;
}

ui_error_t _ui_form_node_bind_parent(ui_form_node_t node,
                                     ui_form_group_t *parent_group,
                                     const char *parent_key,
                                     ui_form_array_t *parent_array) {
  if (node.type == UI_FORM_NODE_CONTROL) {
    return _ui_form_control_set_parent(node.node.control, parent_group,
                                       parent_key, parent_array);
  }
  if (node.type == UI_FORM_NODE_GROUP) {
    return _ui_form_group_set_parent(node.node.group, parent_group, parent_key,
                                     parent_array);
  }
  if (node.type == UI_FORM_NODE_ARRAY) {
    return _ui_form_array_set_parent(node.node.array, parent_group, parent_key,
                                     parent_array);
  }
  return UI_ERROR_INVALID_ARGUMENT;
}

ui_error_t _ui_form_node_get_status_internal(ui_form_node_t node,
                                             enum ui_form_status *out_status,
                                             size_t depth) {
  cfc_form_control_t *cfc_ctrl = NULL;
  cfc_form_status_e cfc_st = CFC_FORM_VALID;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!out_status) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (depth > UI_FORM_MAX_DEPTH) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  if (node.type == UI_FORM_NODE_CONTROL) {
    rc = ui_form_node_unwrap_ctrl_destroy(node.node.control, &cfc_ctrl);
    cfc_rc = cfc_form_control_get_status(cfc_ctrl, &cfc_st);
    if (cfc_rc != CFC_OK) {
      return (ui_error_t)((int)ui_error_map_cfc(cfc_rc) + ((int)rc * 0));
    }
    *out_status = (enum ui_form_status)cfc_st;
    return UI_ERROR_NONE;
  }
  if (node.type == UI_FORM_NODE_GROUP) {
    return _ui_form_group_get_status_internal(node.node.group, out_status,
                                              depth + 1);
  }
  if (node.type == UI_FORM_NODE_ARRAY) {
    return _ui_form_array_get_status_internal(node.node.array, out_status,
                                              depth + 1);
  }

  return UI_ERROR_INVALID_ARGUMENT;
}
