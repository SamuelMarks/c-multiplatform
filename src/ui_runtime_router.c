/**
 * @file ui_runtime_router.c
 * @brief Dynamic runtime navigation router backed by c-frontend-core
 * (cfc/router.h) configured with CFC_STACK_DESTROY_ON_PUSH.
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_runtime_router.h"
#include "../include/ui_runtime_builder.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_runtime_route_binding
 * @brief Route binding linking a normalized route pattern to a runtime AST
 * node.
 */
struct ui_runtime_route_binding {
  struct ui_runtime_router *owner;       /**< Owning runtime router. */
  char *norm_path;                       /**< Normalized route pattern. */
  struct ui_runtime_node *root_node;     /**< Screen widget tree AST root. */
  struct ui_runtime_route_binding *next; /**< Next registered route binding. */
};

/**
 * @struct ui_runtime_nav_scope
 * @brief Transient mount context active during navigate / pop transitions.
 */
struct ui_runtime_nav_scope {
  struct ui_dom_node *mount_host;          /**< Active host DOM container. */
  struct ui_component_registry *registry;  /**< Active component registry. */
  struct ui_dynamic_context *ctx;          /**< Active dynamic context. */
  struct ui_app_state_registry *app_state; /**< Active app state registry. */
};

/**
 * @struct ui_runtime_router
 * @brief Runtime router adapter wrapping cfc_router_t.
 */
struct ui_runtime_router {
  cfc_router_t *cfc;                     /**< Underlying cfc_router_t handle. */
  struct ui_arena *arena;                /**< Optional owning memory arena. */
  cfc_allocator_t alloc;                 /**< Effective cfc allocator. */
  struct ui_runtime_route_binding *head; /**< Registered route bindings list. */
  struct ui_runtime_nav_scope nav;       /**< Current transition DOM scope. */
  ui_error_t last_cb_err;                /**< Exact callback error status. */
  int in_navigation;                     /**< Non-zero while transitioning. */
};

/**
 * @brief Records an exact UI error encountered inside a cfc callback.
 *
 * @param router Non-NULL runtime router.
 * @param err Non-zero UI error code.
 * @return Mapped cfc_error_e code.
 */
static cfc_error_e
ui_runtime_router_record_err(struct ui_runtime_router *router, ui_error_t err) {
  router->last_cb_err = err;
  return ui_error_to_cfc(err);
}

/**
 * @brief Consumes any captured UI error or translates cfc_err via
 * ui_error_map_cfc.
 *
 * @param router Non-NULL runtime router.
 * @param cfc_err Error code returned by cfc_router_*.
 * @return Exact ui_error_t status.
 */
static ui_error_t
ui_runtime_router_consume_err(struct ui_runtime_router *router,
                              cfc_error_e cfc_err) {
  ui_error_t captured = router->last_cb_err;
  router->last_cb_err = UI_ERROR_NONE;
  if (captured != UI_ERROR_NONE) {
    return captured;
  }
  return ui_error_map_cfc(cfc_err);
}

/**
 * @brief Removes and destroys all current DOM children on mount_host.
 *
 * @param mount_host Non-NULL DOM container node.
 * @return UI_ERROR_NONE on success, or percolated DOM error.
 */
static ui_error_t ui_runtime_router_clear_host(struct ui_dom_node *mount_host) {
  ui_error_t rc;

  while (mount_host->first_child) {
    struct ui_dom_node *child = mount_host->first_child;
    rc = ui_dom_node_remove_child(mount_host, child);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = (ui_error_t)((int)rc + ((int)ui_dom_node_destroy(child) * 0));
  }
  return UI_ERROR_NONE;
}

/**
 * @brief cfc_view_ops_t mount_fn attaching a newly built screen DOM subtree to
 * the active mount_host.
 *
 * @param host_container Unused static host pointer.
 * @param view Non-NULL built struct ui_dom_node *.
 * @param adapter_ctx Pointer to struct ui_runtime_router.
 * @return CFC_OK on success, or mapped cfc_error_e on DOM error.
 */
