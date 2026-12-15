/**
 * @file ui_runtime_builder.c
 * @brief Runtime interpreter implementation constructing live DOM trees from UI
 * Schema ASTs.
 */

/* clang-format off */
#include "ui_runtime_builder.h"
#include "ui_workflow_engine.h"
#include "ui_runtime_router.h"
#include "ui_form_validators.h"
#include "ui_internal_mem.h"
#include "ui_coercion_utils.h"
#include <c89stringutils_string_extras.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_rtb_mock_registry_fail = 0;
int g_rtb_mock_format_fail = 0;
int g_rtb_mock_signal_get_fail = 0;
int g_rtb_mock_req_val_fail = 0;
int g_rtb_mock_pat_val_fail = 0;
int g_rtb_mock_min_val_fail = 0;
int g_rtb_mock_max_val_fail = 0;

/**
 * @brief mock_rtb_reg_get_default.
 * @param out_reg Parameter out_reg.
 * @return Return value.
 */
static ui_error_t
mock_rtb_reg_get_default(struct ui_component_registry **out_reg) {
  if (g_rtb_mock_registry_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_registry_get_default)(out_reg);
}
#undef ui_component_registry_get_default
/** @cond */
#define ui_component_registry_get_default mock_rtb_reg_get_default
/** @endcond */

#if defined(__GNUC__) || defined(__clang__)
static ui_error_t mock_rtb_format(char *dest, size_t dest_size, const char *fmt,
                                  ...) __attribute__((format(printf, 3, 4)));
#endif
/**
 * @brief mock_rtb_format.
 * @param dest Parameter dest.
 * @param dest_size Parameter dest_size.
 * @param fmt Parameter fmt.
 * @return Return value.
 */
static ui_error_t mock_rtb_format(char *dest, size_t dest_size, const char *fmt,
                                  ...) {
  va_list args;
  int ret;
  if (g_rtb_mock_format_fail != 0) {
    if (g_rtb_mock_format_fail > 1) {
      g_rtb_mock_format_fail--;
    } else {
      return UI_ERROR_UNKNOWN;
    }
  }
  if (!dest || dest_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  va_start(args, fmt);
  ret = c89stringutils_vsnprintf(dest, dest_size, fmt, args);
  va_end(args);
  if ((size_t)ret >= dest_size) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }
  return UI_ERROR_NONE;
}
#undef ui_safe_string_format
/** @cond */
#define ui_safe_string_format mock_rtb_format
/** @endcond */

/**
 * @brief mock_rtb_signal_get.
 * @param sig Parameter sig.
 * @param payload Parameter payload.
 * @return Return value.
 */
static ui_error_t mock_rtb_signal_get(struct ui_signal *sig,
                                      union ui_signal_payload *payload) {
  if (g_rtb_mock_signal_get_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_signal_get)(sig, payload);
}
#undef ui_signal_get
/** @cond */
#define ui_signal_get mock_rtb_signal_get
/** @endcond */

/**
 * @brief mock_rtb_validators_required.
 * @param out_vfn Parameter out_vfn.
 * @return Return value.
 */
static ui_error_t mock_rtb_validators_required(ui_validator_fn *out_vfn) {
  if (g_rtb_mock_req_val_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_validators_required)(out_vfn);
}
#undef ui_validators_required
/** @cond */
#define ui_validators_required mock_rtb_validators_required
/** @endcond */

/**
 * @brief mock_rtb_validators_pattern.
 * @param out_vfn Parameter out_vfn.
 * @return Return value.
 */
static ui_error_t mock_rtb_validators_pattern(ui_validator_fn *out_vfn) {
  if (g_rtb_mock_pat_val_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_validators_pattern)(out_vfn);
}
#undef ui_validators_pattern
/** @cond */
#define ui_validators_pattern mock_rtb_validators_pattern
/** @endcond */

/**
 * @brief mock_rtb_validators_min_length.
 * @param out_vfn Parameter out_vfn.
 * @return Return value.
 */
static ui_error_t mock_rtb_validators_min_length(ui_validator_fn *out_vfn) {
  if (g_rtb_mock_min_val_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_validators_min_length)(out_vfn);
}
#undef ui_validators_min_length
/** @cond */
#define ui_validators_min_length mock_rtb_validators_min_length
/** @endcond */

