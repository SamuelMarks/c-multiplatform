/**
 * @file test_ui_router.c
 * @brief Exhaustive greatest.h unit tests for ui_router backed by cfc_router_t.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_event.h"
#include "../include/ui_router.h"
/* clang-format on */

extern int g_malloc_fail_countdown;
extern int g_component_mock_fail;

struct route_probe {
  int calls;
  char last_path[128];
  char last_id[64];
  char last_wild[64];
  char last_tab[64];
  char last_frag[64];
  void *last_state;
  int has_missing_param_null;
};

static void copy_probe_str(char *dst, size_t cap, const char *src) {
  const char *s = src ? src : "";
#if defined(_MSC_VER)
  strncpy_s(dst, cap, s, _TRUNCATE);
#else
  strncpy(dst, s, cap - 1);
  dst[cap - 1] = '\0';
#endif
}

static ui_error_t probe_factory(const struct ui_route_request *req,
                                void *user_data,
                                struct ui_component **out_screen) {
  struct route_probe *p = (struct route_probe *)user_data;
  const char *val = NULL;
  ui_error_t rc;

  if (p) {
    p->calls += 1;
    rc = ui_route_request_get_path(req, &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    copy_probe_str(p->last_path, sizeof(p->last_path), val);

    rc = ui_route_request_get_param(req, "id", &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    copy_probe_str(p->last_id, sizeof(p->last_id), val);

    rc = ui_route_request_get_param(req, "rest", &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    copy_probe_str(p->last_wild, sizeof(p->last_wild), val);

    val = "sentinel";
    rc = ui_route_request_get_param(req, "nonexistent", &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    p->has_missing_param_null = (val == NULL) ? 1 : 0;

    rc = ui_route_request_get_query(req, "tab", &val);
    if (rc == UI_ERROR_NONE && val) {
      copy_probe_str(p->last_tab, sizeof(p->last_tab), val);
    } else if (rc == UI_ERROR_NOT_FOUND) {
      p->last_tab[0] = '\0';
    } else {
      return rc;
    }

    rc = ui_route_request_get_fragment(req, &val);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    copy_probe_str(p->last_frag, sizeof(p->last_frag), val);

    rc = ui_route_request_get_state(req, &p->last_state);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  return ui_component_create(out_screen);
}

static ui_error_t failing_factory(const struct ui_route_request *req,
                                  void *user_data,
                                  struct ui_component **out_screen) {
  const struct ui_route_request *ur = req;
  void *ud = user_data;
  struct ui_component **us = out_screen;
  req = ur;
  user_data = ud;
  out_screen = us;
  return UI_ERROR_IO_FAILED;
}

struct guard_ctx {
  int mode; /* 0 = allow, 1 = block /admin, 2 = redirect /admin -> /login, 3 =
               err */
  int deactivate_block;
};

static ui_error_t test_activate_guard(const char *from_path,
                                      const char *to_path, void *user_data,
                                      enum ui_route_guard_action *out_action,
                                      char *redirect_buf,
                                      size_t redirect_buf_cap) {
  struct guard_ctx *g = (struct guard_ctx *)user_data;
  const char *uf = from_path;
  from_path = uf;

  if (g->mode == 3) {
    return UI_ERROR_AUTH_FAILED;
  }
  if (strcmp(to_path, "/admin") == 0) {
    if (g->mode == 1) {
      *out_action = UI_ROUTE_GUARD_BLOCK;
      return UI_ERROR_NONE;
    }
    if (g->mode == 2 && redirect_buf_cap > 7) {
      copy_probe_str(redirect_buf, redirect_buf_cap, "/login");
      *out_action = UI_ROUTE_GUARD_REDIRECT;
      return UI_ERROR_NONE;
    }
  }
  *out_action = UI_ROUTE_GUARD_ALLOW;
  return UI_ERROR_NONE;
}

static ui_error_t test_deactivate_guard(const char *from_path,
                                        const char *to_path, void *user_data,
                                        enum ui_route_guard_action *out_action,
                                        char *redirect_buf,
                                        size_t redirect_buf_cap) {
  struct guard_ctx *g = (struct guard_ctx *)user_data;
  const char *uf = from_path;
  const char *ut = to_path;
  char *urb = redirect_buf;
  size_t uc = redirect_buf_cap;
  from_path = uf;
  to_path = ut;
  redirect_buf = urb;
  redirect_buf_cap = uc;

  *out_action =
      g->deactivate_block ? UI_ROUTE_GUARD_BLOCK : UI_ROUTE_GUARD_ALLOW;
  return UI_ERROR_NONE;
}

TEST test_router_invalid_args_and_prebuilt_stack(void) {
  struct ui_router *router = NULL;
  struct ui_component *s1 = NULL;
  struct ui_component *s2 = NULL;
  struct ui_component *s3 = NULL;
  struct ui_component *cur = NULL;
  const char *str = NULL;
  void *st = NULL;
  size_t depth = 99;
  cfc_router_t *cfc = NULL;
  struct ui_event ev;
  const struct ui_route_request *fake_req =
      (const struct ui_route_request *)0x1;

  memset(&ev, 0, sizeof(ev));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_create(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_add_route(NULL, "/a", probe_factory, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_add_can_activate_guard(NULL, test_activate_guard, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_add_can_deactivate_guard(
                                           NULL, test_deactivate_guard, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_router_create(&router));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_add_route(router, NULL, probe_factory, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_add_route(router, "/a", NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_add_can_activate_guard(router, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_add_can_deactivate_guard(router, NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_navigate(NULL, "/a"));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_navigate(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_push(NULL, s1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_push(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_pop(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_back(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_forward(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_replace(NULL, s1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_replace(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_current(NULL, &cur));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_current(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_current_path(NULL, &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_router_get_current_path(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_stack_depth(NULL, &depth));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_stack_depth(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_process_event(NULL, &ev));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_process_event(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_install_os_hooks(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_cfc(NULL, &cfc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_router_get_cfc(router, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_cfc(router, &cfc));
  ASSERT(cfc != NULL);

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_param(NULL, "a", &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_param(fake_req, NULL, &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_param(fake_req, "a", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_query(NULL, "a", &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_query(fake_req, NULL, &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_query(fake_req, "a", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_route_request_get_path(NULL, &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_path(fake_req, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_fragment(NULL, &str));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_fragment(fake_req, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_route_request_get_state(NULL, &st));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_route_request_get_state(fake_req, NULL));

  /* Empty stack queries */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_stack_depth(router, &depth));
  ASSERT_EQ(0u, depth);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_router_get_current(router, &cur));
  ASSERT_EQ(NULL, cur);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_router_get_current_path(router, &str));
  ASSERT_EQ(UI_ERROR_QUEUE_EMPTY, ui_router_pop(router));
  ASSERT_EQ(UI_ERROR_QUEUE_EMPTY, ui_router_back(router));
  ASSERT_EQ(UI_ERROR_QUEUE_EMPTY, ui_router_forward(router));

  /* Push / Replace / Pop prebuilt components */
  ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s1));
  ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s2));
  ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s3));

  ASSERT_EQ(UI_ERROR_NONE, ui_router_push(router, s1));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current(router, &cur));
  ASSERT_EQ(s1, cur);
  ASSERT_EQ(UI_ERROR_NONE, ui_router_push(router, s2));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_replace(router, s3));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current(router, &cur));
  ASSERT_EQ(s3, cur);

  ASSERT_EQ(UI_ERROR_NONE, ui_router_pop(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current(router, &cur));
  ASSERT_EQ(s1, cur);

  ASSERT_EQ(UI_ERROR_NONE, ui_router_pop(router));
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_router_get_current(router, &cur));
  ASSERT_EQ(NULL, cur);
  ASSERT_EQ(UI_ERROR_QUEUE_EMPTY, ui_router_pop(router));

  /* Replace on empty stack pushes */
  ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s1));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_replace(router, s1));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current(router, &cur));
  ASSERT_EQ(s1, cur);

  ASSERT_EQ(UI_ERROR_NONE, ui_router_destroy(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_router_matching_guards_history_and_deeplinks(void) {
  struct ui_router *router = NULL;
  struct route_probe probe;
  struct guard_ctx gctx;
  struct ui_event ev;
  const char *cur_path = NULL;
  size_t depth = 0;
  int state_token = 777;

  memset(&probe, 0, sizeof(probe));
  memset(&gctx, 0, sizeof(gctx));
  memset(&ev, 0, sizeof(ev));

  ASSERT_EQ(UI_ERROR_NONE, ui_router_create(&router));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_install_os_hooks(router));

  ASSERT_EQ(UI_ERROR_NONE, ui_router_add_route(router, "/settings/profile/:id",
                                               probe_factory, &probe));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/docs/*rest", probe_factory, &probe));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/login", probe_factory, &probe));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/admin", probe_factory, &probe));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/fail", failing_factory, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_router_add_can_activate_guard(
                               router, test_activate_guard, &gctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_add_can_deactivate_guard(
                               router, test_deactivate_guard, &gctx));

  /* Percent-decoded param, query (+ as space), fragment, and state */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_navigate_with_state(
                router, "/settings/profile/user%2042?tab=my+bio#sec%201",
                &state_token));
  ASSERT_EQ(1, probe.calls);
  ASSERT_STR_EQ("/settings/profile/user%2042", probe.last_path);
  ASSERT_STR_EQ("user 42", probe.last_id);
  ASSERT_STR_EQ("my bio", probe.last_tab);
  ASSERT_STR_EQ("sec 1", probe.last_frag);
  ASSERT_EQ(&state_token, probe.last_state);
  ASSERT_EQ(1, probe.has_missing_param_null);

  /* Wildcard route */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_navigate(router, "/docs/api/v2/ref"));
  ASSERT_STR_EQ("api/v2/ref", probe.last_wild);

  /* Back and Forward history traversal */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_back(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current_path(router, &cur_path));
  ASSERT_STR_EQ("/settings/profile/user%2042", cur_path);
  ASSERT_EQ(UI_ERROR_NONE, ui_router_forward(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current_path(router, &cur_path));
  ASSERT_STR_EQ("/docs/api/v2/ref", cur_path);

  /* Unmatched & failing factory */
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_router_navigate(router, "/unknown"));
  ASSERT_EQ(UI_ERROR_IO_FAILED, ui_router_navigate(router, "/fail"));

  /* Guard BLOCK, REDIRECT, error percolation, and deactivate BLOCK */
  gctx.mode = 1;
  ASSERT_EQ(UI_ERROR_GUARD_BLOCKED, ui_router_navigate(router, "/admin"));
  gctx.mode = 2;
  ASSERT_EQ(UI_ERROR_NONE, ui_router_navigate(router, "/admin"));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current_path(router, &cur_path));
  ASSERT_STR_EQ("/login", cur_path);
  gctx.mode = 3;
  ASSERT_EQ(UI_ERROR_AUTH_FAILED, ui_router_navigate(router, "/admin"));
  gctx.mode = 0;

  gctx.deactivate_block = 1;
  ASSERT_EQ(UI_ERROR_GUARD_BLOCKED, ui_router_back(router));
  ASSERT_EQ(UI_ERROR_GUARD_BLOCKED, ui_router_pop(router));
  gctx.deactivate_block = 0;

  /* Guard blocking forward traversal */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_back(router));
  gctx.deactivate_block = 1;
  ASSERT_EQ(UI_ERROR_GUARD_BLOCKED, ui_router_forward(router));
  gctx.deactivate_block = 0;
  ASSERT_EQ(UI_ERROR_NONE, ui_router_forward(router));

  /* Deep link OS event (matched and unmatched) */
  ev.type = UI_EVENT_OS_DEEP_LINK;
  copy_probe_str(ev.event_data.deep_link.uri,
                 sizeof(ev.event_data.deep_link.uri),
                 "myapp://app/settings/profile/99?tab=sec");
  ASSERT_EQ(UI_ERROR_NONE, ui_router_process_event(router, &ev));
  ASSERT_STR_EQ("99", probe.last_id);
  ASSERT_STR_EQ("sec", probe.last_tab);

  copy_probe_str(ev.event_data.deep_link.uri,
                 sizeof(ev.event_data.deep_link.uri),
                 "myapp://app/unmatched_route");
  ASSERT_EQ(UI_ERROR_NOT_FOUND, ui_router_process_event(router, &ev));

  ev.type = UI_EVENT_MOUSE_DOWN;
  ASSERT_EQ(UI_ERROR_NONE, ui_router_process_event(router, &ev));

  /* Pop all the way down to 0 so ui_router_build_cfc replays routes, guards,
   * and os_hooks_installed! */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_stack_depth(router, &depth));
  while (depth > 0) {
    ASSERT_EQ(UI_ERROR_NONE, ui_router_pop(router));
    ASSERT_EQ(UI_ERROR_NONE, ui_router_get_stack_depth(router, &depth));
  }
  /* Verify replayed routes & guards still work after root pop */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_navigate(router, "/login"));

  ASSERT_EQ(UI_ERROR_NONE, ui_router_destroy(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_router_oom(void) {
  struct ui_router *router = NULL;
  struct guard_ctx gctx;
  ui_error_t rc;
  int step;

  memset(&gctx, 0, sizeof(gctx));

  for (step = 0; step <= 8; ++step) {
    router = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_router_create(&router);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_router_destroy(router));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_router_create(&router));
  for (step = 0; step <= 5; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_router_add_route(router, "/oom/:id", probe_factory, NULL);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }
  for (step = 0; step <= 3; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_router_add_can_activate_guard(router, test_activate_guard, &gctx);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/user/:id", probe_factory, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_add_can_deactivate_guard(
                               router, test_deactivate_guard, &gctx));
  for (step = 0; step <= 14; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_router_navigate(router, "/user/123?tab=profile#top");
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }

  /* OOM on push and replace */
  for (step = 0; step <= 5; ++step) {
    struct ui_component *comp = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&comp));
    g_malloc_fail_countdown = step;
    rc = ui_router_push(router, comp);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }
  for (step = 0; step <= 5; ++step) {
    struct ui_component *comp = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&comp));
    g_malloc_fail_countdown = step;
    rc = ui_router_replace(router, comp);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }

  /* OOM on root pop (depth == 1) when replaying routes and guards */
  {
    size_t depth = 0;
    ASSERT_EQ(UI_ERROR_NONE, ui_router_get_stack_depth(router, &depth));
    while (depth > 1) {
      ASSERT_EQ(UI_ERROR_NONE, ui_router_pop(router));
      ASSERT_EQ(UI_ERROR_NONE, ui_router_get_stack_depth(router, &depth));
    }
    for (step = 0; step <= 25; ++step) {
      ASSERT_EQ(UI_ERROR_NONE, ui_router_get_stack_depth(router, &depth));
      if (depth == 0) {
        ASSERT_EQ(UI_ERROR_NONE, ui_router_navigate(router, "/user/1"));
      }
      g_malloc_fail_countdown = step;
      rc = ui_router_pop(router);
      g_malloc_fail_countdown = -1;
      ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
    }
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_router_destroy(router));

  /* View destroy failure paths in pop (depth == 1) and destroy (2 screens) */
  {
    struct ui_component *s1 = NULL;
    struct ui_component *s2 = NULL;
    struct ui_dom_node *n1 = NULL;
    struct ui_dom_node *n2 = NULL;

    ASSERT_EQ(UI_ERROR_NONE, ui_router_create(&router));
    ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s1));
    ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n1));
    s1->shadow_root = n1;
    ASSERT_EQ(UI_ERROR_NONE, ui_router_push(router, s1));

    g_component_mock_fail = 20;
    ASSERT_EQ(UI_ERROR_UNKNOWN, ui_router_pop(router));
    g_component_mock_fail = 0;
    ASSERT_EQ(UI_ERROR_NONE, ui_component_destroy(s1));

    s1 = NULL;
    n1 = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s1));
    ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n1));
    s1->shadow_root = n1;
    ASSERT_EQ(UI_ERROR_NONE, ui_component_create(&s2));
    ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &n2));
    s2->shadow_root = n2;

    ASSERT_EQ(UI_ERROR_NONE, ui_router_push(router, s1));
    ASSERT_EQ(UI_ERROR_NONE, ui_router_push(router, s2));

    g_component_mock_fail = 20;
    ASSERT_EQ(UI_ERROR_UNKNOWN, ui_router_destroy(router));
    g_component_mock_fail = 0;
    ASSERT_EQ(UI_ERROR_NONE, ui_component_destroy(s2));
    ASSERT_EQ(UI_ERROR_NONE, ui_component_destroy(s1));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

SUITE(ui_router_suite) {
  RUN_TEST(test_router_invalid_args_and_prebuilt_stack);
  RUN_TEST(test_router_matching_guards_history_and_deeplinks);
  RUN_TEST(test_router_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_router_suite);
  GREATEST_MAIN_END();
}
