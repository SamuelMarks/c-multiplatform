/* clang-format off */
#include "ui_svg.h"
#include "ui_error.h"
#include "../src/ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

extern int g_mock_svg_skip_ws_fail;
extern int g_mock_svg_reflect_fail;
extern ui_error_t ui_test_svg_skip_ws(const char **ptr);
extern ui_error_t ui_test_svg_parse_float(const char **ptr, float *out_val);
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

static int test_parse_basic_commands(void) {
  struct ui_svg_path path;
  int failed = 0;

  ACCUM_ERR(failed, ui_svg_path_init(&path));
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M 10 20 L 30 40 H 50 V 60 Z"));

  failed |= (path.count != 5);
  failed |= (path.commands[0].type != UI_SVG_CMD_MOVE_TO ||
             path.commands[0].data.move_to.p.x != 10.0f ||
             path.commands[0].data.move_to.p.y != 20.0f);
  failed |= (path.commands[1].type != UI_SVG_CMD_LINE_TO ||
             path.commands[1].data.line_to.p.x != 30.0f ||
             path.commands[1].data.line_to.p.y != 40.0f);
  failed |= (path.commands[4].type != UI_SVG_CMD_CLOSE_PATH);

  ui_svg_path_destroy(&path);
  return failed;
}

static int test_parse_implicit_commands(void) {
  struct ui_svg_path path;
  int failed = 0;

  ui_svg_path_init(&path);
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M 10 20 30 40 50 60"));

  failed |= (path.count != 3);
  failed |= (path.commands[0].type != UI_SVG_CMD_MOVE_TO);
  failed |= (path.commands[1].type != UI_SVG_CMD_LINE_TO ||
             path.commands[1].data.line_to.p.x != 30.0f);
  failed |= (path.commands[2].type != UI_SVG_CMD_LINE_TO ||
             path.commands[2].data.line_to.p.x != 50.0f);

  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "m 10 20 10 10 10 10"));

  failed |= (path.count != 3);
  failed |= (path.commands[0].type != UI_SVG_CMD_MOVE_TO ||
             path.commands[0].data.move_to.p.x != 10.0f);
  failed |= (path.commands[1].type != UI_SVG_CMD_LINE_TO ||
             path.commands[1].data.line_to.p.x != 20.0f);
  failed |= (path.commands[2].type != UI_SVG_CMD_LINE_TO ||
             path.commands[2].data.line_to.p.x != 30.0f);

  ui_svg_path_destroy(&path);
  return failed;
}

static int test_parse_relative_commands(void) {
  struct ui_svg_path path;
  int failed = 0;

  ui_svg_path_init(&path);
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M 10 20 l 10 10 h 10 v 10"));

  failed |= (path.count != 4);
  failed |= (path.commands[1].data.line_to.p.x != 20.0f ||
             path.commands[1].data.line_to.p.y != 30.0f);
  failed |= (path.commands[2].data.line_to.p.x != 30.0f ||
             path.commands[2].data.line_to.p.y != 30.0f);
  failed |= (path.commands[3].data.line_to.p.x != 30.0f ||
             path.commands[3].data.line_to.p.y != 40.0f);

  ui_svg_path_destroy(&path);
  return failed;
}

static int test_parse_curves(void) {
  struct ui_svg_path path;
  int failed = 0;

  ui_svg_path_init(&path);
  ACCUM_ERR(failed,
            ui_svg_path_parse(&path, "M 0 0 C 10 10 20 10 30 0 S 50 10 60 0 "
                                     "Q 70 10 80 0 T 100 0 A 10 10 0 0 1 110 0 "
                                     "M 0 0 S 10 10 20 20 T 30 30"));

  failed |= (path.count != 9);
  failed |= (path.commands[1].type != UI_SVG_CMD_CUBIC_BEZIER ||
             path.commands[2].type != UI_SVG_CMD_CUBIC_BEZIER ||
             path.commands[3].type != UI_SVG_CMD_QUADRATIC_BEZIER ||
             path.commands[4].type != UI_SVG_CMD_QUADRATIC_BEZIER ||
             path.commands[5].type != UI_SVG_CMD_ARC);

  ui_svg_path_destroy(&path);
  ui_svg_path_init(&path);
  ACCUM_ERR(
      failed,
      ui_svg_path_parse(
          &path,
          "m 0 0 c 1 1 2 1 3 0 s 5 1 6 0 q 7 1 8 0 t 10 0 a 1 1 0 0 1 1 0"));

  ui_svg_path_destroy(&path);
  return failed;
}

