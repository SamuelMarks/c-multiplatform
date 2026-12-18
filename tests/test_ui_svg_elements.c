/* clang-format off */
#include "ui_svg.h"
#include "ui_error.h"
#include "../src/ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_mock_svg_triangle_area_fail;
extern int g_mock_svg_point_in_triangle_fail;
extern int g_malloc_fail_countdown;

#define ACCUM_ERR(failed, expr) failed |= ((expr) != UI_ERROR_NONE)
#define ACCUM_FAIL(failed, expr) failed |= (expr)

static int run_test(const char *name, int (*test_fn)(void)) {
  int result = test_fn();
  if (result == 0) {
    printf("Running %s... PASS\n", name);
  } else {
    printf("Running %s... FAIL\n", name);
  }
  return result;
}

static int test_tessellate(void) {
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  struct ui_svg_geometry geom;
  int failed = 0;

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);
  ui_svg_geometry_init(&geom);

  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M 0 0 L 10 0 L 10 10 L 0 10 Z"));
  ACCUM_ERR(failed, ui_svg_path_flatten(&flat, &path, 1.0f));
  ACCUM_ERR(failed, ui_svg_tessellate_fill(&geom, &flat));

  ui_svg_geometry_destroy(&geom);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);

  return failed;
}

static int run_stroke_test(void) {
  struct ui_svg_geometry geom;
  struct ui_svg_flattened_path f;
  struct ui_svg_subpath sp;
  struct ui_svg_point pts[2] = {{0, 0}, {10, 10}};

  ui_svg_geometry_init(&geom);
  ui_svg_flattened_path_init(&f);
  sp.points = pts;
  sp.count = 2;
  sp.capacity = 2;
  sp.closed = 0;
  f.subpaths = &sp;
  f.count = 1;
  f.capacity = 1;

  ui_svg_tessellate_stroke(&geom, &f, 2.0f);

  {
    struct ui_svg_point dpts[2] = {{0, 0}, {0, 0}};
    sp.points = dpts;
    ui_svg_tessellate_stroke(&geom, &f, 2.0f);

    f.subpaths = NULL;
    ui_svg_geometry_destroy(&geom);
    return 0;
  }
}

static int run_cw_tests(void) {
  struct ui_svg_geometry geom;
  struct ui_svg_flattened_path f;
  struct ui_svg_subpath sp;
  struct ui_svg_point cw_pts2[8] = {{0, 0},  {0, -10}, {5, -5}, {10, -10},
                                    {10, 0}, {5, 5},   {2, 5},  {2, 0}};

  ui_svg_geometry_init(&geom);
  ui_svg_flattened_path_init(&f);
  sp.points = cw_pts2;
  sp.count = 8;
  sp.capacity = 8;
  sp.closed = 1;
  f.subpaths = &sp;
  f.count = 1;
  f.capacity = 1;

  ui_svg_tessellate_fill(&geom, &f);

  f.subpaths = NULL;
  ui_svg_geometry_destroy(&geom);

  {
    struct ui_svg_point star2[6] = {{0, 20},  {20, 20}, {10, 0},
                                    {10, 10}, {5, 5},   {15, 5}};
    sp.points = star2;
    sp.count = 6;
    sp.capacity = 6;
    ui_svg_geometry_init(&geom);
    f.subpaths = &sp;
    ui_svg_tessellate_fill(&geom, &f);
    f.subpaths = NULL;
    ui_svg_geometry_destroy(&geom);

    {
      struct ui_svg_point star_pts[10] = {
          {50, 0},  {61, 35}, {98, 35}, {68, 57}, {79, 91},
          {50, 70}, {21, 91}, {32, 57}, {2, 35},  {39, 35}};
      sp.points = star_pts;
      sp.count = 10;
      sp.capacity = 10;

      ui_svg_geometry_init(&geom);
      f.subpaths = &sp;
      ui_svg_tessellate_fill(&geom, &f);

      f.subpaths = NULL;
      ui_svg_geometry_destroy(&geom);
      return 0;
    }
  }
}

