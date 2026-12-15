/**
 * @file ui_router.c
 * @brief Screen navigation router adapter backed by c-frontend-core
 * (cfc/router.h) configured with CFC_STACK_KEEP_ALIVE_ON_PUSH.
 */

/* clang-format off */
#include <string.h>
#include "../include/ui_router.h"
#include "../include/ui_event.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_route_binding
 * @brief Adapter binding forwarding cfc_route_factory_fn to ui_route_factory_t.
 */
struct ui_route_binding {
  struct ui_router *owner;    /**< Owning UI router instance. */
  char *pattern;              /**< Heap-copied pattern for stack reset. */
  ui_route_factory_t factory; /**< Registered UI screen factory. */
  void *user_data;            /**< Opaque user context for factory. */
  struct ui_route_binding
      *next; /**< Next route binding in registration list. */
};

/**
 * @struct ui_guard_binding
 * @brief Adapter binding forwarding cfc_route_guard_fn to ui_route_guard_fn.
 */
struct ui_guard_binding {
  struct ui_router *owner;    /**< Owning UI router instance. */
  ui_route_guard_fn guard_fn; /**< Registered UI guard callback. */
  void *user_data;            /**< Opaque user context for guard_fn. */
  int is_deactivate;          /**< Non-zero for can_deactivate guard. */
  struct ui_guard_binding
      *next; /**< Next guard binding in registration list. */
};

/**
 * @struct ui_router
 * @brief Concrete UI router wrapping cfc_router_t.
 */
struct ui_router {
  cfc_router_t *cfc;                    /**< Underlying cfc_router_t handle. */
  struct ui_route_binding *routes_head; /**< Head of route bindings list. */
  struct ui_route_binding *routes_tail; /**< Tail of route bindings list. */
  struct ui_guard_binding *guards_head; /**< Head of guard bindings list. */
  struct ui_guard_binding *guards_tail; /**< Tail of guard bindings list. */
  ui_error_t last_cb_err;               /**< Captured exact callback error. */
  int os_hooks_installed;               /**< Non-zero after install_os_hooks. */
};

/**
 * @brief Installs platform history hooks onto a validated non-NULL
 * `cfc_router_t *`.
 *
 * @param cfc Non-NULL `cfc_router_t *`.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_router_install_hooks_destroy(cfc_router_t *cfc) {
  return ui_error_map_cfc(cfc_router_install_platform_hooks(cfc));
}

/**
 * @brief Records a non-zero UI callback error on router and converts to cfc.
 *
 * @param router Non-NULL UI router.
 * @param err Non-zero UI error status.
 * @return Mapped cfc_error_e enumerator.
 */
static cfc_error_e ui_router_record_cb_err(struct ui_router *router,
                                           ui_error_t err) {
  if (router->last_cb_err == UI_ERROR_NONE) {
    router->last_cb_err = err;
  }
  return ui_error_to_cfc(err);
}

/**
 * @brief Consumes any captured UI callback error or maps cfc_err to ui_error_t.
 *
 * @param router Non-NULL UI router.
 * @param cfc_err Error status returned by cfc_router_*.
 * @return Exact ui_error_t status.
 */
static ui_error_t ui_router_consume_err(struct ui_router *router,
                                        cfc_error_e cfc_err) {
  ui_error_t captured = router->last_cb_err;
  router->last_cb_err = UI_ERROR_NONE;
  if (captured != UI_ERROR_NONE) {
    return captured;
  }
  return ui_error_map_cfc(cfc_err);
}

