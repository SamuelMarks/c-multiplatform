/**
 * @file ui_form_builder.c
 * @brief Fluent builder utility constructing `cfc`-backed `ui_form_group_t`,
 * `ui_form_array_t`, and `ui_form_control_t` hierarchies.
 */

/* clang-format off */
#include <string.h>
#include "ui_form_builder.h"
#include "ui_form_node.h"
#include "ui_internal_mem.h"
/* clang-format on */

/** @def MAX_BUILDER_DEPTH
 * @brief Maximum nested group/array builder stack depth.
 */
#define MAX_BUILDER_DEPTH 32

/**
 * @struct ui_form_builder
 * @brief Context for fluently building hierarchical form structures.
 */
struct ui_form_builder {
  struct ui_arena *arena;          /**< Arena owning built form nodes */
  void *stack[MAX_BUILDER_DEPTH];  /**< Open group/array stack */
  int is_array[MAX_BUILDER_DEPTH]; /**< Non-zero when stack slot is an array */
  int depth;                       /**< Current open stack depth */
  ui_form_group_t *root_group;     /**< Root form group handle */
};

ui_error_t ui_form_builder_create(struct ui_arena *arena,
                                  ui_form_builder_t **out_builder) {
  ui_form_builder_t *builder = NULL;

  if (!arena || !out_builder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_builder = NULL;

  builder = (ui_form_builder_t *)C_MULTIPLATFORM_MALLOC(sizeof(*builder));
  if (!builder) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(builder, 0, sizeof(*builder));
  builder->arena = arena;
  *out_builder = builder;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_builder_group_start(ui_form_builder_t *builder,
                                       const char *name) {
  ui_form_group_t *group = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!builder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (builder->depth >= MAX_BUILDER_DEPTH) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  if (builder->depth == 0 && builder->root_group != NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_form_group_create(builder->arena, UI_SIGNAL_MODE_SINGLE_THREADED,
                            &group);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (builder->depth == 0) {
    builder->root_group = group;
  } else {
    ui_form_node_t node;
    memset(&node, 0, sizeof(node));
    node.type = UI_FORM_NODE_GROUP;
    node.node.group = group;
    if (builder->is_array[builder->depth - 1]) {
      rc = ui_form_array_push(
          (ui_form_array_t *)builder->stack[builder->depth - 1], node);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    } else {
      rc = ui_form_group_add_node(
          (ui_form_group_t *)builder->stack[builder->depth - 1], name, node);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
  }

  builder->stack[builder->depth] = group;
  builder->is_array[builder->depth] = 0;
  builder->depth += 1;
  group = NULL;

cleanup:
  if (group != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_form_group_destroy(group));
  }
  return rc;
}

ui_error_t ui_form_builder_group_end(ui_form_builder_t *builder) {
  if (!builder || builder->depth <= 0 ||
      builder->is_array[builder->depth - 1]) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  builder->depth -= 1;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_builder_array_start(ui_form_builder_t *builder,
                                       const char *name) {
  ui_form_array_t *arr = NULL;
  ui_form_node_t node;
  ui_error_t rc = UI_ERROR_NONE;

  if (!builder || builder->depth == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (builder->depth >= MAX_BUILDER_DEPTH) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = ui_form_array_create(builder->arena, UI_SIGNAL_MODE_SINGLE_THREADED,
                            &arr);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_ARRAY;
  node.node.array = arr;
  if (builder->is_array[builder->depth - 1]) {
    rc = ui_form_array_push(
        (ui_form_array_t *)builder->stack[builder->depth - 1], node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  } else {
    rc = ui_form_group_add_node(
        (ui_form_group_t *)builder->stack[builder->depth - 1], name, node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  builder->stack[builder->depth] = arr;
  builder->is_array[builder->depth] = 1;
  builder->depth += 1;
  arr = NULL;

cleanup:
  if (arr != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_form_array_destroy(arr));
  }
  return rc;
}

ui_error_t ui_form_builder_array_end(ui_form_builder_t *builder) {
  if (!builder || builder->depth <= 0 ||
      !builder->is_array[builder->depth - 1]) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  builder->depth -= 1;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_builder_control(ui_form_builder_t *builder, const char *name,
                                   union ui_signal_payload initial_value,
                                   enum ui_signal_type type,
                                   ui_validator_fn validator, void *user_data) {
  ui_form_control_t *ctrl = NULL;
  ui_form_node_t node;
  ui_error_t rc = UI_ERROR_NONE;

  if (!builder || builder->depth <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_form_control_create(builder->arena, initial_value, type, NULL, NULL,
                              UI_SIGNAL_MODE_SINGLE_THREADED, &ctrl);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (validator) {
    rc = ui_form_control_add_validator(ctrl, validator, user_data);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  memset(&node, 0, sizeof(node));
  node.type = UI_FORM_NODE_CONTROL;
  node.node.control = ctrl;
  if (builder->is_array[builder->depth - 1]) {
    rc = ui_form_array_push(
        (ui_form_array_t *)builder->stack[builder->depth - 1], node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  } else {
    rc = ui_form_group_add_node(
        (ui_form_group_t *)builder->stack[builder->depth - 1], name, node);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }
  ctrl = NULL;

cleanup:
  if (ctrl != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_form_control_destroy(ctrl));
  }
  return rc;
}

ui_error_t ui_form_builder_build(ui_form_builder_t *builder,
                                 ui_form_group_t **out_root) {
  if (!builder || !out_root || builder->depth != 0 || !builder->root_group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_root = builder->root_group;
  return UI_ERROR_NONE;
}

ui_error_t ui_form_builder_destroy(ui_form_builder_t *builder) {
  if (!builder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(builder);
  return UI_ERROR_NONE;
}