static int run_tessellate_oom_branches(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_svg_geometry geom;
  struct ui_svg_flattened_path f;
  struct ui_svg_subpath sp;
  struct ui_svg_point pts[4] = {{0, 0}, {0, 10}, {10, 10}, {10, 0}};
  int i;

  ui_svg_geometry_init(&geom);
  ui_svg_flattened_path_init(&f);
  sp.points = pts;
  sp.count = 4;
  sp.capacity = 4;
  sp.closed = 1;
  f.subpaths = &sp;
  f.count = 1;
  f.capacity = 1;

  for (i = 0; i < 400; i++) {
    ui_svg_geometry_destroy(&geom);
    ui_svg_geometry_init(&geom);

    {
      int oom_idx = i % 10;
      int force_realloc_at = (i / 10) % 15;

      g_malloc_fail_countdown = -1;
      geom.vertex_capacity = 64;
      geom.vertex_count = 64;
      geom.vertices = (struct ui_svg_point *)C_MULTIPLATFORM_MALLOC(
          64 * sizeof(struct ui_svg_point));

      geom.index_capacity = 128;
      geom.index_count = 128;
      geom.indices =
          (ui_uint32 *)C_MULTIPLATFORM_MALLOC(128 * sizeof(ui_uint32));

      if (force_realloc_at < 6) {
        geom.vertex_count = geom.vertex_capacity - force_realloc_at;
      } else {
        geom.index_count = geom.index_capacity - (force_realloc_at - 6);
      }

      g_malloc_fail_countdown = oom_idx;
      ui_svg_tessellate_fill(&geom, &f);
    }
  }
  g_malloc_fail_countdown = -1;

  f.subpaths = NULL;
  ui_svg_geometry_destroy(&geom);
#endif
  return 0;
}

static int run_tessellate_stroke_oom_branches(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_svg_geometry geom;
  struct ui_svg_flattened_path f;
  struct ui_svg_subpath sp;
  struct ui_svg_point pts[2] = {{0, 0}, {10, 10}};
  int i;

  ui_svg_geometry_init(&geom);
  ui_svg_flattened_path_init(&f);
  sp.points = pts;
  sp.count = 2;
  sp.capacity = 2;
  sp.closed = 0;
  f.subpaths = &sp;
  f.count = 1;
  f.capacity = 1;

  for (i = 0; i < 400; i++) {
    ui_svg_geometry_destroy(&geom);
    ui_svg_geometry_init(&geom);

    {
      int oom_idx = i % 10;
      int force_realloc_at = (i / 10) % 10;

      g_malloc_fail_countdown = -1;
      geom.vertex_capacity = 64;
      geom.vertex_count = 64;
      geom.vertices = (struct ui_svg_point *)C_MULTIPLATFORM_MALLOC(
          64 * sizeof(struct ui_svg_point));

      geom.index_capacity = 128;
      geom.index_count = 128;
      geom.indices =
          (ui_uint32 *)C_MULTIPLATFORM_MALLOC(128 * sizeof(ui_uint32));

      if (force_realloc_at < 4) {
        geom.vertex_count = geom.vertex_capacity - force_realloc_at;
      } else {
        geom.index_count = geom.index_capacity - (force_realloc_at - 4);
      }

      g_malloc_fail_countdown = oom_idx;
      ui_svg_tessellate_stroke(&geom, &f, 2.0f);
    }
  }
  g_malloc_fail_countdown = -1;

  f.subpaths = NULL;
  ui_svg_geometry_destroy(&geom);
#endif
  return 0;
}