/**
 * @brief mock_rtb_validators_max_length.
 * @param out_vfn Parameter out_vfn.
 * @return Return value.
 */
static ui_error_t mock_rtb_validators_max_length(ui_validator_fn *out_vfn) {
  if (g_rtb_mock_max_val_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_validators_max_length)(out_vfn);
}
#undef ui_validators_max_length
/** @cond */
#define ui_validators_max_length mock_rtb_validators_max_length
/** @endcond */

/**
 * @brief ui_test_rtb_mock_format.
 * @param dest Parameter dest.
 * @param dest_size Parameter dest_size.
 * @param fmt Parameter fmt.
 * @return Return value.
 */
ui_error_t ui_test_rtb_mock_format(char *dest, size_t dest_size,
                                   const char *fmt);
ui_error_t ui_test_rtb_mock_format(char *dest, size_t dest_size,
                                   const char *fmt) {
  if (!fmt) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return mock_rtb_format(dest, dest_size, "%s", fmt);
}
#endif

/**
 * @struct ui_runtime_workflow_bridge
 * @brief Context package linking a DOM event callback to the workflow engine.
 */
struct ui_runtime_workflow_bridge {
  const struct ui_runtime_workflow *workflow; /**< The workflow to execute */
  struct ui_workflow_context wf_ctx;          /**< Execution context */
  struct ui_runtime_workflow_bridge *next_bridge; /**< Next bridge in list */
};

/** @brief Inline rollback record capacity before heap overflow allocation. */
#define RTB_INLINE_RECORD_CAP 64

/**
 * @struct rtb_node_record
 * @brief Rollback record for a single instantiated node in
 * ui_runtime_build_tree.
 */
struct rtb_node_record {
  const struct ui_component_vtable *vtable; /**< Component vtable */
  void *instance;                           /**< Widget instance */
  struct ui_dom_node *dom_root;             /**< Root DOM node of widget */
  ui_form_control_t *bound_ctrl;            /**< Form control bound via CVA */
  int was_attached;                         /**< Non-zero once appended */
};

/**
 * @struct rtb_cleanup_ctx
 * @brief Rollback tracking state across recursive runtime tree construction.
 */
struct rtb_cleanup_ctx {
  struct rtb_node_record inline_recs[RTB_INLINE_RECORD_CAP]; /**< Stack array */
  struct rtb_node_record *heap_recs;          /**< Heap array if count > 64 */
  size_t count;                               /**< Number of recorded nodes */
  size_t heap_cap;                            /**< Capacity of heap_recs */
  struct ui_runtime_workflow_bridge *bridges; /**< Allocated workflow bridges */
};

/**
 * @brief Generic event dispatcher invoked by widget event callbacks.
 * @param user_data Pointer to the workflow bridge context.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
static ui_error_t on_bridge_event(void *user_data) {
  struct ui_runtime_workflow_bridge *bridge =
      (struct ui_runtime_workflow_bridge *)user_data;

  if (!bridge || !bridge->workflow) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_workflow_engine_execute(bridge->workflow, &bridge->wf_ctx);
}

/**
 * @brief Unbinds a form control CVA during runtime builder rollback.
 * @param ctrl Form control to unbind.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t rtb_unbind_cva_destroy(ui_form_control_t *ctrl) {
  return ui_form_control_bind_cfc_cva(ctrl, NULL);
}

/**
 * @brief Detaches a child DOM node from its parent during rollback.
 * @param parent Parent DOM node.
 * @param child Child DOM node to remove.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t rtb_detach_dom_destroy(struct ui_dom_node *parent,
                                         struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief Invokes a component vtable destroy callback during rollback.
 * @param vtable Component vtable.
 * @param instance Widget instance to destroy.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t
rtb_vtable_instance_destroy(const struct ui_component_vtable *vtable,
                            void *instance) {
  return vtable->destroy(instance);
}

/**
 * @def RTB_GET_RECORD
 * @brief Resolves a pointer to the rollback record at the given index.
 */
