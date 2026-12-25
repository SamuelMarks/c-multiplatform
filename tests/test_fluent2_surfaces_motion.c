/**
 * @file test_fluent2_surfaces_motion.c
 * @brief Unit and OOM fault-injection tests for Fluent 2 tokens, motion curves,
 * spring physics, Reveal Highlight, and containment/navigation/data surfaces.
 */

/* clang-format off */
#include "fluent2/fluent2_motion.h"
#include "fluent2/fluent2_surfaces.h"
#include "fluent2/fluent2_tokens.h"
#include "greatest.h"
#include <math.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
extern int g_malloc_called;
extern int g_fluent2_mock_progress_indet_fail;
#endif

SUITE(fluent2_surfaces_motion_suite);

TEST test_fluent2_tokens_and_design_system(void) {
  struct fluent2_palette light_pal;
  struct fluent2_palette dark_pal;
  const struct ui_design_system_vtable *vt = NULL;
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct ui_design_token tok;
  ui_error_t rc;

  rc = fluent2_palette_init(0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_palette_init(0, &light_pal);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_palette_init(1, &dark_pal);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(light_pal.brand != dark_pal.brand);
  ASSERT(light_pal.background != dark_pal.background);

  rc = fluent2_design_system_get_vtable(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_design_system_get_vtable(&vt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(vt != NULL);

  rc = vt->init(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = vt->init(eng);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = vt->apply_theme(NULL, "dark");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = vt->apply_theme(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = vt->apply_theme(eng, "unknown");
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);

  /* Resolve tokens in light mode */
  rc = vt->apply_theme(eng, "light");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = vt->resolve_token(NULL, &tok);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = vt->resolve_token("--fluent2-color-brand", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = vt->resolve_token("--fluent2-unknown", &tok);
  ASSERT_EQ(UI_ERROR_NOT_FOUND, rc);

  rc = vt->resolve_token("--fluent2-color-brand", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_TOKEN_TYPE_COLOR, tok.type);
  ASSERT_EQ(light_pal.brand, tok.value.color_val);
  rc = vt->resolve_token("--fluent2-color-bg", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(light_pal.background, tok.value.color_val);
  rc = vt->resolve_token("--fluent2-color-surface", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(light_pal.surface, tok.value.color_val);
  rc = vt->resolve_token("--fluent2-radius-control", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_TOKEN_TYPE_NUMBER, tok.type);
  ASSERT(fabs((double)(tok.value.number_val - 4.0f)) < 1e-5);
  rc = vt->resolve_token("--fluent2-radius-layer", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)(tok.value.number_val - 8.0f)) < 1e-5);

  /* Resolve tokens in dark mode */
  rc = vt->apply_theme(eng, "dark");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = vt->resolve_token("--fluent2-color-brand", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(dark_pal.brand, tok.value.color_val);
  rc = vt->resolve_token("--fluent2-color-bg", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(dark_pal.background, tok.value.color_val);
  rc = vt->resolve_token("--fluent2-color-surface", &tok);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(dark_pal.surface, tok.value.color_val);

  rc = vt->shutdown(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = vt->shutdown(eng);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = ui_design_system_registry_reset();
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_design_system_register();
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = ui_design_system_unregister("fluent2");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_fluent2_motion_spring_and_reveal(void) {
  float x1, y1, x2, y2, val, pos, vel;
  float b_alpha, f_alpha, hx, hy;
  struct fluent2_spring_config cfg;
  struct ui_rect bounds;
  ui_error_t rc;

  /* Bezier getters */
  rc =
      fluent2_motion_get_bezier(FLUENT2_CURVE_FAST_INVOKE, NULL, &y1, &x2, &y2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      fluent2_motion_get_bezier(FLUENT2_CURVE_FAST_INVOKE, &x1, NULL, &x2, &y2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      fluent2_motion_get_bezier(FLUENT2_CURVE_FAST_INVOKE, &x1, &y1, NULL, &y2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      fluent2_motion_get_bezier(FLUENT2_CURVE_FAST_INVOKE, &x1, &y1, &x2, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_motion_get_bezier(FLUENT2_CURVE_COUNT, &x1, &y1, &x2, &y2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_motion_get_bezier((enum fluent2_motion_curve)99, &x1, &y1, &x2,
                                 &y2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Evaluate curves */
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, 0.5f, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, -0.1f, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, 1.1f, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_COUNT, 0.5f, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, 0.0f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)val) < 1e-6);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, 1.0f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)(val - 1.0f)) < 1e-6);

  rc = fluent2_motion_evaluate(FLUENT2_CURVE_FAST_INVOKE, 0.5f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(val > 0.5f && val < 1.0f);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_POINT_TO_POINT, 0.4f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(val > 0.6f && val < 1.0f);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_GENTLE_DISMISS, 0.5f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(val > 0.0f && val < 0.5f);
  rc = fluent2_motion_evaluate(FLUENT2_CURVE_LINEAR, 0.5f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)(val - 0.5f)) < 1e-3);

  /* Spring physics: invalid, underdamped, critically damped, overdamped */
  cfg.mass = 1.0f;
  cfg.stiffness = 200.0f;
  cfg.damping = 12.0f;
  cfg.initial_velocity = 0.0f;
  cfg.initial_position = 0.0f;
  cfg.target_position = 100.0f;

  rc = fluent2_spring_evaluate(NULL, 0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_spring_evaluate(&cfg, 0.1f, NULL, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_spring_evaluate(&cfg, 0.1f, &pos, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_spring_evaluate(&cfg, -0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  cfg.mass = 0.0f;
  rc = fluent2_spring_evaluate(&cfg, 0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  cfg.mass = 1.0f;
  cfg.stiffness = 0.0f;
  rc = fluent2_spring_evaluate(&cfg, 0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  cfg.stiffness = 100.0f;
  cfg.damping = -1.0f;
  rc = fluent2_spring_evaluate(&cfg, 0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Underdamped (zeta = 0.5) */
  cfg.damping = 10.0f;
  rc = fluent2_spring_evaluate(&cfg, 0.15f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(pos > 50.0f);

  /* Critically damped (zeta = 1.0 -> c = 2*sqrt(1*100) = 20) */
  cfg.damping = 20.0f;
  rc = fluent2_spring_evaluate(&cfg, 0.2f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(pos > 50.0f && pos < 100.0f);

  /* Overdamped (zeta = 2.0 -> c = 40) */
  cfg.damping = 40.0f;
  rc = fluent2_spring_evaluate(&cfg, 0.2f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(pos > 20.0f && pos < 100.0f);

  /* Reveal Highlight */
  bounds.x = 100.0f;
  bounds.y = 50.0f;
  bounds.width = 120.0f;
  bounds.height = 36.0f;

  rc = fluent2_reveal_evaluate(110.0f, 60.0f, NULL, 80.0f, &b_alpha, &f_alpha,
                               &hx, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 0.0f, &b_alpha, &f_alpha,
                               &hx, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 80.0f, NULL, &f_alpha,
                               &hx, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 80.0f, &b_alpha, NULL,
                               &hx, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 80.0f, &b_alpha,
                               &f_alpha, NULL, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 80.0f, &b_alpha,
                               &f_alpha, &hx, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  bounds.width = 0.0f;
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 80.0f, &b_alpha,
                               &f_alpha, &hx, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  bounds.width = 120.0f;
  bounds.height = 0.0f;
  rc = fluent2_reveal_evaluate(110.0f, 60.0f, &bounds, 80.0f, &b_alpha,
                               &f_alpha, &hx, &hy);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  bounds.height = 36.0f;

  /* Inside bounds */
  rc = fluent2_reveal_evaluate(150.0f, 68.0f, &bounds, 80.0f, &b_alpha,
                               &f_alpha, &hx, &hy);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)(b_alpha - 1.0f)) < 1e-5);
  ASSERT(fabs((double)(f_alpha - 0.16f)) < 1e-5);

  /* Near top-left outside bounds */
  rc = fluent2_reveal_evaluate(80.0f, 30.0f, &bounds, 80.0f, &b_alpha, &f_alpha,
                               &hx, &hy);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(b_alpha > 0.0f && b_alpha < 1.0f);
  ASSERT(fabs((double)(hx - 100.0f)) < 1e-5);
  ASSERT(fabs((double)(hy - 50.0f)) < 1e-5);

  /* Far bottom-right outside reveal radius */
  rc = fluent2_reveal_evaluate(400.0f, 300.0f, &bounds, 80.0f, &b_alpha,
                               &f_alpha, &hx, &hy);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(fabs((double)b_alpha) < 1e-6);
  ASSERT(fabs((double)f_alpha) < 1e-6);

  PASS();
}

TEST test_fluent2_surfaces_and_oom(void) {
  struct ui_engine *eng = (struct ui_engine *)0x1000;
  struct fluent2_card *card = NULL;
  struct fluent2_dialog *dlg = NULL;
  struct fluent2_flyout *fl = NULL;
  struct fluent2_info_bar *bar = NULL;
  struct fluent2_badge *bg = NULL;
  struct fluent2_progress_ring *ring = NULL;
  struct fluent2_tab_list *tabs = NULL;
  struct fluent2_nav_view *nav = NULL;
  struct fluent2_datagrid *grid = NULL;
  struct fluent2_datepicker *dp = NULL;
  struct ui_dialog_base *dlg_base = NULL;
  struct ui_popover_base *pop_base = NULL;
  struct ui_tabs_base *tabs_base = NULL;
  struct ui_sidenav_base *nav_base = NULL;
  struct ui_datagrid_base *grid_base = NULL;
  struct ui_calendar_base *cal_base = NULL;
  struct ui_control_value_accessor cva;
  enum fluent2_card_appearance capp = FLUENT2_CARD_OUTLINE;
  enum fluent2_severity sev = FLUENT2_SEVERITY_INFO;
  int indet = 0;
  float norm = 0.0f;
  ui_error_t rc;
#ifdef UI_TEST_MOCK_ALLOC
  int total_allocs;
  int i;
#endif

  /* Card */
  rc = fluent2_card_create(NULL, FLUENT2_CARD_ACRYLIC, &card);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_create(eng, FLUENT2_CARD_ACRYLIC, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_create(eng, FLUENT2_CARD_APPEARANCE_COUNT, &card);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_create(eng, FLUENT2_CARD_ACRYLIC, &card);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_card_get_appearance(NULL, &capp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_get_appearance(card, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_get_appearance(card, &capp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(FLUENT2_CARD_ACRYLIC, capp);

  rc = fluent2_card_set_header_text(NULL, "T", "S");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_set_header_text(card, NULL, "S");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_set_header_text(card, "T", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = fluent2_card_set_header_text(card, "Title", "Sub");
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif
  rc = fluent2_card_set_header_text(card, "Title", "Sub");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_card_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_card_destroy(card);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Dialog & Flyout */
  rc = fluent2_dialog_create(NULL, &dlg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_dialog_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_dialog_create(eng, &dlg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_dialog_get_base(NULL, &dlg_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_dialog_get_base(dlg, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_dialog_get_base(dlg, &dlg_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(dlg_base != NULL);
  rc = fluent2_dialog_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_dialog_destroy(dlg);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_flyout_create(NULL, &fl);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_flyout_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_flyout_create(eng, &fl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_flyout_get_base(NULL, &pop_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_flyout_get_base(fl, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_flyout_get_base(fl, &pop_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(pop_base != NULL);
  rc = fluent2_flyout_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_flyout_destroy(fl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* InfoBar & Badge */
  rc = fluent2_info_bar_create(NULL, FLUENT2_SEVERITY_SUCCESS, "OK", &bar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_create(eng, FLUENT2_SEVERITY_SUCCESS, NULL, &bar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_create(eng, FLUENT2_SEVERITY_SUCCESS, "OK", NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_create(eng, FLUENT2_SEVERITY_COUNT, "OK", &bar);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_create(eng, FLUENT2_SEVERITY_WARNING, "Disk 90%", &bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_info_bar_get_severity(NULL, &sev);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_get_severity(bar, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_get_severity(bar, &sev);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(FLUENT2_SEVERITY_WARNING, sev);
  rc = fluent2_info_bar_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_info_bar_destroy(bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_badge_create(NULL, FLUENT2_SEVERITY_ERROR, &bg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_badge_create(eng, FLUENT2_SEVERITY_ERROR, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_badge_create(eng, FLUENT2_SEVERITY_COUNT, &bg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_badge_create(eng, FLUENT2_SEVERITY_ERROR, &bg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_badge_set_count(NULL, 5, 99);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_badge_set_count(bg, 5, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_badge_set_count(bg, 120, 99);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_badge_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_badge_destroy(bg);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* ProgressRing */
  rc = fluent2_progress_ring_create(NULL, &ring);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_create(eng, &ring);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_progress_ring_set_state(NULL, 1, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_set_state(ring, 1, 0.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_progress_ring_get_state(NULL, &indet, &norm);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_get_state(ring, NULL, &norm);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_get_state(ring, &indet, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_get_state(ring, &indet, &norm);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, indet);
  rc = fluent2_progress_ring_set_state(ring, 0, 65.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_progress_ring_get_state(ring, &indet, &norm);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, indet);
  ASSERT(fabs((double)(norm - 0.65f)) < 1e-4);
#ifdef UI_TEST_MOCK_ALLOC
  g_fluent2_mock_progress_indet_fail = 1;
  rc = fluent2_progress_ring_get_state(ring, &indet, &norm);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_fluent2_mock_progress_indet_fail = 0;
#endif
  rc = fluent2_progress_ring_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_progress_ring_destroy(ring);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* TabList, NavView, DataGrid, DatePicker */
  rc = fluent2_tab_list_create(NULL, &tabs);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_tab_list_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_tab_list_create(eng, &tabs);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_tab_list_get_base(NULL, &tabs_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_tab_list_get_base(tabs, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_tab_list_get_base(tabs, &tabs_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(tabs_base != NULL);
  rc = fluent2_tab_list_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_tab_list_destroy(tabs);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_nav_view_create(NULL, &nav);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_nav_view_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_nav_view_create(eng, &nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_nav_view_get_base(NULL, &nav_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_nav_view_get_base(nav, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_nav_view_get_base(nav, &nav_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(nav_base != NULL);
  rc = fluent2_nav_view_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_nav_view_destroy(nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_datagrid_create(NULL, &grid);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datagrid_create(eng, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datagrid_create(eng, &grid);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = fluent2_datagrid_get_base(NULL, &grid_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datagrid_get_base(grid, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datagrid_get_base(grid, &grid_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(grid_base != NULL);
  rc = fluent2_datagrid_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datagrid_destroy(grid);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = fluent2_datepicker_create(NULL, &dp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datepicker_create(eng, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  memset(&cva, 0, sizeof(cva));
  rc = fluent2_datepicker_create(eng, &dp, &cva);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cva.write_value != NULL);
  rc = fluent2_datepicker_get_calendar(NULL, &cal_base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datepicker_get_calendar(dp, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datepicker_get_calendar(dp, &cal_base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(cal_base != NULL);
  rc = fluent2_datepicker_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = fluent2_datepicker_destroy(dp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

#ifdef UI_TEST_MOCK_ALLOC
  /* Exhaustive OOM countdown sweeps across all 10 surface constructors */
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = fluent2_card_create(eng, FLUENT2_CARD_FILLED, &card);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_card_destroy(card);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_card_create(eng, FLUENT2_CARD_FILLED, &card);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_dialog_create(eng, &dlg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_dialog_destroy(dlg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_dialog_create(eng, &dlg);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_flyout_create(eng, &fl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_flyout_destroy(fl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_flyout_create(eng, &fl);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_info_bar_create(eng, FLUENT2_SEVERITY_INFO, "Hello", &bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_info_bar_destroy(bar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_info_bar_create(eng, FLUENT2_SEVERITY_INFO, "Hello", &bar);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_badge_create(eng, FLUENT2_SEVERITY_SUCCESS, &bg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_badge_destroy(bg);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_badge_create(eng, FLUENT2_SEVERITY_SUCCESS, &bg);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_progress_ring_create(eng, &ring);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_progress_ring_destroy(ring);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_progress_ring_create(eng, &ring);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_tab_list_create(eng, &tabs);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_tab_list_destroy(tabs);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_tab_list_create(eng, &tabs);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_nav_view_create(eng, &nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_nav_view_destroy(nav);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_nav_view_create(eng, &nav);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_datagrid_create(eng, &grid);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_datagrid_destroy(grid);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_datagrid_create(eng, &grid);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  g_malloc_called = 0;
  rc = fluent2_datepicker_create(eng, &dp, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  rc = fluent2_datepicker_destroy(dp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 0; i < total_allocs; ++i) {
    g_malloc_fail_countdown = i;
    rc = fluent2_datepicker_create(eng, &dp, NULL);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

SUITE(fluent2_surfaces_motion_suite) {
  RUN_TEST(test_fluent2_tokens_and_design_system);
  RUN_TEST(test_fluent2_motion_spring_and_reveal);
  RUN_TEST(test_fluent2_surfaces_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(fluent2_surfaces_motion_suite);
  GREATEST_MAIN_END();
}
