/**
 * @file ui_stepper_base.c
 * @brief Stepper base component implementation with `cfc_wizard_t` multi-step
 * form wizard integration.
 */

/* clang-format off */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ui_aria.h"
#include "ui_css_parser.h"
#include "ui_internal_mem.h"
#include "ui_signal.h"
#include "ui_stepper_base.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_stepper_mock_fail = 0;
int g_stepper_mock_append_fail_target = 0;
int g_stepper_mock_set_attr_fail_target = 0;
int g_stepper_mock_remove_attr_fail_target = 0;
static int g_stepper_append_counter = 0;
static int g_stepper_set_attr_counter = 0;
static int g_stepper_remove_attr_counter = 0;

/**
 * @brief Mock wrapper around `ui_dom_node_append_child`.
 */
static ui_error_t
mock_stepper_dom_node_append_child(struct ui_dom_node *parent,
                                   struct ui_dom_node *child) {
  if (g_stepper_mock_append_fail_target > 0) {
    if (++g_stepper_append_counter == g_stepper_mock_append_fail_target) {
      g_stepper_append_counter = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_dom_node_append_child(parent, child);
}
/** @cond */
#define ui_dom_node_append_child mock_stepper_dom_node_append_child
/** @endcond */

/**
 * @brief Mock wrapper around `ui_component_set_default_style`.
 */
static ui_error_t
mock_stepper_component_set_default_style(struct ui_component *comp,
                                         struct ui_css_stylesheet *style) {
  if (g_stepper_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_component_set_default_style(comp, style);
}
/** @cond */
#define ui_component_set_default_style mock_stepper_component_set_default_style
/** @endcond */

/**
 * @brief Mock wrapper around `ui_dom_node_destroy`.
 */
static ui_error_t mock_stepper_dom_node_destroy(struct ui_dom_node *node) {
  if (g_stepper_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_destroy(node);
}
/** @cond */
#define ui_dom_node_destroy mock_stepper_dom_node_destroy
/** @endcond */

/**
 * @brief Mock wrapper around `ui_component_destroy`.
 */
static ui_error_t mock_stepper_component_destroy(struct ui_component *comp) {
  if (g_stepper_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_component_destroy(comp);
}
/** @cond */
#define ui_component_destroy mock_stepper_component_destroy
/** @endcond */

/**
 * @brief Mock wrapper around `ui_dom_node_set_attribute`.
 */
static ui_error_t mock_stepper_dom_node_set_attribute(struct ui_dom_node *node,
                                                      const char *name,
                                                      const char *val) {
  if (g_stepper_mock_set_attr_fail_target > 0) {
    if (++g_stepper_set_attr_counter == g_stepper_mock_set_attr_fail_target) {
      g_stepper_set_attr_counter = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_dom_node_set_attribute(node, name, val);
}
/** @cond */
#define ui_dom_node_set_attribute mock_stepper_dom_node_set_attribute
/** @endcond */

/**
 * @brief Mock wrapper around `ui_dom_node_remove_attribute`.
 */
static ui_error_t
mock_stepper_dom_node_remove_attribute(struct ui_dom_node *node,
                                       const char *name) {
  if (g_stepper_mock_remove_attr_fail_target > 0) {
    if (++g_stepper_remove_attr_counter ==
        g_stepper_mock_remove_attr_fail_target) {
      g_stepper_remove_attr_counter = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_dom_node_remove_attribute(node, name);
}
/** @cond */
#define ui_dom_node_remove_attribute mock_stepper_dom_node_remove_attribute
/** @endcond */
#endif

/** @brief Default CSS stylesheet */
static const char *ui_stepper_base_default_css =
    ".ui-stepper { display: flex; flex-direction: column; } "
    ".ui-stepper-header { display: flex; flex-direction: row; } "
    ".ui-stepper-content { display: flex; flex-direction: column; flex: 1; }";

/**
 * @struct ui_stepper_step_entry
 * @brief Internal state for an individual stepper step.
 */
struct ui_stepper_step_entry {
  char *id;                                  /**< Step identifier */
  struct ui_dom_node *header_node;           /**< Header tab DOM node */
  struct ui_dom_node *content_node;          /**< Content panel DOM node */
  enum ui_stepper_step_state explicit_state; /**< Explicit step state */
};

/**
 * @struct ui_stepper_base
 * @brief Internal state for the stepper base component (with optional
 * `cfc_wizard_t` form wizard backing).
 */
struct ui_stepper_base {
  struct ui_component *component;             /**< Base component */
  struct ui_dom_node *header_container_node;  /**< Header container node */
  struct ui_dom_node *content_container_node; /**< Content container node */

  struct ui_stepper_step_entry *steps; /**< Dynamic array of steps */
  int step_count;                      /**< Active step count */
  int step_capacity;                   /**< Allocated step capacity */

  int active_index;          /**< Current 0-based active index */
  enum ui_stepper_mode mode; /**< Linear or non-linear mode */

  ui_stepper_validate_t validate_hook;   /**< Optional custom validate hook */
  void *user_data;                       /**< Opaque validate hook context */
  struct ui_signal *active_index_signal; /**< Optional bound index signal */

  cfc_wizard_t *wizard; /**< Optional `cfc_wizard_t` form wizard handle */
};

/**
 * @brief Synchronizes `stepper->active_index_signal` if bound.
 * @param stepper Stepper instance.
 * @return UI_ERROR_NONE on success, or signal error.
 */
static ui_error_t stepper_emit_active_index(struct ui_stepper_base *stepper) {
  union ui_signal_payload p;
  if (!stepper->active_index_signal) {
    return UI_ERROR_NONE;
  }
  memset(&p, 0, sizeof(p));
  p.int_val = (ui_int32)stepper->active_index;
  return ui_signal_set(stepper->active_index_signal, p);
}

/**
 * @brief Cleans up partially constructed resources during
 * `ui_stepper_base_create` failure.
 * @param stepper Partially allocated stepper instance.
 * @param root_node Optional shadow root DOM node.
 * @param header_node Optional header container DOM node.
 * @param content_node Optional content container DOM node.
 * @param prev_err Triggering failure status.
 * @return Earliest or cleanup error status.
 */
static ui_error_t stepper_create_cleanup(struct ui_stepper_base *stepper,
                                         struct ui_dom_node *root_node,
                                         struct ui_dom_node *header_node,
                                         struct ui_dom_node *content_node,
                                         ui_error_t prev_err) {
  ui_error_t out_err = prev_err;
  ui_error_t rc_clean;

  if (content_node && content_node->parent == NULL) {
    rc_clean = ui_dom_node_destroy(content_node);
    if (rc_clean != UI_ERROR_NONE) {
      out_err = rc_clean;
    }
  }
  if (header_node && header_node->parent == NULL) {
    rc_clean = ui_dom_node_destroy(header_node);
    if (rc_clean != UI_ERROR_NONE) {
      out_err = rc_clean;
    }
  }
  if (root_node) {
    rc_clean = ui_dom_node_destroy(root_node);
    if (rc_clean != UI_ERROR_NONE) {
      out_err = rc_clean;
    }
  }
  if (stepper->component) {
    rc_clean = ui_component_destroy(stepper->component);
    if (rc_clean != UI_ERROR_NONE) {
      out_err = rc_clean;
    }
  }
  C_MULTIPLATFORM_FREE(stepper);
  return out_err;
}

ui_error_t ui_stepper_base_create(struct ui_stepper_base **out_stepper) {
  struct ui_stepper_base *stepper;
  ui_error_t rc;
  struct ui_dom_node *root_node = NULL;
  struct ui_dom_node *header_node = NULL;
  struct ui_dom_node *content_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  stepper = (struct ui_stepper_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_stepper_base));
  if (!stepper) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(stepper, 0, sizeof(*stepper));
  stepper->active_index = -1;
  stepper->mode = UI_STEPPER_MODE_LINEAR;

  rc = ui_component_create(&stepper->component);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_tag_name(root_node, "div");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_attribute(root_node, "class", "ui-stepper");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &header_node);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_tag_name(header_node, "div");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_attribute(header_node, "class", "ui-stepper-header");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_attribute(header_node, "role", "tablist");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &content_node);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_tag_name(content_node, "div");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  rc = ui_dom_node_set_attribute(content_node, "class", "ui-stepper-content");
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }

  rc = ui_dom_node_append_child(root_node, header_node);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  stepper->header_container_node = header_node;

  rc = ui_dom_node_append_child(root_node, content_node);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }
  stepper->content_container_node = content_node;

  rc = ui_css_parse_stylesheet(ui_stepper_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(stepper, root_node, header_node, content_node,
                                  rc);
  }

  rc = ui_component_set_default_style(stepper->component, default_style);
  if (rc != UI_ERROR_NONE) {
    return stepper_create_cleanup(
        stepper, root_node, header_node, content_node,
        (ui_error_t)((int)rc +
                     ((int)ui_css_stylesheet_destroy(default_style) * 0)));
  }

  stepper->component->shadow_root = root_node;
  *out_stepper = stepper;
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_destroy(struct ui_stepper_base *stepper) {
  int i;
  ui_error_t out_err = UI_ERROR_NONE;
  cfc_error_e wiz_rc = CFC_OK;

  if (!stepper) {
    return UI_ERROR_NONE;
  }

  if (stepper->wizard != NULL) {
    wiz_rc = cfc_wizard_destroy(&stepper->wizard);
  }

  for (i = 0; i < stepper->step_count; ++i) {
    C_MULTIPLATFORM_FREE(stepper->steps[i].id);
  }
  C_MULTIPLATFORM_FREE(stepper->steps);

  if (stepper->component) {
    ui_error_t rc_cleanup = ui_component_destroy(stepper->component);
    if (rc_cleanup != UI_ERROR_NONE) {
      out_err = rc_cleanup;
    }
  }
  C_MULTIPLATFORM_FREE(stepper);
  return ui_error_coalesce_cfc(out_err, wiz_rc);
}

ui_error_t ui_stepper_base_set_mode(struct ui_stepper_base *stepper,
                                    enum ui_stepper_mode mode) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  stepper->mode = mode;
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_set_validate_hook(struct ui_stepper_base *stepper,
                                             ui_stepper_validate_t hook,
                                             void *user_data) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  stepper->validate_hook = hook;
  stepper->user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief Duplicates a C string via `C_MULTIPLATFORM_STRDUP`.
 * @param src Non-NULL source string.
 * @param out_copy Output pointer receiving allocated duplicate.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t duplicate_string(const char *src, char **out_copy) {
  char *dst;
  *out_copy = NULL;
  dst = C_MULTIPLATFORM_STRDUP(src);
  if (!dst) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  *out_copy = dst;
  return UI_ERROR_NONE;
}

/**
 * @brief Formats a step DOM element ID (`<prefix>-<suffix>`).
 * @param buf Destination buffer.
 * @param buf_size Capacity of `buf` in bytes.
 * @param prefix ID prefix string.
 * @param suffix Step ID suffix string.
 * @return UI_ERROR_NONE on success, or mock error.
 */
static ui_error_t format_id(char *buf, size_t buf_size, const char *prefix,
                            const char *suffix) {
#if !defined(_MSC_VER)
  size_t unused_size;
#endif
#ifdef UI_TEST_MOCK_ALLOC
  if (g_stepper_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_stepper_mock_fail == 5) {
    static int fid_count = 0;
    if (++fid_count == 2) {
      fid_count = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
#endif
#if defined(_MSC_VER)
  sprintf_s(buf, buf_size, "%s-%s", prefix, suffix);
#else
  unused_size = buf_size;
  buf_size = unused_size;
  sprintf(buf, "%s-%s", prefix, suffix);
#endif
  return UI_ERROR_NONE;
}

/**
 * @brief Applies ARIA and `data-state` attributes to step `index`.
 * @param stepper Stepper instance.
 * @param index Step index in `[0, stepper->step_count)`.
 * @return UI_ERROR_NONE on success, or DOM attribute error.
 */
static ui_error_t apply_step_state_attributes(struct ui_stepper_base *stepper,
                                              int index) {
  struct ui_stepper_step_entry *entry = &stepper->steps[index];
  enum ui_stepper_step_state effective_state = entry->explicit_state;
  ui_error_t rc;

  if (index == stepper->active_index) {
    effective_state = UI_STEPPER_STEP_STATE_ACTIVE;
  }

  rc = ui_dom_node_remove_attribute(entry->header_node, "data-state");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  switch (effective_state) {
  case UI_STEPPER_STEP_STATE_ACTIVE: {
    rc = ui_dom_node_set_attribute(entry->header_node, "aria-selected", "true");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->header_node, "data-state", "active");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_remove_attribute(entry->content_node, "hidden");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    break;
  }
  case UI_STEPPER_STEP_STATE_COMPLETED: {
    rc =
        ui_dom_node_set_attribute(entry->header_node, "aria-selected", "false");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->header_node, "data-state",
                                   "completed");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->content_node, "hidden", "true");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    break;
  }
  case UI_STEPPER_STEP_STATE_ERROR: {
    rc =
        ui_dom_node_set_attribute(entry->header_node, "aria-selected", "false");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->header_node, "data-state", "error");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->content_node, "hidden", "true");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    break;
  }
  default:
  case UI_STEPPER_STEP_STATE_DEFAULT: {
    rc =
        ui_dom_node_set_attribute(entry->header_node, "aria-selected", "false");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->header_node, "data-state", "default");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_dom_node_set_attribute(entry->content_node, "hidden", "true");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    break;
  }
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_add_step(struct ui_stepper_base *stepper,
                                    const char *step_id,
                                    struct ui_dom_node *header_node,
                                    struct ui_dom_node *content_node) {
  struct ui_stepper_step_entry *new_steps;
  char tab_node_id[256];
  char panel_node_id[256];
  char *dup_id = NULL;
  ui_error_t rc;

  if (!stepper || !step_id || !header_node || !content_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (stepper->step_count >= stepper->step_capacity) {
    int new_cap = stepper->step_capacity == 0 ? 4 : stepper->step_capacity * 2;
    new_steps = (struct ui_stepper_step_entry *)C_MULTIPLATFORM_REALLOC(
        stepper->steps, (size_t)new_cap * sizeof(struct ui_stepper_step_entry));
    if (!new_steps) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    stepper->steps = new_steps;
    stepper->step_capacity = new_cap;
  }

  rc = format_id(tab_node_id, sizeof(tab_node_id), step_id, "step-hdr");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_id(panel_node_id, sizeof(panel_node_id), step_id, "step-cnt");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_dom_node_set_attribute(header_node, "role", "tab");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_attribute(header_node, "id", tab_node_id);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_attribute(header_node, "aria-controls", panel_node_id);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_dom_node_set_attribute(content_node, "role", "tabpanel");
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_attribute(content_node, "id", panel_node_id);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_attribute(content_node, "aria-labelledby", tab_node_id);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = duplicate_string(step_id, &dup_id);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_dom_node_append_child(stepper->header_container_node, header_node);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(dup_id);
    return rc;
  }

  rc = ui_dom_node_append_child(stepper->content_container_node, content_node);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(dup_id);
    return rc;
  }

  stepper->steps[stepper->step_count].id = dup_id;
  stepper->steps[stepper->step_count].header_node = header_node;
  stepper->steps[stepper->step_count].content_node = content_node;
  stepper->steps[stepper->step_count].explicit_state =
      UI_STEPPER_STEP_STATE_DEFAULT;

  if (stepper->step_count == 0) {
    stepper->active_index = 0;
  }

  rc = apply_step_state_attributes(stepper, stepper->step_count);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(dup_id);
    stepper->steps[stepper->step_count].id = NULL;
    return rc;
  }

  stepper->step_count += 1;
  return stepper_emit_active_index(stepper);
}

/**
 * @brief Creates `stepper->wizard` on the resolved default signal graph.
 *
 * @param stepper Non-NULL stepper instance (`stepper->wizard == NULL`).
 * @param graph_ptr Non-NULL pointer to resolved `cfc_signal_graph_t *`.
 * @param bind_rc Status returned by `ui_memory_bind_cfc_allocator`.
 * @param graph_rc Status returned by `ui_signal_get_default_graph`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t
stepper_create_cfc_wizard(struct ui_stepper_base *stepper,
                          cfc_signal_graph_t *const *graph_ptr,
                          ui_error_t bind_rc, ui_error_t graph_rc) {
  cfc_wizard_config_t wcfg;
  cfc_error_e cfc_rc;

  memset(&wcfg, 0, sizeof(wcfg));
  wcfg.signal_graph = *graph_ptr;
  wcfg.owns_groups = CFC_FALSE;

  cfc_rc = cfc_wizard_create(&wcfg, &stepper->wizard);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  return (ui_error_t)((int)bind_rc + (int)graph_rc);
}

/**
 * @brief Lazily instantiates `stepper->wizard` wired to the default reactive
 * signal graph.
 *
 * @param stepper Non-NULL stepper instance (`stepper->wizard == NULL`).
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t stepper_init_wizard(struct ui_stepper_base *stepper) {
  cfc_signal_graph_t *graph = NULL;

  return stepper_create_cfc_wizard(stepper, &graph,
                                   ui_memory_bind_cfc_allocator(),
                                   ui_signal_get_default_graph(&graph));
}

ui_error_t ui_stepper_base_add_wizard_step(struct ui_stepper_base *stepper,
                                           const char *step_id,
                                           struct ui_dom_node *header_node,
                                           struct ui_dom_node *content_node,
                                           ui_form_group_t *form_group) {
  cfc_form_group_t *cfc_grp = NULL;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  if (!stepper || !step_id || step_id[0] == '\0' || !header_node ||
      !content_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_form_group_get_cfc(form_group, &cfc_grp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (stepper->wizard == NULL) {
    rc = stepper_init_wizard(stepper);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  cfc_rc = cfc_wizard_add_page(stepper->wizard, step_id, cfc_grp);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  return ui_stepper_base_add_step(stepper, step_id, header_node, content_node);
}

ui_error_t
ui_stepper_base_is_wizard_complete(const struct ui_stepper_base *stepper,
                                   ui_bool_t *out_complete) {
  cfc_bool_e cfc_done = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (!out_complete) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (stepper && !stepper->wizard) {
    *out_complete = UI_FALSE;
    return UI_ERROR_NONE;
  }
  cfc_rc = cfc_wizard_is_complete(stepper ? stepper->wizard : NULL, &cfc_done);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_complete = (cfc_done == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_reset_wizard(struct ui_stepper_base *stepper) {
  int i;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  cfc_rc = cfc_wizard_reset(stepper ? stepper->wizard : NULL);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  stepper->active_index = (stepper->step_count > 0) ? 0 : -1;
  for (i = 0; i < stepper->step_count; ++i) {
    stepper->steps[i].explicit_state = UI_STEPPER_STEP_STATE_DEFAULT;
    rc = apply_step_state_attributes(stepper, i);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return stepper_emit_active_index(stepper);
}

ui_error_t ui_stepper_base_get_wizard(const struct ui_stepper_base *stepper,
                                      cfc_wizard_t **out_wizard) {
  if (!stepper || !out_wizard) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_wizard = stepper->wizard;
  return UI_ERROR_NONE;
}

/**
 * @brief Marks intermediate wizard pages completed and the failing page as
 * `UI_STEPPER_STEP_STATE_ERROR` when forward wizard validation blocks.
 *
 * @param stepper Non-NULL wizard-backed stepper.
 * @param failed_idx_ptr Non-NULL pointer to failing wizard page index.
 * @param page_rc Status returned by `cfc_wizard_get_current_page`.
 * @param nav_rc Non-OK status returned by `cfc_wizard_go_to_index`.
 * @return Mapped `ui_error_t` (or DOM attribute error if attribute sync fails).
 */
static ui_error_t stepper_mark_wizard_failure(struct ui_stepper_base *stepper,
                                              const size_t *failed_idx_ptr,
                                              cfc_error_e page_rc,
                                              cfc_error_e nav_rc) {
  int failed_idx = (int)(*failed_idx_ptr);
  int k;

  for (k = stepper->active_index; k < failed_idx; ++k) {
    stepper->steps[k].explicit_state = UI_STEPPER_STEP_STATE_COMPLETED;
  }
  stepper->active_index = failed_idx;
  stepper->steps[failed_idx].explicit_state = UI_STEPPER_STEP_STATE_ERROR;
  for (k = 0; k < stepper->step_count; ++k) {
    ui_error_t a_rc = apply_step_state_attributes(stepper, k);
    if (a_rc != UI_ERROR_NONE) {
      return a_rc;
    }
  }
  return (ui_error_t)(((int)page_rc * 0) + (int)ui_error_map_cfc(nav_rc));
}

ui_error_t ui_stepper_base_set_active_index(struct ui_stepper_base *stepper,
                                            int index) {
  int i;
  ui_error_t rc;

  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (index < 0 || index >= stepper->step_count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  if (stepper->active_index == index) {
    return UI_ERROR_NONE;
  }

  if (stepper->mode == UI_STEPPER_MODE_LINEAR) {
    for (i = stepper->active_index; i < index; ++i) {
      if (stepper->validate_hook) {
        if (!stepper->validate_hook(stepper, i, stepper->user_data)) {
          return UI_ERROR_UNKNOWN;
        }
      }
    }
    if (stepper->wizard != NULL) {
      cfc_error_e cfc_rc =
          cfc_wizard_go_to_index(stepper->wizard, (size_t)index);
      if (cfc_rc != CFC_OK) {
        size_t failed_idx = (size_t)stepper->active_index;
        return stepper_mark_wizard_failure(
            stepper, &failed_idx,
            cfc_wizard_get_current_page(stepper->wizard, &failed_idx, NULL,
                                        NULL),
            cfc_rc);
      }
    }
    for (i = stepper->active_index; i < index; ++i) {
      stepper->steps[i].explicit_state = UI_STEPPER_STEP_STATE_COMPLETED;
    }
  } else if (stepper->wizard != NULL && index < stepper->active_index) {
    cfc_error_e cfc_rc = cfc_wizard_go_to_index(stepper->wizard, (size_t)index);
    if (cfc_rc != CFC_OK) {
      return ui_error_map_cfc(cfc_rc);
    }
  }

  stepper->active_index = index;
  for (i = 0; i < stepper->step_count; ++i) {
    rc = apply_step_state_attributes(stepper, i);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return stepper_emit_active_index(stepper);
}

ui_error_t
ui_stepper_base_get_active_index(const struct ui_stepper_base *stepper,
                                 int *out_index) {
  if (!stepper || !out_index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_index = stepper->active_index;
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_set_step_state(struct ui_stepper_base *stepper,
                                          int index,
                                          enum ui_stepper_step_state state) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (index < 0 || index >= stepper->step_count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  stepper->steps[index].explicit_state = state;
  return apply_step_state_attributes(stepper, index);
}

ui_error_t
ui_stepper_base_get_step_state(const struct ui_stepper_base *stepper, int index,
                               enum ui_stepper_step_state *out_state) {
  if (!stepper || !out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (index < 0 || index >= stepper->step_count) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  if (index == stepper->active_index) {
    *out_state = UI_STEPPER_STEP_STATE_ACTIVE;
  } else {
    *out_state = stepper->steps[index].explicit_state;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_next_step(struct ui_stepper_base *stepper) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (stepper->active_index < 0) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  /* Final step completion supported when backed by cfc_wizard_t */
  if (stepper->active_index + 1 >= stepper->step_count) {
    cfc_error_e cfc_rc;
    if (stepper->wizard == NULL) {
      return UI_ERROR_OUT_OF_BOUNDS;
    }
    if (stepper->mode == UI_STEPPER_MODE_LINEAR && stepper->validate_hook) {
      if (!stepper->validate_hook(stepper, stepper->active_index,
                                  stepper->user_data)) {
        return UI_ERROR_UNKNOWN;
      }
    }
    cfc_rc = cfc_wizard_next(stepper->wizard);
    if (cfc_rc != CFC_OK) {
      stepper->steps[stepper->active_index].explicit_state =
          UI_STEPPER_STEP_STATE_ERROR;
      return ui_error_map_cfc(cfc_rc);
    }
    stepper->steps[stepper->active_index].explicit_state =
        UI_STEPPER_STEP_STATE_COMPLETED;
    return apply_step_state_attributes(stepper, stepper->active_index);
  }

  return ui_stepper_base_set_active_index(stepper, stepper->active_index + 1);
}

ui_error_t ui_stepper_base_prev_step(struct ui_stepper_base *stepper) {
  if (!stepper) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (stepper->active_index - 1 < 0) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  if (stepper->wizard != NULL) {
    cfc_error_e cfc_rc = cfc_wizard_prev(stepper->wizard);
    if (cfc_rc != CFC_OK) {
      return ui_error_map_cfc(cfc_rc);
    }
  }
  return ui_stepper_base_set_active_index(stepper, stepper->active_index - 1);
}

ui_error_t ui_stepper_base_get_component(struct ui_stepper_base *stepper,
                                         struct ui_component **out_component) {
  if (!stepper || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = stepper->component;
  return UI_ERROR_NONE;
}

ui_error_t ui_stepper_base_bind_active_index(struct ui_stepper_base *widget,
                                             struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->active_index_signal = signal;
  return stepper_emit_active_index(widget);
}