#define RTB_GET_RECORD(cctx, idx)                                              \
  ((cctx)->heap_recs ? &(cctx)->heap_recs[(idx)] : &(cctx)->inline_recs[(idx)])

/**
 * @brief Tears down a single rollback node record.
 * @param rec Record to tear down.
 * @param prev_rc Previous error code to preserve via coalescing.
 * @return Coalesced error code.
 */
static ui_error_t rtb_teardown_record_destroy(struct rtb_node_record *rec,
                                              ui_error_t prev_rc) {
  ui_error_t rc = prev_rc;

  if (rec->bound_ctrl) {
    rc = ui_error_coalesce_destroy(rc, rtb_unbind_cva_destroy(rec->bound_ctrl));
    rec->bound_ctrl = NULL;
  }

  if (rec->was_attached && rec->dom_root && rec->dom_root->parent) {
    rc = ui_error_coalesce_destroy(
        rc, rtb_detach_dom_destroy(rec->dom_root->parent, rec->dom_root));
    rec->was_attached = 0;
  }

  if (rec->vtable && rec->vtable->destroy) {
    rc = ui_error_coalesce_destroy(
        rc, rtb_vtable_instance_destroy(rec->vtable, rec->instance));
  } else if (rec->dom_root) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(rec->dom_root));
  }

  rec->instance = NULL;
  rec->dom_root = NULL;
  return rc;
}

/**
 * @brief Tears down recorded nodes in reverse order back to start_idx.
 * @param cctx Cleanup tracking context.
 * @param start_idx Target record count to rewind to.
 * @param prev_rc Previous error code to preserve via coalescing.
 * @return Coalesced error code.
 */
static ui_error_t rtb_teardown_from_destroy(struct rtb_cleanup_ctx *cctx,
                                            size_t start_idx,
                                            ui_error_t prev_rc) {
  ui_error_t rc = prev_rc;
  while (cctx->count > start_idx) {
    struct rtb_node_record *rec;
    cctx->count--;
    rec = RTB_GET_RECORD(cctx, cctx->count);
    rc = rtb_teardown_record_destroy(rec, rc);
  }
  return rc;
}

/**
 * @brief Appends a newly created node to the rollback tracking context.
 * @param cctx Cleanup tracking context.
 * @param vtable Component vtable.
 * @param instance Created widget instance.
 * @param dom_root Created DOM root node.
 * @param out_idx Output receiving the new record index.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY on overflow OOM.
 */
static ui_error_t rtb_record_node(struct rtb_cleanup_ctx *cctx,
                                  const struct ui_component_vtable *vtable,
                                  void *instance, struct ui_dom_node *dom_root,
                                  size_t *out_idx) {
  struct rtb_node_record *rec = NULL;

  if (!cctx->heap_recs && cctx->count >= RTB_INLINE_RECORD_CAP) {
    size_t new_cap = RTB_INLINE_RECORD_CAP * 2;
    struct rtb_node_record *arr =
        (struct rtb_node_record *)C_MULTIPLATFORM_MALLOC(
            new_cap * sizeof(struct rtb_node_record));
    if (!arr) {
      struct rtb_node_record tmp;
      tmp.vtable = vtable;
      tmp.instance = instance;
      tmp.dom_root = dom_root;
      tmp.bound_ctrl = NULL;
      tmp.was_attached = 0;
      return rtb_teardown_record_destroy(&tmp, UI_ERROR_OUT_OF_MEMORY);
    }
    memcpy(arr, cctx->inline_recs,
           RTB_INLINE_RECORD_CAP * sizeof(struct rtb_node_record));
    cctx->heap_recs = arr;
    cctx->heap_cap = new_cap;
  } else if (cctx->heap_recs && cctx->count >= cctx->heap_cap) {
    size_t new_cap = cctx->heap_cap * 2;
    struct rtb_node_record *arr =
        (struct rtb_node_record *)C_MULTIPLATFORM_REALLOC(
            cctx->heap_recs, new_cap * sizeof(struct rtb_node_record));
    if (!arr) {
      struct rtb_node_record tmp;
      tmp.vtable = vtable;
      tmp.instance = instance;
      tmp.dom_root = dom_root;
      tmp.bound_ctrl = NULL;
      tmp.was_attached = 0;
      return rtb_teardown_record_destroy(&tmp, UI_ERROR_OUT_OF_MEMORY);
    }
    cctx->heap_recs = arr;
    cctx->heap_cap = new_cap;
  }

  rec = RTB_GET_RECORD(cctx, cctx->count);
  rec->vtable = vtable;
  rec->instance = instance;
  rec->dom_root = dom_root;
  rec->bound_ctrl = NULL;
  rec->was_attached = 0;
  *out_idx = cctx->count;
  cctx->count++;
  return UI_ERROR_NONE;
}

