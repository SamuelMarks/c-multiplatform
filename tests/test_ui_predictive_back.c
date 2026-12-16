/**
 * @file test_ui_predictive_back.c
 * @brief Exhaustive greatest.h unit tests for ui_predictive_back backed by
 * cfc_predictive_back_t, reactive signals, router auto-back, and M3 / Cupertino
 * transitions.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "../include/ui_arena.h"
#include "../include/ui_effect.h"
#include "../include/ui_predictive_back.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static ui_error_t pb_route_factory(const struct ui_route_request *req,
                                   void *user_data,
                                   struct ui_component **out_screen) {
  const struct ui_route_request *ur = req;
  void *ud = user_data;
  req = ur;
  user_data = ud;
  return ui_component_create(out_screen);
}

struct transition_watch_ctx {
  const struct ui_predictive_back *tracker;
  struct ui_predictive_back_transition m3;
  struct ui_predictive_back_transition cup;
  int evals;
};

static ui_error_t transition_watch_effect(void *user_data) {
  struct transition_watch_ctx *w = (struct transition_watch_ctx *)user_data;
  ui_error_t rc;

  rc = ui_predictive_back_compute_transition(
      w->tracker, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &w->m3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_predictive_back_compute_transition(
      w->tracker, UI_PREDICTIVE_BACK_STYLE_CUPERTINO, &w->cup);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  w->evals += 1;
  return UI_ERROR_NONE;
}

TEST test_predictive_back_signals_router_and_transitions(void) {
  struct ui_predictive_back *t = NULL;
  struct ui_router *router = NULL;
  ui_signal_t *prog_sig = NULL;
  ui_signal_t *commit_sig = NULL;
  ui_signal_t *bad_ptr_sig = NULL;
  ui_effect_t *eff = NULL;
  struct transition_watch_ctx watch;
  struct ui_predictive_back_transition unbound_tr;
  union ui_signal_payload val;
  struct ui_event ev;
  const char *cur_path = NULL;
  ui_bool_t active = UI_FALSE;
  float prog = -1.0f;

  memset(&watch, 0, sizeof(watch));
  memset(&ev, 0, sizeof(ev));

  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_create(&t));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_configure(t, 40, 1000));
  /* Invalid negative edge_width_px rejected without corrupting tracker->cfg */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_configure(t, -10, 500));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_configure(t, 20, -1));

  /* Unbound transition evaluation */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_predictive_back_compute_transition(
                t, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &unbound_tr));
  ASSERT_IN_RANGE(1.0f, unbound_tr.foreground_scale, 0.001f);
  ASSERT_IN_RANGE(0.0f, unbound_tr.scrim_opacity, 0.001f);

  /* Bind reactive progress & commit signals */
  val.float_val = 0.0f;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_FLOAT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &prog_sig));
  val.int_val = 0;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &commit_sig));
  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &bad_ptr_sig));

  /* Incompatible signal types rejected cleanly */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_bind_progress(t, bad_ptr_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_bind_commit(t, bad_ptr_sig));

  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_bind_progress(t, prog_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_bind_commit(t, commit_sig));

  /* Bind router with 2 routes pushed (/home -> /detail) */
  ASSERT_EQ(UI_ERROR_NONE, ui_router_create(&router));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/home", pb_route_factory, NULL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_router_add_route(router, "/detail", pb_route_factory, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_navigate(router, "/home"));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_navigate(router, "/detail"));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_bind_router(t, router));

  /* Reactive effect watching M3 + Cupertino transitions */
  watch.tracker = t;
  ASSERT_EQ(UI_ERROR_NONE, ui_effect_create(NULL, transition_watch_effect,
                                            &watch, NULL, &eff));
  ASSERT_EQ(1, watch.evals);

  /* Touch start outside edge ignored */
  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].x = 80;
  ev.event_data.touch.points[0].y = 100;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_is_active(t, &active));
  ASSERT_EQ(UI_FALSE, active);

  /* Touch start inside left edge (x = 10), swipe to x = 510 (progress = 0.5) */
  ev.event_data.touch.points[0].x = 10;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_is_active(t, &active));
  ASSERT_EQ(UI_TRUE, active);

  ev.type = UI_EVENT_TOUCH_MOVE;
  ev.event_data.touch.points[0].x = 510;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_get_progress(t, &prog));
  ASSERT_IN_RANGE(0.5f, prog, 0.001f);

  /* Verify reactive transition effect automatically updated M3 & Cupertino! */
  ASSERT(watch.evals >= 2);
  ASSERT_IN_RANGE(0.95f, watch.m3.foreground_scale, 0.001f);
  ASSERT_IN_RANGE(14.0f, watch.m3.foreground_corner_radius_px, 0.01f);
  ASSERT_IN_RANGE(500.0f, watch.cup.foreground_translate_x_px, 0.1f);
  ASSERT_IN_RANGE(-150.0f, watch.cup.background_translate_x_px, 0.1f);

  /* 0-point touch move ignored; 0-point touch end uses last_x=510 -> commits!
   */
  ev.event_data.touch.num_points = 0;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ev.type = UI_EVENT_TOUCH_END;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));

  /* Commit signal incremented to 1 AND router navigated back to /home! */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(commit_sig, &val));
  ASSERT_EQ(1, val.int_val);
  ASSERT_EQ(UI_ERROR_NONE, ui_router_get_current_path(router, &cur_path));
  ASSERT_STR_EQ("/home", cur_path);

  /* Unbind router, test RTL right-edge swipe + cancel + mouse drag */
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_bind_router(t, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_set_rtl(t, UI_TRUE));

  /* RTL right-edge touch start (x = 990) + move left (x = 490) + cancel */
  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].x = 990;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ev.type = UI_EVENT_TOUCH_MOVE;
  ev.event_data.touch.points[0].x = 490;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT(watch.cup.foreground_translate_x_px < 0.0f);
  ev.type = UI_EVENT_TOUCH_CANCEL;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_get_progress(t, &prog));
  ASSERT_IN_RANGE(0.0f, prog, 0.001f);

  /* 1-point TOUCH_START + 1-point TOUCH_END (num_points > 0 on TOUCH_END) */
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_set_rtl(t, UI_FALSE));
  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 1;
  ev.event_data.touch.points[0].x = 8;
  ev.event_data.touch.points[0].y = 50;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ev.type = UI_EVENT_TOUCH_END;
  ev.event_data.touch.points[0].x = 500;
  ev.event_data.touch.points[0].y = 55;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(commit_sig, &val));
  ASSERT_EQ(2, val.int_val);

  /* Out-of-range progress (< 0.0f and > 1.0f while inactive) and 0 screen width
   */
  val.float_val = -0.25f;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(prog_sig, val));
  ASSERT_IN_RANGE(1.0f, watch.m3.foreground_scale, 0.001f);
  val.float_val = 1.5f;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(prog_sig, val));
  ASSERT_IN_RANGE(0.9f, watch.m3.foreground_scale, 0.001f);
  ASSERT_IN_RANGE(0.0f, watch.m3.scrim_opacity, 0.001f);
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_configure(t, 40, 0));
  val.float_val = 0.5f;
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_set(prog_sig, val));
  ASSERT_IN_RANGE(180.0f, watch.cup.foreground_translate_x_px, 0.1f);
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_configure(t, 40, 1000));

  /* 0-point TOUCH_START + non-primary mouse button + primary mouse drag */
  ev.type = UI_EVENT_TOUCH_START;
  ev.event_data.touch.num_points = 0;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));

  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 1;
  ev.event_data.mouse.x = 5;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ev.type = UI_EVENT_MOUSE_UP;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));

  ev.type = UI_EVENT_MOUSE_DOWN;
  ev.event_data.mouse.button = 0;
  ev.event_data.mouse.x = 5;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ev.type = UI_EVENT_MOUSE_MOVE;
  ev.event_data.mouse.x = 605;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ev.type = UI_EVENT_MOUSE_UP;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(commit_sig, &val));
  ASSERT_EQ(3, val.int_val);

  /* Unrelated event ignored */
  ev.type = UI_EVENT_KEY_DOWN;
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_process_event(t, &ev));

  ASSERT_EQ(UI_ERROR_NONE, ui_effect_destroy(eff));
  ASSERT_EQ(UI_ERROR_NONE, ui_router_destroy(router));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_destroy(t));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(prog_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(commit_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(bad_ptr_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_predictive_back_nulls_and_oom(void) {
  struct ui_predictive_back *t = NULL;
  struct ui_predictive_back_transition tr;
  struct ui_event ev;
  cfc_predictive_back_t *cfc = NULL;
  ui_bool_t active = UI_FALSE;
  float prog = 0.0f;
  ui_error_t rc;
  int step;

  memset(&ev, 0, sizeof(ev));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_create(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_destroy(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_configure(NULL, 10, 100));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_set_rtl(NULL, UI_TRUE));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_bind_progress(NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_bind_commit(NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_bind_router(NULL, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_process_event(NULL, &ev));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_is_active(NULL, &active));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_get_progress(NULL, &prog));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_compute_transition(
                NULL, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &tr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_get_cfc(NULL, &cfc));

  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_create(&t));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_bind_progress(t, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_bind_commit(t, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_process_event(t, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_is_active(t, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_get_progress(t, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_compute_transition(
                t, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_predictive_back_compute_transition(
                t, (enum ui_predictive_back_style)99, &tr));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_get_cfc(t, NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_get_cfc(t, &cfc));
  ASSERT(cfc != NULL);

  /* Error propagation when bound progress signal has been arena-reset */
  {
    struct ui_arena *ar = NULL;
    ui_signal_t *ar_sig = NULL;
    union ui_signal_payload sval;

    sval.float_val = 0.0f;
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_create(4096, &ar));
    ASSERT_EQ(UI_ERROR_NONE,
              ui_signal_create(ar, sval, UI_SIGNAL_TYPE_FLOAT32, NULL, NULL,
                               UI_SIGNAL_MODE_SINGLE_THREADED, &ar_sig));
    ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_bind_progress(t, ar_sig));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_reset(ar));
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
              ui_predictive_back_compute_transition(
                  t, UI_PREDICTIVE_BACK_STYLE_MATERIAL3, &tr));
    ASSERT_EQ(UI_ERROR_NONE, ui_arena_destroy(ar));
    ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_destroy(t));

  for (step = 0; step <= 3; ++step) {
    t = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_predictive_back_create(&t);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_destroy(t));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }
  PASS();
}

TEST test_predictive_back_negative_screen_width(void) {
  struct ui_predictive_back *t = NULL;

  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_create(&t));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_predictive_back_configure(t, 20, -1));
  ASSERT_EQ(UI_ERROR_NONE, ui_predictive_back_destroy(t));
  PASS();
}

SUITE(ui_predictive_back_suite) {
  RUN_TEST(test_predictive_back_signals_router_and_transitions);
  RUN_TEST(test_predictive_back_nulls_and_oom);
  RUN_TEST(test_predictive_back_negative_screen_width);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_predictive_back_suite);
  GREATEST_MAIN_END();
}
