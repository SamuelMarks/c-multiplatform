/**
 * @file test_md3_containment_flow.c
 * @brief Mock dependency fault-injection and OOM allocation unit tests for
 * Material 3 containment components.
 */

/* clang-format off */
#include "material3/md3_containment.h"
#include "ui_engine.h"
#include "ui_test_mock_mem.h"
#include "greatest.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_containment_mock_fail;
#endif

TEST test_md3_containment_mock_failures(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_accordion *acc = NULL;
  struct md3_expansion_panel *panel = NULL;
  struct md3_grid_list *gl = NULL;
  struct md3_surface *surf = NULL;
  struct md3_avatar *av = NULL;
  struct md3_avatar_group *grp = NULL;
  struct md3_swipe_action *act = NULL;
  struct md3_skeleton *skel = NULL;
  struct md3_empty_state *es = NULL;
  struct md3_masonry_layout *ml = NULL;
  struct md3_aspect_ratio *ar = NULL;
  ui_error_t rc;

  /* Mock 1: accordion create fails */
  g_md3_containment_mock_fail = 1;
  rc = md3_accordion_create(dummy_engine, &acc);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 2: accordion destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_accordion_create(dummy_engine, &acc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 2;
  rc = md3_accordion_destroy(acc);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 3: expansion panel create fails */
  g_md3_containment_mock_fail = 3;
  rc = md3_expansion_panel_create(dummy_engine, &panel);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 4: expansion panel destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_expansion_panel_create(dummy_engine, &panel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 4;
  rc = md3_expansion_panel_destroy(panel);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 5: accordion add disclosure fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_accordion_create(dummy_engine, &acc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_expansion_panel_create(dummy_engine, &panel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 5;
  rc = md3_accordion_add_panel(acc, panel);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_expansion_panel_destroy(panel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_accordion_destroy(acc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 6: expansion panel set expanded fails */
  rc = md3_expansion_panel_create(dummy_engine, &panel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 6;
  rc = md3_expansion_panel_set_expanded(panel, 1);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_expansion_panel_destroy(panel);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 7: grid list create fails */
  g_md3_containment_mock_fail = 7;
  rc = md3_grid_list_create(dummy_engine, 3, &gl);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 8: grid list destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_grid_list_create(dummy_engine, 3, &gl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 8;
  rc = md3_grid_list_destroy(gl);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 9: grid list add item fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_grid_list_create(dummy_engine, 3, &gl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 9;
  rc = md3_grid_list_add_tile(gl, 1, 1, "Tile");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_grid_list_destroy(gl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 10: surface create fails */
  g_md3_containment_mock_fail = 10;
  rc = md3_surface_create(dummy_engine, MD3_SURFACE_ROLE_SURFACE, 1, &surf);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 11: avatar create fails */
  g_md3_containment_mock_fail = 11;
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_INITIALS, &av);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 12: avatar destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_INITIALS, &av);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 12;
  rc = md3_avatar_destroy(av);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 13: avatar set name fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_INITIALS, &av);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 13;
  rc = md3_avatar_set_name(av, "Test");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_destroy(av);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 14: avatar set image url fails */
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_IMAGE, &av);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 14;
  rc = md3_avatar_set_image_url(av, "https://example.com/img.png");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_destroy(av);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 15: avatar group create fails */
  g_md3_containment_mock_fail = 15;
  rc = md3_avatar_group_create(dummy_engine, 3, &grp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 16: avatar group destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_group_create(dummy_engine, 3, &grp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 16;
  rc = md3_avatar_group_destroy(grp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 17: avatar group append fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_group_create(dummy_engine, 3, &grp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_INITIALS, &av);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 17;
  rc = md3_avatar_group_append(grp, av);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_destroy(av);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_avatar_group_destroy(grp);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 18: swipe action update fails */
  rc = md3_swipe_action_create(dummy_engine, &act);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 18;
  rc = md3_swipe_action_update(act, 10.0f);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 19: swipe action commit fails */
  g_md3_containment_mock_fail = 19;
  rc = md3_swipe_action_commit(act);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_swipe_action_destroy(act);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 20: skeleton create fails */
  g_md3_containment_mock_fail = 20;
  rc = md3_skeleton_create(dummy_engine, MD3_SKELETON_CIRCULAR, &skel);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 21: skeleton destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_skeleton_create(dummy_engine, MD3_SKELETON_CIRCULAR, &skel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 21;
  rc = md3_skeleton_destroy(skel);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 22: skeleton set dimensions fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_skeleton_create(dummy_engine, MD3_SKELETON_CIRCULAR, &skel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 22;
  rc = md3_skeleton_set_size(skel, 50.0f, 50.0f);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_skeleton_destroy(skel);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 23: empty state create fails */
  g_md3_containment_mock_fail = 23;
  rc = md3_empty_state_create(dummy_engine, &es);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 24: empty state set title fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_empty_state_create(dummy_engine, &es);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 24;
  rc = md3_empty_state_set_content(es, "Title", "Desc");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 25: empty state set description fails */
  g_md3_containment_mock_fail = 25;
  rc = md3_empty_state_set_content(es, "Title", "Desc");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_empty_state_destroy(es);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 26: masonry create fails */
  g_md3_containment_mock_fail = 26;
  rc = md3_masonry_layout_create(dummy_engine, 3, &ml);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 27: masonry destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_masonry_layout_create(dummy_engine, 3, &ml);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 27;
  rc = md3_masonry_layout_destroy(ml);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 28: masonry reflow fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_masonry_layout_create(dummy_engine, 3, &ml);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 28;
  rc = md3_masonry_layout_reflow(ml);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_masonry_layout_destroy(ml);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 29: aspect ratio create fails */
  g_md3_containment_mock_fail = 29;
  rc = md3_aspect_ratio_create(dummy_engine, 1.5f, &ar);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 30: aspect ratio destroy fails */
  g_md3_containment_mock_fail = 0;
  rc = md3_aspect_ratio_create(dummy_engine, 1.5f, &ar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 30;
  rc = md3_aspect_ratio_destroy(ar);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 31: aspect ratio set ratio fails */
  g_md3_containment_mock_fail = 31;
  rc = md3_aspect_ratio_create(dummy_engine, 1.5f, &ar);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_aspect_ratio_create(dummy_engine, 1.5f, &ar);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 31;
  rc = md3_aspect_ratio_set_ratio(ar, 2.0f);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_aspect_ratio_destroy(ar);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 32: avatar get initials fails */
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_INITIALS, &av);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 32;
  rc = md3_avatar_set_name(av, "John Doe");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_avatar_destroy(av);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 33: surface set elevation fails in create and setter */
  g_md3_containment_mock_fail = 33;
  rc = md3_surface_create(dummy_engine, MD3_SURFACE_ROLE_SURFACE, 1, &surf);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_surface_create(dummy_engine, MD3_SURFACE_ROLE_SURFACE, 1, &surf);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_containment_mock_fail = 33;
  rc = md3_surface_set_elevation(surf, 2);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;
  rc = md3_surface_destroy(surf);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 34: avatar group set max avatars fails */
  g_md3_containment_mock_fail = 34;
  rc = md3_avatar_group_create(dummy_engine, 3, &grp);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;

  /* Mock 35: swipe action base init fails */
  g_md3_containment_mock_fail = 35;
  rc = md3_swipe_action_create(dummy_engine, &act);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;

  /* Mock 36: skeleton set shape fails */
  g_md3_containment_mock_fail = 36;
  rc = md3_skeleton_create(dummy_engine, MD3_SKELETON_CIRCULAR, &skel);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_containment_mock_fail = 0;

  /* Reset mock fail */
  g_md3_containment_mock_fail = 0;
#endif

  PASS();
}

TEST test_md3_containment_oom_alloc(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_accordion *acc = NULL;
  struct md3_expansion_panel *panel = NULL;
  struct md3_grid_list *gl = NULL;
  struct md3_surface *surf = NULL;
  struct md3_avatar *av = NULL;
  struct md3_avatar_group *grp = NULL;
  struct md3_swipe_action *act = NULL;
  struct md3_skeleton *skel = NULL;
  struct md3_empty_state *es = NULL;
  struct md3_masonry_layout *ml = NULL;
  struct md3_aspect_ratio *ar = NULL;
  ui_error_t rc;

  g_malloc_fail_countdown = 0;
  rc = md3_accordion_create(dummy_engine, &acc);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_expansion_panel_create(dummy_engine, &panel);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_grid_list_create(dummy_engine, 3, &gl);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_surface_create(dummy_engine, MD3_SURFACE_ROLE_SURFACE, 1, &surf);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_avatar_create(dummy_engine, UI_AVATAR_TYPE_INITIALS, &av);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_avatar_group_create(dummy_engine, 3, &grp);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_swipe_action_create(dummy_engine, &act);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_skeleton_create(dummy_engine, MD3_SKELETON_CIRCULAR, &skel);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_empty_state_create(dummy_engine, &es);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_masonry_layout_create(dummy_engine, 3, &ml);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = 0;
  rc = md3_aspect_ratio_create(dummy_engine, 1.5f, &ar);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  g_malloc_fail_countdown = -1;
#endif

  PASS();
}

/**
 * @brief Test suite for Material 3 containment mock failures and OOM.
 */
SUITE(md3_containment_flow_suite) {
  RUN_TEST(test_md3_containment_mock_failures);
  RUN_TEST(test_md3_containment_oom_alloc);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 containment mock and OOM tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_containment_flow_suite);
  GREATEST_MAIN_END();
}