/**
 * @brief Internal recursive helper constructing a DOM subtree with rollback
 * tracking.
 * @param node AST node to instantiate.
 * @param registry Active component registry.
 * @param ctx Dynamic context for bindings.
 * @param app_state Application state registry.
 * @param router Optional runtime router.
 * @param mount_host Optional mount host node.
 * @param cctx Rollback tracking context.
 * @param out_root Output receiving the node's DOM root.
 * @param out_rec_idx Output receiving the node's rollback record index.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t build_tree_internal(
    const struct ui_runtime_node *node, struct ui_component_registry *registry,
    struct ui_dynamic_context *ctx, struct ui_app_state_registry *app_state,
    struct ui_runtime_router *router, struct ui_dom_node *mount_host,
    struct rtb_cleanup_ctx *cctx, struct ui_dom_node **out_root,
    size_t *out_rec_idx) {
  const struct ui_component_vtable *vtable = NULL;
  void *instance = NULL;
  struct ui_dom_node *dom_root = NULL;
  const struct ui_runtime_prop *p = NULL;
  const struct ui_runtime_binding *b = NULL;
  const struct ui_runtime_workflow *wf = NULL;
  const struct ui_runtime_node *child = NULL;
  size_t rec_idx = 0;
  ui_error_t rc = UI_ERROR_NONE;

  rc = ui_component_registry_lookup(registry, node->type, &vtable);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  if (!vtable->factory) {
    rc = UI_ERROR_NOT_FOUND;
    goto cleanup;
  }

  rc = vtable->factory(&instance, &dom_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = rtb_record_node(cctx, vtable, instance, dom_root, &rec_idx);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (node->id && dom_root) {
    rc = ui_dom_node_set_attribute(dom_root, "id", node->id);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  /* Apply static properties */
  p = node->props;
  while (p) {
    if (vtable->set_prop) {
      rc = vtable->set_prop(instance, p->key, p->val);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
    p = p->next;
  }

  /* Apply dynamic bindings */
  b = node->bindings;
  while (b) {
    if (b->type == UI_RUNTIME_BINDING_CVA && vtable->get_cva && ctx) {
      struct ui_control_value_accessor cva;
      ui_form_control_t *ctrl = NULL;
      const struct ui_runtime_validator_def *val_def = NULL;

      memset(&cva, 0, sizeof(cva));
      rc = vtable->get_cva(instance, &cva);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }

      rc = ui_dynamic_context_resolve_form_control(ctx, b->source_path, &ctrl);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }

      rc = ui_form_control_bind_cva(ctrl, &cva);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      RTB_GET_RECORD(cctx, rec_idx)->bound_ctrl = ctrl;

      /* Attach validators to form control */
      val_def = node->validators;
      while (val_def) {
        ui_validator_fn vfn = NULL;
        if (val_def->type == UI_RUNTIME_VALIDATOR_REQUIRED) {
          rc = ui_validators_required(&vfn);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          rc = ui_form_control_add_validator(ctrl, vfn, NULL);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
        } else if (val_def->type == UI_RUNTIME_VALIDATOR_PATTERN &&
                   val_def->param) {
          rc = ui_validators_pattern(&vfn);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          rc = ui_form_control_add_validator(ctrl, vfn, (void *)val_def->param);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
        } else if (val_def->type == UI_RUNTIME_VALIDATOR_MIN_LENGTH) {
          rc = ui_validators_min_length(&vfn);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          rc = ui_form_control_add_validator(ctrl, vfn,
                                             (void *)&val_def->int_param);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
        } else if (val_def->type == UI_RUNTIME_VALIDATOR_MAX_LENGTH) {
          rc = ui_validators_max_length(&vfn);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          rc = ui_form_control_add_validator(ctrl, vfn,
                                             (void *)&val_def->int_param);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
        }
        val_def = val_def->next;
      }
    } else if (b->type == UI_RUNTIME_BINDING_TEXT && ctx) {
      struct ui_signal *sig = NULL;
      rc = ui_dynamic_context_resolve_signal(ctx, app_state, b->source_path,
                                             &sig);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      if (vtable->set_prop) {
        union ui_signal_payload cur_payload;
        rc = ui_signal_get(sig, &cur_payload);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        if (cur_payload.ptr_val) {
          rc = vtable->set_prop(instance, "text",
                                (const char *)cur_payload.ptr_val);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
        } else {
          char num_buf[32];
          rc = ui_safe_string_format(num_buf, sizeof(num_buf), "%d",
                                     (int)cur_payload.int_val);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
          rc = vtable->set_prop(instance, "text", num_buf);
          if (rc != UI_ERROR_NONE) {
            goto cleanup;
          }
        }
      }
    } else if (b->type == UI_RUNTIME_BINDING_DISABLED && ctx) {
      struct ui_signal *sig = NULL;
      rc = ui_dynamic_context_resolve_signal(ctx, app_state, b->source_path,
                                             &sig);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      if (vtable->set_prop) {
        union ui_signal_payload cur_payload;
        rc = ui_signal_get(sig, &cur_payload);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        rc = vtable->set_prop(instance, "disabled",
                              cur_payload.bool_val ? "true" : "false");
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
      }
    } else if (b->type == UI_RUNTIME_BINDING_VISIBILITY && ctx && dom_root) {
      struct ui_signal *sig = NULL;
      union ui_signal_payload cur_payload;
      rc = ui_dynamic_context_resolve_signal(ctx, app_state, b->source_path,
                                             &sig);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = ui_signal_get(sig, &cur_payload);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      if (!cur_payload.bool_val) {
        rc = ui_dom_node_set_attribute(dom_root, "style", "display: none;");
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
      }
    }

    b = b->next;
  }

  /* Wire event workflows */
  wf = node->workflows;
  while (wf) {
    if (vtable->attach_event) {
      struct ui_runtime_workflow_bridge *bridge =
          (struct ui_runtime_workflow_bridge *)C_MULTIPLATFORM_MALLOC(
              sizeof(struct ui_runtime_workflow_bridge));
      if (!bridge) {
        rc = UI_ERROR_OUT_OF_MEMORY;
        goto cleanup;
      }

      bridge->workflow = wf;
      bridge->wf_ctx.ctx = ctx;
      bridge->wf_ctx.app_state = app_state;
      bridge->wf_ctx.router = router;
      bridge->wf_ctx.mount_host = mount_host;
      bridge->wf_ctx.registry = registry;
      bridge->next_bridge = NULL;

      rc = vtable->attach_event(instance, wf->event_name, on_bridge_event,
                                bridge);
      if (rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(bridge);
        goto cleanup;
      }
      bridge->next_bridge = cctx->bridges;
      cctx->bridges = bridge;
    }
    wf = wf->next;
  }

  /* Recursively construct child nodes */
  child = node->first_child;
  while (child) {
    struct ui_dom_node *child_dom = NULL;
    size_t child_rec_idx = 0;
    rc = build_tree_internal(child, registry, ctx, app_state, router,
                             mount_host, cctx, &child_dom, &child_rec_idx);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }

    if (child_dom) {
      if (vtable->append_child) {
        rc = vtable->append_child(instance, child_dom);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        RTB_GET_RECORD(cctx, child_rec_idx)->was_attached = 1;
      } else if (dom_root) {
        rc = ui_dom_node_append_child(dom_root, child_dom);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
        RTB_GET_RECORD(cctx, child_rec_idx)->was_attached = 1;
      } else {
        /* Headless parent cannot attach child_dom; tear down orphaned child */
        rc = rtb_teardown_from_destroy(cctx, child_rec_idx, UI_ERROR_NONE);
        if (rc != UI_ERROR_NONE) {
          goto cleanup;
        }
      }
    }

    child = child->next_sibling;
  }

  *out_root = dom_root;
  *out_rec_idx = rec_idx;