/**
 * @brief cfc_view_ops_t destroy_fn adapter releasing a struct ui_component *.
 *
 * @param view Non-NULL pointer to struct ui_component.
 * @param adapter_ctx Pointer to owning struct ui_router.
 * @return CFC_OK on success, or mapped cfc_error_e on destroy failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_router_view_destroy(void *view,
                                                         void *adapter_ctx) {
  struct ui_router *router = (struct ui_router *)adapter_ctx;
  ui_error_t rc;

  rc = ui_component_destroy((struct ui_component *)view);
  if (rc != UI_ERROR_NONE) {
    return ui_router_record_cb_err(router, rc);
  }
  return CFC_OK;
}

/**
 * @brief Bridges cfc_route_factory_fn to a registered ui_route_factory_t.
 *
 * @param req Incoming cfc_route_request_t pointer.
 * @param userdata Pointer to struct ui_route_binding.
 * @param out_view Output pointer receiving struct ui_component *.
 * @return CFC_OK on success, or mapped cfc_error_e on factory failure.
 */
static CFC_NO_DISCARD cfc_error_e ui_router_factory_bridge(
    const cfc_route_request_t *req, void *userdata, void **out_view) {
  struct ui_route_binding *b = (struct ui_route_binding *)userdata;
  struct ui_component *screen = NULL;
  ui_error_t rc;

  /** @cond */
#define UI_ROUTER_CALL_FACTORY(binding, r, ps)                                 \
  (binding)->factory((const struct ui_route_request *)(r),                     \
                     (binding)->user_data, (ps))
  /** @endcond */
  rc = UI_ROUTER_CALL_FACTORY(b, req, &screen);
  if (rc != UI_ERROR_NONE) {
    return ui_router_record_cb_err(b->owner, rc);
  }
  *out_view = screen;
  return CFC_OK;
}

/**
 * @brief Bridges cfc_route_guard_fn to a registered ui_route_guard_fn.
 *
 * @param from_path Current active normalized path.
 * @param to_path Target normalized path.
 * @param userdata Pointer to struct ui_guard_binding.
 * @param out_action Output cfc_guard_action_e decision.
 * @param redirect_buf Redirect URI buffer.
 * @param redirect_buf_cap Capacity of redirect_buf.
 * @return CFC_OK on success, or mapped cfc_error_e on guard failure.
 */
static CFC_NO_DISCARD cfc_error_e
ui_router_guard_bridge(const char *from_path, const char *to_path,
                       void *userdata, cfc_guard_action_e *out_action,
                       char *redirect_buf, size_t redirect_buf_cap) {
  struct ui_guard_binding *g = (struct ui_guard_binding *)userdata;
  enum ui_route_guard_action ui_act = UI_ROUTE_GUARD_ALLOW;
  ui_error_t rc;

  /** @cond */
#define UI_ROUTER_CALL_GUARD(gb, fp, tp, pa, rb, rbc)                          \
  (gb)->guard_fn((fp), (tp), (gb)->user_data, (pa), (rb), (rbc))
  /** @endcond */
  rc = UI_ROUTER_CALL_GUARD(g, from_path, to_path, &ui_act, redirect_buf,
                            redirect_buf_cap);
  if (rc != UI_ERROR_NONE) {
    return ui_router_record_cb_err(g->owner, rc);
  }
  if (ui_act == UI_ROUTE_GUARD_BLOCK) {
    *out_action = CFC_GUARD_BLOCK;
  } else if (ui_act == UI_ROUTE_GUARD_REDIRECT) {
    *out_action = CFC_GUARD_REDIRECT;
  } else {
    *out_action = CFC_GUARD_ALLOW;
  }
  return CFC_OK;
}