static int test_parse_implicit_signs(void) {
  struct ui_svg_path path;
  int failed = 0;

  ui_svg_path_init(&path);
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M100-200L49.5-199.5"));

  failed |= (path.count != 2);
  failed |= (path.commands[0].data.move_to.p.x != 100.0f ||
             path.commands[0].data.move_to.p.y != -200.0f);
  failed |= (path.commands[1].data.line_to.p.x != 49.5f ||
             path.commands[1].data.line_to.p.y != -199.5f);

  ui_svg_path_destroy(&path);
  return failed;
}

static int test_parse_trailing_whitespace(void) {
  struct ui_svg_path path;
  int failed = 0;
  ui_svg_path_init(&path);
  ACCUM_ERR(failed, ui_svg_path_parse(&path, "M 0 0   "));
  ui_svg_path_destroy(&path);
  return failed;
}

static int test_fine_flattening(void) {
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  int failed = 0;

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);

  ACCUM_ERR(failed, ui_svg_path_parse(
                        &path, "M 0 0 C 0 100 100 100 100 0 Q 50 100 0 0"));
  ACCUM_ERR(failed, ui_svg_path_flatten(&flat, &path, 0.001f));

  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);
  return failed;
}

static int test_flattening(void) {
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  int failed = 0;

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);

  ACCUM_ERR(failed,
            ui_svg_path_parse(
                &path,
                "M 0 0 C 100 0 100 100 0 100 Z M 10 10 Q 20 20 30 30 T 40 40"));
  ACCUM_ERR(failed, ui_svg_path_flatten(&flat, &path, 1.0f));

  failed |= (flat.count != 2);
  if (!failed) {
    failed |= (flat.subpaths[0].count < 4);
    failed |= (flat.subpaths[0].closed != 1);
  }

  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);
  return failed;
}

static int run_parse_failures(void) {
  struct ui_svg_path path;
  int failed = 0;
  ui_svg_path_init(&path);

  failed |= (ui_svg_path_parse(&path, "X 10") != UI_ERROR_PARSE_FAILED);
  failed |= (ui_svg_path_parse(&path, "M 10") != UI_ERROR_PARSE_FAILED);
  failed |= (ui_svg_path_parse(&path, "10 10") != UI_ERROR_PARSE_FAILED);
  failed |= (ui_svg_path_parse(&path, "M 10 A x") != UI_ERROR_PARSE_FAILED);
  failed |=
      (ui_svg_path_parse(&path, "M 0 0 W 10 10") != UI_ERROR_PARSE_FAILED);

  ui_svg_path_destroy(&path);
  return failed;
}

static int run_targeted_flatten_oom(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  int i;

  ui_svg_path_init(&path);
  ui_svg_path_parse(&path, "M 0 0 L 10 10 M 20 20 L 30 30 M 40 40 L 50 50 M 60 "
                           "60 L 70 70 M 80 80 L 90 90");
  for (i = 0; i < 5; i++) {
    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = i;
    ui_svg_path_flatten(&flat, &path, 1.0f);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);
  }
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(&path, "M 0 0 C 0 100 100 100 100 0");
  for (i = 0; i < 10; i++) {
    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = i;
    ui_svg_path_flatten(&flat, &path, 0.01f);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);
  }
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(&path, "M 0 0 Q 50 100 100 0");
  for (i = 0; i < 10; i++) {
    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = i;
    ui_svg_path_flatten(&flat, &path, 0.01f);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);
  }
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(
      &path, "M 0 0 L 1 1 L 2 2 L 3 3 L 4 4 L 5 5 L 6 6 L 7 7 L 8 8 L 9 9 L 10 "
             "10 L 11 11 L 12 12 L 13 13 L 14 14 L 15 15 A 10 10 0 0 0 20 20");
  for (i = 0; i < 10; i++) {
    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = i;
    ui_svg_path_flatten(&flat, &path, 0.01f);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);
  }
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(
      &path, "M 0 0 S 1 1 2 2 s 1 1 2 2 T 1 1 t 1 1 M 0 0 C 1 1 2 2 3 3 S 1 1 "
             "2 2 Q 1 1 2 2 T 1 1 M 0 0 s 1 1 2 2 S 1 1 2 2 t 1 1 T 1 1");
  ui_svg_flattened_path_init(&flat);
  ui_svg_path_flatten(&flat, &path, 0.01f);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(&path,
                    "M 0 0 L 1 1 L 2 2 L 3 3 L 4 4 L 5 5 L 6 6 L 7 7 L 8 8 L 9 "
                    "9 L 10 10 L 11 11 L 12 12 L 13 13 L 14 14 L 15 15 Z");
  for (i = 0; i < 10; i++) {
    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = i;
    ui_svg_path_flatten(&flat, &path, 1.0f);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);
  }
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(&path, "M 0 0 C 0 10000 10000 10000 10000 0");
  ui_svg_flattened_path_init(&flat);
  ui_svg_path_flatten(&flat, &path, 0.00000001f);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  ui_svg_path_parse(&path, "M 0 0 Q 5000 10000 10000 0");
  ui_svg_flattened_path_init(&flat);
  ui_svg_path_flatten(&flat, &path, 0.00000001f);
  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);
