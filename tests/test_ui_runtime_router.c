/**
 * @file test_ui_runtime_router.c
 * @brief Exhaustive greatest.h unit tests for ui_runtime_router backed by
 * cfc_router_t (CFC_STACK_DESTROY_ON_PUSH).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_app_state_registry.h"
#include "../include/ui_arena.h"
#include "../include/ui_component_registry.h"
#include "../include/ui_dom_node.h"
#include "../include/ui_dynamic_context.h"
#include "../include/ui_runtime_builder.h"
#include "../include/ui_runtime_router.h"
#include "../include/ui_runtime_schema.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static ui_error_t headless_factory(void **out_instance,
                                   struct ui_dom_node **out_dom_node) {
  *out_instance = (void *)0x1234;
  *out_dom_node = NULL;
  return UI_ERROR_NONE;
}

static struct ui_dom_node *g_preparent_owner = NULL;

static ui_error_t preparented_factory(void **out_instance,
                                      struct ui_dom_node **out_dom_node) {
  struct ui_dom_node *child = NULL;
  ui_error_t rc;

  *out_instance = (void *)0x5678;
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &child);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_dom_node_append_child(g_preparent_owner, child);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_dom_node = child;
  return UI_ERROR_NONE;
}

TEST test_runtime_router_arena_and_manifest(void) {
  struct ui_arena *arena = NULL;
  struct ui_runtime_router *router = NULL;
  struct ui_component_registry *registry = NULL;
  struct ui_dynamic_context *ctx = NULL;
  struct ui_app_state_registry *app_state = NULL;
  struct ui_dom_node *mount_host = NULL;
  struct ui_runtime_node home_node;
  struct ui_runtime_node survey_node;
  struct ui_runtime_node headless_node;
  struct ui_component_vtable headless_vt;
  struct ui_runtime_app_manifest manifest;
  struct ui_runtime_route_def r1;
  struct ui_runtime_route_def r_empty;
  struct ui_runtime_route_def r_no_node;
  struct ui_runtime_route_def r2;
  const char *curr_route = NULL;
  cfc_router_t *cfc = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(65536, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_component_registry_get_default(&registry));
  ASSERT_EQ(UI_ERROR_NONE, ui_dynamic_context_create(arena, &ctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_create(arena, &app_state));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &mount_host));

  memset(&home_node, 0, sizeof(home_node));
  home_node.id = (char *)"screen_home";
  home_node.type = (char *)"row";

  memset(&survey_node, 0, sizeof(survey_node));
  survey_node.id = (char *)"screen_survey";
  survey_node.type = (char *)"column";

  memset(&manifest, 0, sizeof(manifest));

  /* Invalid arguments */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_runtime_router_create(NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_register_route(NULL, "/home", &home_node));
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_create(arena, &router));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_register_route(router, NULL, &home_node));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_register_route(router, "/home", NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_load_manifest(NULL, &manifest));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_load_manifest(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_navigate(NULL, "/home", mount_host, registry, ctx,
                                       app_state));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_navigate(router, NULL, mount_host, registry, ctx,
                                       app_state));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_navigate(router, "/home", NULL, registry, ctx,
                                       app_state));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_pop(NULL, mount_host, registry, ctx, app_state));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_pop(router, NULL, registry, ctx, app_state));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_get_current_route(NULL, &curr_route));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_runtime_router_get_current_route(router, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_runtime_router_get_cfc(NULL, &cfc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_runtime_router_get_cfc(router, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_get_cfc(router, &cfc));
  ASSERT(cfc != NULL);

  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_runtime_router_get_current_route(router, &curr_route));
  ASSERT_EQ(
      UI_ERROR_NOT_FOUND,
      ui_runtime_router_pop(router, mount_host, registry, ctx, app_state));

  /* Route registration & duplicate in-place updates */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_register_route(router, "/home", &home_node));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_register_route(router, "/home", &home_node));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_register_route(router, "/survey", &survey_node));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_register_route(router, "/home", &home_node));

  /* Pre-populate mount_host with a placeholder child so clear_host runs */
  {
    struct ui_dom_node *placeholder = NULL;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &placeholder));
    ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_append_child(mount_host, placeholder));
  }

  /* Navigate /home -> /survey -> pop back to /home */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_navigate(router, "/home", mount_host, registry,
                                       ctx, app_state));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_get_current_route(router, &curr_route));
  ASSERT_STR_EQ("/home", curr_route);
  ASSERT(mount_host->first_child != NULL);

  /* Switch mount_host across transitions so unmount/destroy see external host
   */
  {
    struct ui_dom_node *alt_host = NULL;
    struct ui_dom_node *bad_child = NULL;
    struct ui_runtime_node prep_node;
    struct ui_component_vtable prep_vt;

    ASSERT_EQ(UI_ERROR_NONE,
              ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &alt_host));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_runtime_router_navigate(router, "/survey", alt_host, registry,
                                         ctx, app_state));
    ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_pop(router, mount_host, registry,
                                                   ctx, app_state));
    ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(alt_host));

    /* clear_host & append_child error branches on an isolated router */
    {
      struct ui_runtime_router *err_router = NULL;
      ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_create(arena, &err_router));
      ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_register_route(
                                   err_router, "/survey", &survey_node));
      ASSERT_EQ(UI_ERROR_NONE,
                ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &alt_host));
      ASSERT_EQ(UI_ERROR_NONE,
                ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &bad_child));
      alt_host->first_child = bad_child;
      ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
                ui_runtime_router_navigate(err_router, "/survey", alt_host,
                                           registry, ctx, app_state));
      alt_host->first_child = NULL;
      ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(bad_child));

      ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT,
                                                  &g_preparent_owner));
      memset(&prep_vt, 0, sizeof(prep_vt));
      prep_vt.factory = preparented_factory;
      ASSERT_EQ(UI_ERROR_NONE, ui_component_registry_register(
                                   registry, "preparented_widget", &prep_vt));
      memset(&prep_node, 0, sizeof(prep_node));
      prep_node.id = (char *)"screen_prep";
      prep_node.type = (char *)"preparented_widget";
      ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_register_route(
                                   err_router, "/prep", &prep_node));
      ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
                ui_runtime_router_navigate(err_router, "/prep", alt_host,
                                           registry, ctx, app_state));
      ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_destroy(err_router));
      ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(alt_host));
      ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(g_preparent_owner));
      g_preparent_owner = NULL;
    }
  }

  /* Pop at depth 1 (if first transition) or pop back to initial /home */
  while (ui_runtime_router_pop(router, mount_host, registry, ctx, app_state) ==
         UI_ERROR_NONE) {
  }
  ASSERT_EQ(
      UI_ERROR_NOT_FOUND,
      ui_runtime_router_pop(router, mount_host, registry, ctx, app_state));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_navigate(router, "/survey", mount_host, registry,
                                       ctx, app_state));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_get_current_route(router, &curr_route));
  ASSERT_STR_EQ("/survey", curr_route);

  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_pop(router, mount_host, registry,
                                                 ctx, app_state));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_get_current_route(router, &curr_route));
  ASSERT_STR_EQ("/home", curr_route);
  ASSERT(mount_host->first_child != NULL);

  ASSERT_EQ(UI_ERROR_NOT_FOUND,
            ui_runtime_router_navigate(router, "/missing", mount_host, registry,
                                       ctx, app_state));

  /* Headless route (NULL screen DOM) */
  memset(&headless_vt, 0, sizeof(headless_vt));
  headless_vt.factory = headless_factory;
  ASSERT_EQ(UI_ERROR_NONE, ui_component_registry_register(
                               registry, "headless_widget", &headless_vt));
  memset(&headless_node, 0, sizeof(headless_node));
  headless_node.id = (char *)"screen_headless";
  headless_node.type = (char *)"headless_widget";
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_register_route(router, "/headless",
                                                            &headless_node));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_navigate(router, "/headless", mount_host,
                                       registry, ctx, app_state));
  ASSERT_EQ(NULL, mount_host->first_child);

  /* Manifest loading */
  memset(&r1, 0, sizeof(r1));
  memset(&r_empty, 0, sizeof(r_empty));
  memset(&r_no_node, 0, sizeof(r_no_node));
  memset(&r2, 0, sizeof(r2));

  r1.path = (char *)"/page1";
  r1.root_node = &home_node;
  r1.next = &r_empty;

  r_empty.path = NULL;
  r_empty.root_node = NULL;
  r_empty.next = &r_no_node;

  r_no_node.path = (char *)"/no_node";
  r_no_node.root_node = NULL;
  r_no_node.next = &r2;

  r2.path = (char *)"/page2";
  r2.root_node = &survey_node;
  r2.next = NULL;

  manifest.routes = &r1;
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_load_manifest(router, &manifest));

  /* Destroy mount_host BEFORE router (classic app teardown order) */
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(mount_host));
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_destroy(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_dynamic_context_destroy(ctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_destroy(app_state));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_runtime_router_heap_and_oom(void) {
  struct ui_arena *arena = NULL;
  struct ui_runtime_router *heap_router = NULL;
  struct ui_component_registry *registry = NULL;
  struct ui_dynamic_context *ctx = NULL;
  struct ui_app_state_registry *app_state = NULL;
  struct ui_dom_node *mount_host = NULL;
  struct ui_runtime_node home_node;
  struct ui_runtime_node survey_node;
  ui_error_t rc;
  int step;

  ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(16384, &arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_component_registry_get_default(&registry));
  ASSERT_EQ(UI_ERROR_NONE, ui_dynamic_context_create(arena, &ctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_create(arena, &app_state));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &mount_host));

  memset(&home_node, 0, sizeof(home_node));
  home_node.id = (char *)"h_home";
  home_node.type = (char *)"row";

  memset(&survey_node, 0, sizeof(survey_node));
  survey_node.id = (char *)"h_survey";
  survey_node.type = (char *)"column";

  for (step = 0; step <= 8; ++step) {
    heap_router = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_runtime_router_create(NULL, &heap_router);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_destroy(heap_router));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_create(NULL, &heap_router));
  for (step = 0; step <= 4; ++step) {
    g_malloc_fail_countdown = step;
    rc =
        ui_runtime_router_register_route(heap_router, "/oom_route", &home_node);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_register_route(
                               heap_router, "/heap_home", &home_node));
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_register_route(
                               heap_router, "/heap_survey", &survey_node));

  for (step = 0; step <= 14; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_runtime_router_navigate(heap_router, "/heap_home", mount_host,
                                    registry, ctx, app_state);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }

  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_navigate(heap_router, "/heap_home", mount_host,
                                       registry, ctx, app_state));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_runtime_router_navigate(heap_router, "/heap_survey", mount_host,
                                       registry, ctx, app_state));

  /* OOM during pop rebuilding previous screen */
  for (step = 0; step <= 8; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_runtime_router_pop(heap_router, mount_host, registry, ctx,
                               app_state);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_navigate(
                                   heap_router, "/heap_survey", mount_host,
                                   registry, ctx, app_state));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }
  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_pop(heap_router, mount_host,
                                                 registry, ctx, app_state));

  /* OOM during load_manifest */
  {
    struct ui_runtime_app_manifest mf;
    struct ui_runtime_route_def rd;
    memset(&mf, 0, sizeof(mf));
    memset(&rd, 0, sizeof(rd));
    rd.path = (char *)"/mf_oom";
    rd.root_node = &home_node;
    mf.routes = &rd;
    g_malloc_fail_countdown = 0;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
              ui_runtime_router_load_manifest(heap_router, &mf));
    g_malloc_fail_countdown = -1;
  }

  /* Arena-backed router OOM sweeps (create and register_route) */
  for (step = 0; step <= 16; ++step) {
    struct ui_arena *oom_arena = NULL;
    struct ui_runtime_router *ar_router = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(1, &oom_arena));
    g_malloc_fail_countdown = step;
    rc = ui_runtime_router_create(oom_arena, &ar_router);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(oom_arena));
  }
  for (step = 0; step <= 12; ++step) {
    struct ui_arena *oom_arena = NULL;
    struct ui_runtime_router *ar_router = NULL;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(1, &oom_arena));
    ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_create(oom_arena, &ar_router));
    g_malloc_fail_countdown = step;
    rc = ui_runtime_router_register_route(ar_router, "/ar_oom_route",
                                          &home_node);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(oom_arena));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_runtime_router_destroy(heap_router));
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(mount_host));
  ASSERT_EQ(UI_ERROR_NONE, ui_dynamic_context_destroy(ctx));
  ASSERT_EQ(UI_ERROR_NONE, ui_app_state_registry_destroy(app_state));
  ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(arena));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

SUITE(ui_runtime_router_suite) {
  RUN_TEST(test_runtime_router_arena_and_manifest);
  RUN_TEST(test_runtime_router_heap_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_runtime_router_suite);
  GREATEST_MAIN_END();
}