/**
 * @brief Instantiates a fresh underlying cfc_router_t configured with
 * CFC_STACK_KEEP_ALIVE_ON_PUSH and replays any registered routes and guards.
 *
 * @param router Non-NULL owning UI router.
 * @param out_cfc Non-NULL output pointer receiving created cfc_router_t.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t ui_router_build_cfc(struct ui_router *router,
                                      cfc_router_t **out_cfc) {
  cfc_signal_graph_t *graph = NULL;
  cfc_router_options_t opts;
  cfc_view_ops_t view_ops;
  cfc_router_t *cfc = NULL;
  struct ui_route_binding *rb = NULL;
  struct ui_guard_binding *gb = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  rc = ui_signal_get_default_graph(&graph);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  memset(&view_ops, 0, sizeof(view_ops));
  view_ops.adapter_ctx = router;
  view_ops.destroy_fn = ui_router_view_destroy;

  memset(&opts, 0, sizeof(opts));
  opts.alloc = &g_ui_cfc_allocator;
  opts.signal_graph = graph;
  opts.retention = CFC_STACK_KEEP_ALIVE_ON_PUSH;

  rc = ui_error_map_cfc(cfc_router_create(&view_ops, &opts, &cfc));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  for (rb = router->routes_head; rb != NULL; rb = rb->next) {
    rc = ui_error_map_cfc(
        cfc_router_register(cfc, rb->pattern, ui_router_factory_bridge, rb));
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  for (gb = router->guards_head; gb != NULL; gb = gb->next) {
    rc = ui_error_map_cfc(gb->is_deactivate
                              ? cfc_router_add_can_deactivate_guard(
                                    cfc, ui_router_guard_bridge, gb)
                              : cfc_router_add_can_activate_guard(
                                    cfc, ui_router_guard_bridge, gb));
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  if (router->os_hooks_installed) {
    ui_router_install_hooks_destroy(cfc);
  }

  *out_cfc = cfc;
  cfc = NULL;

cleanup:
  if (cfc != NULL) {
    rc = ui_error_coalesce_cfc_destroy(rc, cfc_router_destroy(&cfc));
  }
  return rc;
}

ui_error_t ui_route_request_get_param(const struct ui_route_request *req,
                                      const char *param_name,
                                      const char **out_param) {
  cfc_error_e cfc_rc;

  cfc_rc = cfc_route_request_get_param((const cfc_route_request_t *)req,
                                       param_name, out_param);
  if (cfc_rc != CFC_OK) {
    if (cfc_rc == CFC_ERR_NOT_FOUND) {
      return UI_ERROR_NONE;
    }
    return ui_error_map_cfc(cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_route_request_get_query(const struct ui_route_request *req,
                                      const char *query_name,
                                      const char **out_query) {
  if (!req || !query_name || !out_query) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_route_request_get_query(
      (const cfc_route_request_t *)req, query_name, out_query));
}

ui_error_t ui_route_request_get_path(const struct ui_route_request *req,
                                     const char **out_path) {
  if (!req || !out_path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_route_request_get_path((const cfc_route_request_t *)req, out_path));
}

ui_error_t ui_route_request_get_fragment(const struct ui_route_request *req,
                                         const char **out_fragment) {
  if (!req || !out_fragment) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_route_request_get_fragment(
      (const cfc_route_request_t *)req, out_fragment));
}

ui_error_t ui_route_request_get_state(const struct ui_route_request *req,
                                      void **out_state) {
  if (!req || !out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_route_request_get_state((const cfc_route_request_t *)req, out_state));
}

ui_error_t ui_router_create(struct ui_router **out_router) {
  struct ui_router *router = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_router) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_router = NULL;

  router = (struct ui_router *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_router));
  if (!router) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(router, 0, sizeof(*router));

  rc = ui_router_build_cfc(router, &router->cfc);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_router = router;
  router = NULL;

cleanup:
  if (router != NULL) {
    C_MULTIPLATFORM_FREE(router);
  }
  return rc;
}

/**
 * @brief Releases all heap route and guard binding structs owned by router.
 *
 * @param router Non-NULL router.
 */
#define UI_ROUTER_FREE_BINDINGS(router)                                        \
  do {                                                                         \
    struct ui_route_binding *rb_it = (router)->routes_head;                    \
    struct ui_guard_binding *gb_it = (router)->guards_head;                    \
    while (rb_it) {                                                            \
      struct ui_route_binding *next_rb = rb_it->next;                          \
      C_MULTIPLATFORM_FREE(rb_it->pattern);                                    \
      C_MULTIPLATFORM_FREE(rb_it);                                             \
      rb_it = next_rb;                                                         \
    }                                                                          \
    while (gb_it) {                                                            \
      struct ui_guard_binding *next_gb = gb_it->next;                          \
      C_MULTIPLATFORM_FREE(gb_it);                                             \
      gb_it = next_gb;                                                         \
    }                                                                          \
  } while (0)