cleanup:
  return rc;
}

/**
 * @brief Interprets an AST node hierarchy and constructs the corresponding live
 * DOM element tree.
 *
 * @param node The root AST node of the subtree to build.
 * @param registry The component registry (uses default registry if NULL).
 * @param ctx The scoped dynamic context for signal and form resolution.
 * @param app_state The application state registry.
 * @param router The optional runtime router for workflow navigation.
 * @param mount_host The DOM node acting as the viewport or screen host.
 * @param out_root Pointer to receive the constructed root DOM element.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_runtime_build_tree(const struct ui_runtime_node *node,
                                 struct ui_component_registry *registry,
                                 struct ui_dynamic_context *ctx,
                                 struct ui_app_state_registry *app_state,
                                 struct ui_runtime_router *router,
                                 struct ui_dom_node *mount_host,
                                 struct ui_dom_node **out_root) {
  struct rtb_cleanup_ctx cctx;
  struct ui_dom_node *built_root = NULL;
  size_t root_rec_idx = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!node || !out_root) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cctx.heap_recs = NULL;
  cctx.count = 0;
  cctx.heap_cap = 0;
  cctx.bridges = NULL;

  if (!registry) {
    rc = ui_component_registry_get_default(&registry);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  rc = build_tree_internal(node, registry, ctx, app_state, router, mount_host,
                           &cctx, &built_root, &root_rec_idx);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_root = built_root;

cleanup:
  if (rc != UI_ERROR_NONE) {
    struct ui_runtime_workflow_bridge *br = cctx.bridges;
    while (br) {
      struct ui_runtime_workflow_bridge *next_br = br->next_bridge;
      C_MULTIPLATFORM_FREE(br);
      br = next_br;
    }
    cctx.bridges = NULL;
    rc = rtb_teardown_from_destroy(&cctx, 0, rc);
  }
  if (cctx.heap_recs) {
    C_MULTIPLATFORM_FREE(cctx.heap_recs);
  }
  return rc;
}

/**
 * @brief Sets simulated canvas sandbox dimensions on a preview viewport DOM
 * node.
 *
 * @param root The root DOM node of the preview canvas.
 * @param width Viewport width in pixels.
 * @param height Viewport height in pixels.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_runtime_preview_viewport_set_dimensions(struct ui_dom_node *root,
                                                      int width, int height) {
  char style_buf[256];
  char w_buf[32];
  char h_buf[32];
  ui_error_t rc;

  if (!root || width <= 0 || height <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_safe_string_format(
      style_buf, sizeof(style_buf),
      "width: %dpx; height: %dpx; max-width: %dpx; max-height: %dpx; "
      "overflow: auto;",
      width, height, width, height);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_dom_node_set_attribute(root, "style", style_buf);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_safe_string_format(w_buf, sizeof(w_buf), "%d", width);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_set_attribute(root, "data-viewport-width", w_buf);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_safe_string_format(h_buf, sizeof(h_buf), "%d", height);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_dom_node_set_attribute(root, "data-viewport-height", h_buf);
}

/**
 * @brief Retrieves simulated canvas sandbox dimensions from a preview viewport
 * DOM node.
 *
 * @param root The root DOM node of the preview canvas.
 * @param out_width Pointer to receive width in pixels.
 * @param out_height Pointer to receive height in pixels.
 * @return UI_ERROR_NONE on success, or UI_ERROR_NOT_FOUND.
 */
ui_error_t
ui_runtime_preview_viewport_get_dimensions(const struct ui_dom_node *root,
                                           int *out_width, int *out_height) {
  const char *w_str = NULL;
  const char *h_str = NULL;
  ui_error_t rc;

  if (!root || !out_width || !out_height) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_dom_node_get_attribute(root, "data-viewport-width", &w_str);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_dom_node_get_attribute(root, "data-viewport-height", &h_str);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_coerce_string_to_int(w_str, out_width);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_coerce_string_to_int(h_str, out_height);
}