static int run_tessellate_simple_oom_tests(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  struct ui_svg_geometry geom;
  int failed = 0;

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);
  ui_svg_geometry_init(&geom);
  ui_svg_path_parse(&path, "M 0 0 L 10 0 L 10 10 Z");
  ui_svg_path_flatten(&flat, &path, 1.0f);

  g_malloc_fail_countdown = 0;
  failed |= (ui_svg_tessellate_fill(&geom, &flat) != UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  ui_svg_geometry_destroy(&geom);
  ui_svg_geometry_init(&geom);
  g_malloc_fail_countdown = 1;
  failed |= (ui_svg_tessellate_fill(&geom, &flat) != UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  ui_svg_geometry_destroy(&geom);
  ui_svg_geometry_init(&geom);
  g_malloc_fail_countdown = 2;
  failed |= (ui_svg_tessellate_fill(&geom, &flat) != UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  ui_svg_geometry_destroy(&geom);
  ui_svg_geometry_init(&geom);
  g_malloc_fail_countdown = 0;
  failed |=
      (ui_svg_tessellate_stroke(&geom, &flat, 2.0f) != UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  ui_svg_geometry_destroy(&geom);
  ui_svg_geometry_init(&geom);
  g_malloc_fail_countdown = 1;
  failed |=
      (ui_svg_tessellate_stroke(&geom, &flat, 2.0f) != UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  ui_svg_geometry_destroy(&geom);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);
  return failed;
#else
  return 0;
#endif
}

static int run_edge_cases(void) {
  struct ui_svg_geometry geom;
  struct ui_svg_flattened_path f;
  int failed = 0;

  failed |= (ui_svg_path_init(NULL) != UI_ERROR_INVALID_ARGUMENT);
  ui_svg_path_destroy(NULL);
  failed |= (ui_svg_path_parse(NULL, "M 0 0") != UI_ERROR_INVALID_ARGUMENT);

  {
    struct ui_svg_path p;
    ui_svg_path_init(&p);
    failed |= (ui_svg_path_parse(&p, NULL) != UI_ERROR_INVALID_ARGUMENT);

    failed |= (ui_svg_flattened_path_init(NULL) != UI_ERROR_INVALID_ARGUMENT);
    ui_svg_flattened_path_destroy(NULL);
    failed |=
        (ui_svg_path_flatten(NULL, &p, 1.0f) != UI_ERROR_INVALID_ARGUMENT);
    ui_svg_flattened_path_init(&f);
    failed |=
        (ui_svg_path_flatten(&f, NULL, 1.0f) != UI_ERROR_INVALID_ARGUMENT);

    failed |= (ui_svg_geometry_init(NULL) != UI_ERROR_INVALID_ARGUMENT);
    ui_svg_geometry_destroy(NULL);
    ui_svg_geometry_init(&geom);

    failed |= (ui_svg_tessellate_fill(NULL, &f) != UI_ERROR_INVALID_ARGUMENT);
    failed |=
        (ui_svg_tessellate_fill(&geom, NULL) != UI_ERROR_INVALID_ARGUMENT);
    failed |=
        (ui_svg_tessellate_stroke(NULL, &f, 1.0f) != UI_ERROR_INVALID_ARGUMENT);
    failed |= (ui_svg_tessellate_stroke(&geom, NULL, 1.0f) !=
               UI_ERROR_INVALID_ARGUMENT);

    ui_svg_path_parse(&p, "M 0 0 A 0 0 0 0 0 10 10 Z");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_tessellate_fill(&geom, &f);
    ui_svg_tessellate_stroke(&geom, &f, 2.0f);

    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);
    ui_svg_geometry_destroy(&geom);
    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_geometry_init(&geom);
    ui_svg_path_parse(&p, "M 0 0 L 0 0 L 0 0 Z");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_tessellate_fill(&geom, &f);
    ui_svg_tessellate_stroke(&geom, &f, 2.0f);

    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);
    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_path_parse(&p,
                      "M 0 0 A 10 10 0 0 0 10 10 A 10 10 0 0 1 15 15 A 10 "
                      "10 0 1 0 10 20 A 10 10 0 1 1 0 20 A 10 10 0 1 1 10 10 "
                      "A 10 10 0 0 0 100 100");
    ui_svg_path_flatten(&f, &p, 1.0f);

    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);
    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_path_parse(&p, "L 10 10 Z");
    ui_svg_path_flatten(&f, &p, 1.0f);

    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);
    ui_svg_geometry_destroy(&geom);

    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_geometry_init(&geom);
    ui_svg_path_parse(&p, "M 0 0 L 100 0 L 100 100 L 0 50");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_tessellate_fill(&geom, &f);
    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);
    ui_svg_geometry_destroy(&geom);

    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_path_parse(&p, "M 0 0 A 1 1 0 0 0 100 100");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);

    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_path_parse(&p, "M 0 0 A 10 10 0 0 0 100 0");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);

    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_path_parse(&p, "M 0 0 A -10 -10 0 0 0 100 0");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);

    ui_svg_path_init(&p);
    ui_svg_flattened_path_init(&f);
    ui_svg_path_parse(&p, "M 0 0 A 10 0.000001 0 0 0 100 0");
    ui_svg_path_flatten(&f, &p, 1.0f);
    ui_svg_path_destroy(&p);
    ui_svg_flattened_path_destroy(&f);

    return failed;
  }
}

#ifdef UI_TEST_MOCK_ALLOC
extern ui_error_t ui_test_svg_triangle_area(struct ui_svg_point a,
                                            struct ui_svg_point b,
                                            struct ui_svg_point c,
                                            float *out_area);
extern ui_error_t ui_test_svg_is_point_in_triangle(struct ui_svg_point p,
                                                   struct ui_svg_point a,
                                                   struct ui_svg_point b,
                                                   struct ui_svg_point c,
                                                   int *out_match);