ui_error_t ui_router_destroy(struct ui_router *router) {
  ui_error_t err = UI_ERROR_NONE;

  if (!router) {
    return UI_ERROR_NONE;
  }

  UI_ROUTER_FREE_BINDINGS(router);
  err = ui_router_consume_err(router, cfc_router_destroy(&router->cfc));
  if (err != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(router);
    return err;
  }

  C_MULTIPLATFORM_FREE(router);
  return UI_ERROR_NONE;
}

ui_error_t ui_router_add_route(struct ui_router *router, const char *pattern,
                               ui_route_factory_t factory, void *user_data) {
  struct ui_route_binding *b = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!router || !pattern || !factory) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  b = (struct ui_route_binding *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_route_binding));
  if (!b) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(b, 0, sizeof(*b));
  b->owner = router;
  b->pattern = C_MULTIPLATFORM_STRDUP(pattern);
  if (!b->pattern) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  b->factory = factory;
  b->user_data = user_data;
  b->next = NULL;

  rc = ui_error_map_cfc(
      cfc_router_register(router->cfc, pattern, ui_router_factory_bridge, b));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (router->routes_tail) {
    router->routes_tail->next = b;
  } else {
    router->routes_head = b;
  }
  router->routes_tail = b;
  b = NULL;

cleanup:
  if (b != NULL) {
    C_MULTIPLATFORM_FREE(b->pattern);
    C_MULTIPLATFORM_FREE(b);
  }
  return rc;
}