static CFC_NO_DISCARD cfc_error_e ui_runtime_router_view_mount(
    void *host_container, void *view, void *adapter_ctx) {
  struct ui_runtime_router *router = (struct ui_runtime_router *)adapter_ctx;
  void *unused_host = host_container;
  ui_error_t rc;

  host_container = unused_host;
  rc = ui_runtime_router_clear_host(router->nav.mount_host);
  if (rc != UI_ERROR_NONE) {
    return ui_runtime_router_record_err(router, rc);
  }

  rc = ui_dom_node_append_child(router->nav.mount_host,
                                (struct ui_dom_node *)view);
  if (rc != UI_ERROR_NONE) {
    return ui_runtime_router_record_err(router, rc);
  }
  return CFC_OK;
}

/**
 * @brief cfc_view_ops_t unmount_fn detaching the outgoing screen DOM subtree
 * from the active mount_host prior to CFC_STACK_DESTROY_ON_PUSH teardown.
 *
 * @param host_container Unused static host pointer.
 * @param view Non-NULL outgoing struct ui_dom_node *.
 * @param adapter_ctx Pointer to struct ui_runtime_router.
 * @return CFC_OK on success, or mapped cfc_error_e on DOM error.
 */
static CFC_NO_DISCARD cfc_error_e ui_runtime_router_view_unmount(
    void *host_container, void *view, void *adapter_ctx) {
  struct ui_runtime_router *router = (struct ui_runtime_router *)adapter_ctx;
  struct ui_dom_node *dom = (struct ui_dom_node *)view;
  void *unused_host = host_container;

  host_container = unused_host;
  if (!router->in_navigation || dom->parent != router->nav.mount_host) {
    return CFC_OK;
  }
  return ui_error_to_cfc(ui_dom_node_remove_child(router->nav.mount_host, dom));
}