static int test_tessellate_mock_coverage_branches(void) {
  struct ui_svg_point p1, p2, p3, p_test;
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  struct ui_svg_geometry geom;
  int match = 0;
  int failed = 0;

  p1.x = 0.0f;
  p1.y = 0.0f;
  p2.x = 10.0f;
  p2.y = 0.0f;
  p3.x = 0.0f;
  p3.y = 10.0f;
  ACCUM_FAIL(failed, ui_test_svg_triangle_area(p1, p2, p3, NULL) !=
                         UI_ERROR_INVALID_ARGUMENT);
  ACCUM_FAIL(failed, ui_test_svg_is_point_in_triangle(p1, p1, p2, p3, NULL) !=
                         UI_ERROR_INVALID_ARGUMENT);

  g_mock_svg_triangle_area_fail = 1;
  ACCUM_FAIL(failed, ui_test_svg_is_point_in_triangle(p1, p1, p2, p3, &match) !=
                         UI_ERROR_UNKNOWN);
  g_mock_svg_triangle_area_fail = 2;
  ACCUM_FAIL(failed, ui_test_svg_is_point_in_triangle(p1, p1, p2, p3, &match) !=
                         UI_ERROR_UNKNOWN);
  g_mock_svg_triangle_area_fail = 3;
  ACCUM_FAIL(failed, ui_test_svg_is_point_in_triangle(p1, p1, p2, p3, &match) !=
                         UI_ERROR_UNKNOWN);
  g_mock_svg_triangle_area_fail = 4;
  ACCUM_FAIL(failed, ui_test_svg_is_point_in_triangle(p1, p1, p2, p3, &match) !=
                         UI_ERROR_UNKNOWN);
  g_mock_svg_triangle_area_fail = 0;

  p_test.x = 2.0f;
  p_test.y = 2.0f;
  ACCUM_ERR(failed,
            ui_test_svg_is_point_in_triangle(p_test, p1, p2, p3, &match));
  ACCUM_FAIL(failed, match != 1);

  p_test.x = -1.0f;
  p_test.y = 2.0f;
  ACCUM_ERR(failed,
            ui_test_svg_is_point_in_triangle(p_test, p1, p2, p3, &match));
  ACCUM_FAIL(failed, match != 0);

  p_test.x = 2.0f;
  p_test.y = -1.0f;
  ACCUM_ERR(failed,
            ui_test_svg_is_point_in_triangle(p_test, p1, p2, p3, &match));
  ACCUM_FAIL(failed, match != 0);

  p_test.x = 8.0f;
  p_test.y = 8.0f;
  ACCUM_ERR(failed,
            ui_test_svg_is_point_in_triangle(p_test, p1, p2, p3, &match));
  ACCUM_FAIL(failed, match != 0);

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);
  ui_svg_geometry_init(&geom);
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M 0 0 L 10 0 L 10 10 L 0 10 Z"));
  ACCUM_ERR(failed, ui_svg_path_flatten(&flat, &path, 1.0f));

  g_mock_svg_triangle_area_fail = 1;
  ACCUM_FAIL(failed, ui_svg_tessellate_fill(&geom, &flat) != UI_ERROR_UNKNOWN);
  g_mock_svg_triangle_area_fail = 0;

  ui_svg_path_destroy(&path);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_geometry_destroy(&geom);

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);
  ui_svg_geometry_init(&geom);
  ACCUM_ERR(failed,
            ui_svg_path_parse(&path, "M 0 0 L 10 0 L 5 5 L 10 10 L 0 10 Z"));
  ACCUM_ERR(failed, ui_svg_path_flatten(&flat, &path, 1.0f));

  g_mock_svg_point_in_triangle_fail = 1;
  ACCUM_FAIL(failed, ui_svg_tessellate_fill(&geom, &flat) != UI_ERROR_UNKNOWN);
  g_mock_svg_point_in_triangle_fail = 0;

  ui_svg_path_destroy(&path);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_geometry_destroy(&geom);

  return failed;
}
#endif

int main(void) {
  int failed = 0;
  failed += run_test("test_tessellate", test_tessellate);
  failed += run_test("run_stroke_test", run_stroke_test);
  failed += run_test("run_cw_tests", run_cw_tests);
  failed += run_test("run_tessellate_stroke_oom_branches",
                     run_tessellate_stroke_oom_branches);
  failed +=
      run_test("run_tessellate_oom_branches", run_tessellate_oom_branches);
  failed += run_test("run_tessellate_simple_oom_tests",
                     run_tessellate_simple_oom_tests);
  failed += run_test("run_edge_cases", run_edge_cases);
#ifdef UI_TEST_MOCK_ALLOC
  failed += run_test("test_tessellate_mock_coverage_branches",
                     test_tessellate_mock_coverage_branches);
#endif
  return failed == 0 ? 0 : 1;
}