/**
 * @brief Internal helper registering either a can_activate or can_deactivate
 * route guard.
 *
 * @param router Target router.
 * @param guard_fn Guard callback.
 * @param user_data User context.
 * @param is_deactivate Non-zero for can_deactivate, 0 for can_activate.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t ui_router_add_guard_internal(struct ui_router *router,
                                               ui_route_guard_fn guard_fn,
                                               void *user_data,
                                               int is_deactivate) {
  struct ui_guard_binding *g;
  cfc_error_e cfc_rc;

  if (!router || !guard_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  g = (struct ui_guard_binding *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_guard_binding));
  if (!g) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  g->owner = router;
  g->guard_fn = guard_fn;
  g->user_data = user_data;
  g->is_deactivate = is_deactivate;
  g->next = NULL;

  cfc_rc = is_deactivate
               ? cfc_router_add_can_deactivate_guard(router->cfc,
                                                     ui_router_guard_bridge, g)
               : cfc_router_add_can_activate_guard(router->cfc,
                                                   ui_router_guard_bridge, g);
  if (cfc_rc != CFC_OK) {
    C_MULTIPLATFORM_FREE(g);
    return ui_error_map_cfc(cfc_rc);
  }

  if (router->guards_tail) {
    router->guards_tail->next = g;
  } else {
    router->guards_head = g;
  }
  router->guards_tail = g;
  return UI_ERROR_NONE;
}

ui_error_t ui_router_add_can_activate_guard(struct ui_router *router,
                                            ui_route_guard_fn guard_fn,
                                            void *user_data) {
  return ui_router_add_guard_internal(router, guard_fn, user_data, 0);
}

ui_error_t ui_router_add_can_deactivate_guard(struct ui_router *router,
                                              ui_route_guard_fn guard_fn,
                                              void *user_data) {
  return ui_router_add_guard_internal(router, guard_fn, user_data, 1);
}

ui_error_t ui_router_navigate_with_state(struct ui_router *router,
                                         const char *path, void *state) {
  cfc_error_e cfc_rc;

  if (!router || !path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_router_navigate_with_state(router->cfc, path, state, NULL);
  if (cfc_rc != CFC_OK) {
    return ui_router_consume_err(router, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_navigate(struct ui_router *router, const char *path) {
  return ui_router_navigate_with_state(router, path, NULL);
}

ui_error_t ui_router_push(struct ui_router *router,
                          struct ui_component *screen) {
  cfc_error_e cfc_rc;

  if (!router || !screen) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_router_push_view(router->cfc, "/__pushed", screen);
  if (cfc_rc != CFC_OK) {
    return ui_router_consume_err(router, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_pop(struct ui_router *router) {
  size_t depth = 0;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  cfc_rc = cfc_router_get_stack_depth(router ? router->cfc : NULL, &depth);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  if (depth == 0) {
    return UI_ERROR_QUEUE_EMPTY;
  }
  if (depth >= 2) {
    cfc_rc = cfc_router_back(router->cfc);
    if (cfc_rc != CFC_OK) {
      return ui_router_consume_err(router, cfc_rc);
    }
    return UI_ERROR_NONE;
  }

  {
    cfc_router_t *fresh_cfc = NULL;
    cfc_router_t *old_cfc = router->cfc;
    cfc_error_e destroy_rc;

    rc = ui_router_build_cfc(router, &fresh_cfc);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    router->cfc = fresh_cfc;
    destroy_rc = cfc_router_destroy(&old_cfc);
    if (destroy_rc != CFC_OK) {
      return ui_router_consume_err(router, destroy_rc);
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_back(struct ui_router *router) {
  cfc_error_e cfc_rc;

  if (!router) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_router_back(router->cfc);
  if (cfc_rc != CFC_OK) {
    if (cfc_rc == CFC_ERR_EMPTY_STACK) {
      return UI_ERROR_QUEUE_EMPTY;
    }
    return ui_router_consume_err(router, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_forward(struct ui_router *router) {
  cfc_error_e cfc_rc;

  if (!router) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc = cfc_router_forward(router->cfc);
  if (cfc_rc != CFC_OK) {
    if (cfc_rc == CFC_ERR_EMPTY_STACK) {
      return UI_ERROR_QUEUE_EMPTY;
    }
    return ui_router_consume_err(router, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_replace(struct ui_router *router,
                             struct ui_component *screen) {
  cfc_error_e cfc_rc;

  if (!router || !screen) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  cfc_rc = cfc_router_replace_view(router->cfc, "/__replaced", screen);
  if (cfc_rc != CFC_OK) {
    return ui_router_consume_err(router, cfc_rc);
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_get_current(struct ui_router *router,
                                 struct ui_component **out_current) {
  void *view = NULL;
  cfc_error_e cfc_rc;

  if (!router || !out_current) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_current = NULL;

  cfc_rc = cfc_router_get_current_view(router->cfc, &view);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_current = (struct ui_component *)view;
  return UI_ERROR_NONE;
}

ui_error_t ui_router_get_current_path(const struct ui_router *router,
                                      const char **out_path) {
  if (!router || !out_path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_router_get_current_path(router->cfc, out_path));
}

ui_error_t ui_router_get_stack_depth(const struct ui_router *router,
                                     size_t *out_depth) {
  if (!router || !out_depth) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(cfc_router_get_stack_depth(router->cfc, out_depth));
}

ui_error_t ui_router_process_event(struct ui_router *router,
                                   const struct ui_event *event) {
  cfc_error_e cfc_rc;

  if (!router || !event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (event->type == UI_EVENT_OS_DEEP_LINK) {
    cfc_rc = cfc_router_handle_deep_link(router->cfc,
                                         event->event_data.deep_link.uri);
    if (cfc_rc != CFC_OK) {
      return ui_router_consume_err(router, cfc_rc);
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_router_install_os_hooks(struct ui_router *router) {
  cfc_error_e cfc_rc;

  cfc_rc = cfc_router_install_platform_hooks(router ? router->cfc : NULL);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  router->os_hooks_installed = 1;
  return UI_ERROR_NONE;
}

ui_error_t ui_router_get_cfc(const struct ui_router *router,
                             cfc_router_t **out_cfc_router) {
  if (!router || !out_cfc_router) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_router = router->cfc;
  return UI_ERROR_NONE;
}