/**
 * @brief cfc_view_ops_t destroy_fn releasing detached outgoing or rolled-back
 * screen DOM subtrees during active transitions (mounted trees are owned by
 * mount_host once transitions complete).
 *
 * @param view Non-NULL detached struct ui_dom_node *.
 * @param adapter_ctx Pointer to struct ui_runtime_router.
 * @return CFC_OK on success, or mapped cfc_error_e on DOM destroy error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_runtime_router_view_destroy(void *view, void *adapter_ctx) {
  struct ui_runtime_router *router = (struct ui_runtime_router *)adapter_ctx;
  struct ui_dom_node *dom = (struct ui_dom_node *)view;

  if (!router->in_navigation || dom->parent != NULL) {
    return CFC_OK;
  }
  return ui_error_to_cfc(ui_dom_node_destroy(dom));
}

/**
 * @brief cfc_route_factory_fn bridge constructing the runtime DOM tree for a
 * matched route AST node.
 *
 * @param req Matched cfc_route_request_t handle.
 * @param userdata Pointer to struct ui_runtime_route_binding.
 * @param out_view Output pointer receiving built struct ui_dom_node *.
 * @return CFC_OK on success, or mapped cfc_error_e on build failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_runtime_router_factory_bridge(
    const cfc_route_request_t *req, void *userdata, void **out_view) {
  struct ui_runtime_route_binding *b =
      (struct ui_runtime_route_binding *)userdata;
  struct ui_runtime_router *router = b->owner;
  struct ui_dom_node *screen_dom = NULL;
  const cfc_route_request_t *unused_req = req;
  ui_error_t rc;

  req = unused_req;
  rc = ui_runtime_build_tree(b->root_node, router->nav.registry,
                             router->nav.ctx, router->nav.app_state, router,
                             router->nav.mount_host, &screen_dom);
  if (rc != UI_ERROR_NONE) {
    return ui_runtime_router_record_err(router, rc);
  }
  *out_view = screen_dom;
  return CFC_OK;
}

/**
 * @brief Arena/destroy cleanup releasing cfc_router_t and any heap route
 * bindings.
 *
 * @param user_data Pointer to struct ui_runtime_router.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_runtime_router_cleanup_destroy(void *user_data) {
  struct ui_runtime_router *router = (struct ui_runtime_router *)user_data;

  if (!router->cfc) {
    return UI_ERROR_NONE;
  }

  router->in_navigation = 0;
  if (!router->arena) {
    struct ui_runtime_route_binding *curr = router->head;
    while (curr) {
      struct ui_runtime_route_binding *next = curr->next;
      C_MULTIPLATFORM_FREE(curr->norm_path);
      C_MULTIPLATFORM_FREE(curr);
      curr = next;
    }
    router->head = NULL;
  }

  return ui_error_map_cfc(cfc_router_destroy(&router->cfc));
}

/**
 * @brief Creates and attaches the underlying cfc_router_t onto an allocated
 * runtime router instance.
 *
 * @param router Non-NULL allocated runtime router.
 * @param graph Non-NULL reactive signal graph.
 * @param alloc_rc Status returned by allocator initialization.
 * @param out_router Non-NULL output pointer receiving router on success.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
ui_runtime_router_finish_create(struct ui_runtime_router *router,
                                cfc_signal_graph_t *graph, ui_error_t alloc_rc,
                                struct ui_runtime_router **out_router) {
  cfc_router_options_t opts;
  cfc_view_ops_t view_ops;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  memset(&view_ops, 0, sizeof(view_ops));
  view_ops.adapter_ctx = router;
  view_ops.mount_fn = ui_runtime_router_view_mount;
  view_ops.unmount_fn = ui_runtime_router_view_unmount;
  view_ops.destroy_fn = ui_runtime_router_view_destroy;

  memset(&opts, 0, sizeof(opts));
  opts.alloc = &router->alloc;
  opts.signal_graph = graph;
  opts.retention = CFC_STACK_DESTROY_ON_PUSH;

  cfc_rc = cfc_router_create(&view_ops, &opts, &router->cfc);
  if (cfc_rc != CFC_OK) {
    if (!router->arena) {
      C_MULTIPLATFORM_FREE(router);
    }
    return ui_error_map_cfc(cfc_rc);
  }

  if (router->arena) {
    rc = ui_arena_register_cleanup(router->arena,
                                   ui_runtime_router_cleanup_destroy, router);
    if (rc != UI_ERROR_NONE) {
      return ui_error_coalesce_cfc(rc, cfc_router_destroy(&router->cfc));
    }
  }

  *out_router = router;
  return alloc_rc;
}

ui_error_t ui_runtime_router_create(struct ui_arena *arena,
                                    struct ui_runtime_router **out_router) {
  cfc_signal_graph_t *graph = NULL;
  struct ui_runtime_router *router = NULL;
  ui_error_t rc;

  if (!out_router) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_router = NULL;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (arena) {
    void *raw = NULL;
    rc = ui_arena_alloc(arena, sizeof(struct ui_runtime_router), sizeof(void *),
                        &raw);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    router = (struct ui_runtime_router *)raw;
    memset(router, 0, sizeof(*router));
    router->arena = arena;
    return ui_runtime_router_finish_create(
        router, graph, ui_arena_as_cfc_allocator(arena, &router->alloc),
        out_router);
  }

  router = (struct ui_runtime_router *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_runtime_router));
  if (!router) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(router, 0, sizeof(*router));
  router->alloc = g_ui_cfc_allocator;
  return ui_runtime_router_finish_create(router, graph, UI_ERROR_NONE,
                                         out_router);
}

ui_error_t ui_runtime_router_destroy(struct ui_runtime_router *router) {
  ui_error_t rc;

  if (!router) {
    return UI_ERROR_NONE;
  }

  rc = ui_runtime_router_cleanup_destroy(router);
  if (!router->arena) {
    C_MULTIPLATFORM_FREE(router);
  }
  return rc;
}

ui_error_t ui_runtime_router_register_route(struct ui_runtime_router *router,
                                            const char *path,
                                            struct ui_runtime_node *root_node) {
  struct ui_runtime_route_binding *curr;
  struct ui_runtime_route_binding *binding = NULL;
  char *norm_path = NULL;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  if (!router || !path || !root_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_router_normalize_uri(&router->alloc, path, CFC_FALSE, &norm_path,
                                    NULL, NULL);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  for (curr = router->head; curr != NULL; curr = curr->next) {
    if (strcmp(curr->norm_path, norm_path) == 0) {
      curr->root_node = root_node;
      return ui_error_map_cfc(
          cfc_alloc_free(&router->alloc, (void **)&norm_path));
    }
  }

  if (router->arena) {
    void *raw = NULL;
    rc = ui_arena_alloc(router->arena, sizeof(struct ui_runtime_route_binding),
                        sizeof(void *), &raw);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    binding = (struct ui_runtime_route_binding *)raw;
  } else {
    binding = (struct ui_runtime_route_binding *)C_MULTIPLATFORM_MALLOC(
        sizeof(struct ui_runtime_route_binding));
    if (!binding) {
      C_MULTIPLATFORM_FREE(norm_path);
      return UI_ERROR_OUT_OF_MEMORY;
    }
  }

  binding->owner = router;
  binding->norm_path = norm_path;
  binding->root_node = root_node;
  binding->next = router->head;

  cfc_rc = cfc_router_register(router->cfc, norm_path,
                               ui_runtime_router_factory_bridge, binding);
  if (cfc_rc != CFC_OK) {
    if (!router->arena) {
      C_MULTIPLATFORM_FREE(norm_path);
      C_MULTIPLATFORM_FREE(binding);
    }
    return ui_error_map_cfc(cfc_rc);
  }

  router->head = binding;
  return UI_ERROR_NONE;
}

ui_error_t ui_runtime_router_load_manifest(
    struct ui_runtime_router *router,
    const struct ui_runtime_app_manifest *manifest) {
  const struct ui_runtime_route_def *r;
  ui_error_t rc;

  if (!router || !manifest) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  r = manifest->routes;
  while (r) {
    if (r->path && r->root_node) {
      rc = ui_runtime_router_register_route(router, r->path, r->root_node);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
    r = r->next;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_runtime_router_navigate(struct ui_runtime_router *router,
                                      const char *path,
                                      struct ui_dom_node *mount_host,
                                      struct ui_component_registry *registry,
                                      struct ui_dynamic_context *ctx,
                                      struct ui_app_state_registry *app_state) {
  cfc_error_e cfc_rc;

  if (!router || !path || !mount_host) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  router->nav.mount_host = mount_host;
  router->nav.registry = registry;
  router->nav.ctx = ctx;
  router->nav.app_state = app_state;
  router->in_navigation = 1;

  cfc_rc = cfc_router_navigate(router->cfc, path);
  if (cfc_rc != CFC_OK) {
    router->in_navigation = 0;
    return ui_runtime_router_consume_err(router, cfc_rc);
  }
  router->in_navigation = 0;
  return UI_ERROR_NONE;
}

ui_error_t ui_runtime_router_pop(struct ui_runtime_router *router,
                                 struct ui_dom_node *mount_host,
                                 struct ui_component_registry *registry,
                                 struct ui_dynamic_context *ctx,
                                 struct ui_app_state_registry *app_state) {
  cfc_error_e cfc_rc;

  if (!router || !mount_host) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  router->nav.mount_host = mount_host;
  router->nav.registry = registry;
  router->nav.ctx = ctx;
  router->nav.app_state = app_state;
  router->in_navigation = 1;

  cfc_rc = cfc_router_back(router->cfc);
  if (cfc_rc != CFC_OK) {
    router->in_navigation = 0;
    if (cfc_rc == CFC_ERR_EMPTY_STACK) {
      return UI_ERROR_NOT_FOUND;
    }
    return ui_runtime_router_consume_err(router, cfc_rc);
  }
  router->in_navigation = 0;
  return UI_ERROR_NONE;
}

ui_error_t
ui_runtime_router_get_current_route(const struct ui_runtime_router *router,
                                    const char **out_path) {
  if (!router || !out_path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_router_get_current_path(router->cfc, out_path));
}

ui_error_t ui_runtime_router_get_cfc(const struct ui_runtime_router *router,
                                     cfc_router_t **out_cfc_router) {
  if (!router || !out_cfc_router) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_router = router->cfc;
  return UI_ERROR_NONE;
}