#endif
  return 0;
}

static int run_path_oom_tests(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  int failed = 0;
  int i;

  ui_svg_path_init(&path);
  ui_svg_flattened_path_init(&flat);

  g_malloc_fail_countdown = 0;
  failed |= (ui_svg_path_parse(&path, "M 0 0") != UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  ui_svg_path_parse(&path,
                    "M 0 0 L 1 1 L 2 2 L 3 3 L 4 4 L 5 5 L 6 6 L 7 7 L 8 8 L 9 "
                    "9 L 10 10 L 11 11 L 12 12 L 13 13 L 14 14 L 15 15 L 16 16 "
                    "C 0 100 100 100 100 0 C 0 100 100 100 100 0 "
                    "Q 50 100 0 0 Q 50 100 0 0 "
                    "A 10 10 0 0 0 10 10 "
                    "Z");

  for (i = 0; i < 300; i++) {
    ui_svg_flattened_path_destroy(&flat);
    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = i;
    ui_svg_path_flatten(&flat, &path, 0.1f);
  }
  g_malloc_fail_countdown = -1;

  ui_svg_flattened_path_destroy(&flat);
  ui_svg_path_destroy(&path);
  return failed;
#else
  return 0;
#endif
}

#ifdef UI_TEST_MOCK_ALLOC
extern ui_error_t ui_test_svg_reflect_point(struct ui_svg_point *out_p,
                                            const struct ui_svg_point *p,
                                            const struct ui_svg_point *ref);

static int test_path_mock_coverage_branches(void) {
  struct ui_svg_point p1, p2, p_out;
  struct ui_svg_path path;
  struct ui_svg_flattened_path flat;
  const char *null_str = NULL;
  const char *valid_str = "12.34";
  float fval = 0.0f;
  int failed = 0;

  ACCUM_FAIL(failed, ui_test_svg_skip_ws(NULL) != UI_ERROR_INVALID_ARGUMENT);
  ACCUM_FAIL(failed,
             ui_test_svg_skip_ws(&null_str) != UI_ERROR_INVALID_ARGUMENT);

  ACCUM_FAIL(failed,
             ui_test_svg_parse_float(NULL, &fval) != UI_ERROR_INVALID_ARGUMENT);
  ACCUM_FAIL(failed, ui_test_svg_parse_float(&null_str, &fval) !=
                         UI_ERROR_INVALID_ARGUMENT);
  ACCUM_FAIL(failed, ui_test_svg_parse_float(&valid_str, NULL) !=
                         UI_ERROR_INVALID_ARGUMENT);

  valid_str = "12.34";
  g_mock_svg_skip_ws_fail = 1;
  ACCUM_FAIL(failed,
             ui_test_svg_parse_float(&valid_str, &fval) != UI_ERROR_UNKNOWN);
  g_mock_svg_skip_ws_fail = 0;

  ui_svg_path_init(&path);
  g_mock_svg_skip_ws_fail = 1;
  ACCUM_FAIL(failed, ui_svg_path_parse(&path, "M 0 0") != UI_ERROR_UNKNOWN);
  g_mock_svg_skip_ws_fail = 0;
  ui_svg_path_destroy(&path);

  {
    struct ui_svg_command implicit_cmd;
    struct ui_svg_path implicit_path;
    memset(&implicit_cmd, 0, sizeof(implicit_cmd));
    implicit_cmd.type = UI_SVG_CMD_LINE_TO;
    implicit_cmd.data.line_to.p.x = 10.0f;
    implicit_cmd.data.line_to.p.y = 20.0f;
    implicit_path.commands = &implicit_cmd;
    implicit_path.count = 1;
    implicit_path.capacity = 1;

    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = 0;
    ACCUM_FAIL(failed, ui_svg_path_flatten(&flat, &implicit_path, 1.0f) !=
                           UI_ERROR_OUT_OF_MEMORY);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);

    ui_svg_flattened_path_init(&flat);
    g_malloc_fail_countdown = 1;
    ACCUM_FAIL(failed, ui_svg_path_flatten(&flat, &implicit_path, 1.0f) !=
                           UI_ERROR_OUT_OF_MEMORY);
    g_malloc_fail_countdown = -1;
    ui_svg_flattened_path_destroy(&flat);
  }

  p1.x = 0.0f;
  p1.y = 0.0f;
  p2.x = 10.0f;
  p2.y = 10.0f;
  ACCUM_FAIL(failed, ui_test_svg_reflect_point(NULL, &p1, &p2) !=
                         UI_ERROR_INVALID_ARGUMENT);
  ACCUM_FAIL(failed, ui_test_svg_reflect_point(&p_out, NULL, &p2) !=
                         UI_ERROR_INVALID_ARGUMENT);
  ACCUM_FAIL(failed, ui_test_svg_reflect_point(&p_out, &p1, NULL) !=
                         UI_ERROR_INVALID_ARGUMENT);

  ui_svg_path_init(&path);
  g_mock_svg_reflect_fail = 1;
  ACCUM_FAIL(failed,
             ui_svg_path_parse(&path, "M 0 0 C 1 2 3 4 5 6 S 7 8 9 10") ==
                 UI_ERROR_NONE);
  g_mock_svg_reflect_fail = 0;
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  g_mock_svg_reflect_fail = 2;
  ACCUM_FAIL(failed,
             ui_svg_path_parse(
                 &path, "M 0 0 C 1 2 3 4 5 6 S 7 8 9 10 S 11 12 13 14") ==
                 UI_ERROR_NONE);
  g_mock_svg_reflect_fail = 0;
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  g_mock_svg_reflect_fail = 1;
  ACCUM_FAIL(failed, ui_svg_path_parse(&path, "M 0 0 Q 1 2 3 4 T 5 6") ==
                         UI_ERROR_NONE);
  g_mock_svg_reflect_fail = 0;
  ui_svg_path_destroy(&path);

  ui_svg_path_init(&path);
  g_mock_svg_reflect_fail = 2;
  ACCUM_FAIL(failed, ui_svg_path_parse(&path, "M 0 0 Q 1 2 3 4 T 5 6 T 7 8") ==
                         UI_ERROR_NONE);
  g_mock_svg_reflect_fail = 0;
  ui_svg_path_destroy(&path);

  return failed;
}
#endif

int main(void) {
  int failed = 0;
  failed += run_test("test_parse_basic_commands", test_parse_basic_commands);
  failed +=
      run_test("test_parse_implicit_commands", test_parse_implicit_commands);
  failed +=
      run_test("test_parse_relative_commands", test_parse_relative_commands);
  failed += run_test("test_parse_curves", test_parse_curves);
  failed += run_test("test_parse_implicit_signs", test_parse_implicit_signs);
  failed += run_test("test_parse_trailing_whitespace",
                     test_parse_trailing_whitespace);
  failed += run_test("test_fine_flattening", test_fine_flattening);
  failed += run_test("test_flattening", test_flattening);
  failed += run_test("run_parse_failures", run_parse_failures);
  failed += run_test("run_targeted_flatten_oom", run_targeted_flatten_oom);
  failed += run_test("run_path_oom_tests", run_path_oom_tests);
#ifdef UI_TEST_MOCK_ALLOC
  failed += run_test("test_path_mock_coverage_branches",
                     test_path_mock_coverage_branches);
#endif
  return failed == 0 ? 0 : 1;
}
