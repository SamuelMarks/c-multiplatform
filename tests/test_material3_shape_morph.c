/**
 * @file test_material3_shape_morph.c
 * @brief Unit tests for Material 3 expressive shape morphing, spring physics,
 * and motion curves.
 */

/* clang-format off */
#include "greatest.h"
#include "material3/md3_motion.h"
#include "material3/md3_shape_morph.h"
#include "material3/md3_spring.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

TEST test_md3_shape_morph_creation(void) {
  struct md3_shape shape;
  char svg_buf[512];
  ui_error_t rc;
  int type_idx;

  /* Invalid arguments */
  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_RECTANGLE, 2, &shape);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_RECTANGLE, 100, &shape);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_RECTANGLE, 16, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_create_expressive((enum md3_expressive_shape_type) - 1, 16,
                                   &shape);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Exercise all expressive shape types */
  for (type_idx = 0; type_idx < MD3_EXPRESSIVE_SHAPE_TYPE_COUNT; type_idx++) {
    rc = md3_shape_create_expressive((enum md3_expressive_shape_type)type_idx,
                                     16, &shape);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(16, (int)shape.vertex_count);
    ASSERT_EQ(type_idx, (int)shape.type);

    /* Render to SVG path */
    rc =
        md3_shape_to_svg_path(&shape, 100.0f, 100.0f, svg_buf, sizeof(svg_buf));
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(strlen(svg_buf) > 0);
  }

  /* SVG path invalid arguments / buffer too small */
  rc = md3_shape_to_svg_path(NULL, 100.0f, 100.0f, svg_buf, sizeof(svg_buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_to_svg_path(&shape, 100.0f, 100.0f, NULL, sizeof(svg_buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_to_svg_path(&shape, 100.0f, 100.0f, svg_buf, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_to_svg_path(&shape, 0.0f, 100.0f, svg_buf, sizeof(svg_buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_to_svg_path(&shape, 100.0f, 0.0f, svg_buf, sizeof(svg_buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Shape with < 3 vertices */
  {
    struct md3_shape invalid_shape;
    invalid_shape = shape;
    invalid_shape.vertex_count = 2;
    rc = md3_shape_to_svg_path(&invalid_shape, 100.0f, 100.0f, svg_buf,
                               sizeof(svg_buf));
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  }

  rc = md3_shape_to_svg_path(&shape, 100.0f, 100.0f, svg_buf, 5);
  ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, rc);

  /* Buffer exactly fitting vertices but lacking room for 'Z\0' */
  {
    struct md3_shape small_shape;
    rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CIRCLE, 4,
                                     &small_shape);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_shape_to_svg_path(&small_shape, 100.0f, 100.0f, svg_buf, 45);
    ASSERT_EQ(UI_ERROR_OUT_OF_BOUNDS, rc);
  }

  PASS();
}

TEST test_md3_shape_morph_interpolation(void) {
  struct md3_shape shape_a;
  struct md3_shape shape_b;
  struct md3_shape morphed;
  ui_error_t rc;

  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CIRCLE, 16, &shape_a);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_STAR_8, 16, &shape_b);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Invalid args */
  rc = md3_shape_morph_interpolate(NULL, &shape_b, 0.5f, &morphed);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_morph_interpolate(&shape_a, NULL, 0.5f, &morphed);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_shape_morph_interpolate(&shape_a, &shape_b, 0.5f, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Midpoint morph */
  rc = md3_shape_morph_interpolate(&shape_a, &shape_b, 0.5f, &morphed);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(16, (int)morphed.vertex_count);

  /* Unequal vertex counts: from->vertex_count < to->vertex_count */
  {
    struct md3_shape small_shape;
    rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CIRCLE, 8,
                                     &small_shape);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = md3_shape_morph_interpolate(&small_shape, &shape_b, 0.5f, &morphed);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ(8, (int)morphed.vertex_count);

    /* Zero count shape */
    small_shape.vertex_count = 0;
    rc = md3_shape_morph_interpolate(&small_shape, &shape_b, 0.5f, &morphed);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  }

  /* Bounds clamp < 0 and > 1 */
  rc = md3_shape_morph_interpolate(&shape_a, &shape_b, -0.5f, &morphed);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(MD3_EXPRESSIVE_SHAPE_CIRCLE, morphed.type);

  rc = md3_shape_morph_interpolate(&shape_a, &shape_b, 1.5f, &morphed);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(MD3_EXPRESSIVE_SHAPE_STAR_8, morphed.type);

  PASS();
}

TEST test_md3_spring_physics(void) {
  struct md3_spring_config cfg;
  float pos;
  float vel;
  ui_error_t rc;
  int token_idx;

  /* Invalid args to get_config */
  rc = md3_spring_get_config((enum md3_spring_token) - 1, &cfg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_spring_get_config(MD3_SPRING_TOKEN_COUNT, &cfg);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_spring_get_config(MD3_SPRING_TOKEN_FAST_SPATIAL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Evaluate all tokens */
  for (token_idx = 0; token_idx < MD3_SPRING_TOKEN_COUNT; token_idx++) {
    rc = md3_spring_get_config((enum md3_spring_token)token_idx, &cfg);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    rc = md3_spring_evaluate(&cfg, 0.0f, &pos, &vel);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT_EQ_FMT(0.0f, pos, "%f");

    rc = md3_spring_evaluate(&cfg, 1.0f, &pos, &vel);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* Test critically damped (zeta == 1.0) */
  cfg.damping_ratio = 1.0f;
  cfg.stiffness = 100.0f;
  cfg.mass = 1.0f;
  cfg.initial_position = 0.0f;
  cfg.target_position = 10.0f;
  cfg.initial_velocity = 0.0f;
  rc = md3_spring_evaluate(&cfg, 0.5f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(pos > 0.0f && pos <= 10.0f);

  /* Test overdamped (zeta == 1.5) */
  cfg.damping_ratio = 1.5f;
  rc = md3_spring_evaluate(&cfg, 0.5f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(pos > 0.0f && pos <= 10.0f);

  /* Test invalid parameters */
  rc = md3_spring_evaluate(NULL, 0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  cfg.mass = -1.0f;
  rc = md3_spring_evaluate(&cfg, 0.1f, &pos, &vel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  PASS();
}

TEST test_md3_motion_cubic_bezier(void) {
  struct md3_cubic_bezier bez;
  float val;
  ui_error_t rc;
  int c;
  int p;
  static const float test_progresses[] = {0.05f, 0.15f, 0.3f, 0.5f,
                                          0.7f,  0.85f, 0.95f};

  /* Invalid arguments */
  rc = md3_motion_get_curve((enum md3_motion_curve) - 1, &bez);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_motion_get_curve(MD3_MOTION_CURVE_COUNT, &bez);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_motion_get_curve(MD3_MOTION_CURVE_STANDARD, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_motion_cubic_bezier_evaluate(MD3_MOTION_CURVE_STANDARD, 0.5f, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc =
      md3_motion_cubic_bezier_evaluate((enum md3_motion_curve) - 1, 0.5f, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_motion_cubic_bezier_evaluate(MD3_MOTION_CURVE_COUNT, 0.5f, &val);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Boundary values */
  rc = md3_motion_cubic_bezier_evaluate(MD3_MOTION_CURVE_STANDARD, -0.5f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(0.0f, val, "%f");

  rc = md3_motion_cubic_bezier_evaluate(MD3_MOTION_CURVE_STANDARD, 0.0f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(0.0f, val, "%f");

  rc = md3_motion_cubic_bezier_evaluate(MD3_MOTION_CURVE_STANDARD, 1.0f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(1.0f, val, "%f");

  rc = md3_motion_cubic_bezier_evaluate(MD3_MOTION_CURVE_STANDARD, 1.5f, &val);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ_FMT(1.0f, val, "%f");

  /* All curves evaluation across diverse progress values */
  for (c = 0; c < (int)MD3_MOTION_CURVE_COUNT; c++) {
    rc = md3_motion_get_curve((enum md3_motion_curve)c, &bez);
    ASSERT_EQ(UI_ERROR_NONE, rc);

    for (p = 0; p < (int)(sizeof(test_progresses) / sizeof(test_progresses[0]));
         p++) {
      rc = md3_motion_cubic_bezier_evaluate((enum md3_motion_curve)c,
                                            test_progresses[p], &val);
      ASSERT_EQ(UI_ERROR_NONE, rc);
      ASSERT(val >= 0.0f && val <= 1.0f);
    }
  }

  PASS();
}

SUITE(md3_shape_morph_suite) {
  RUN_TEST(test_md3_shape_morph_creation);
  RUN_TEST(test_md3_shape_morph_interpolation);
  RUN_TEST(test_md3_spring_physics);
  RUN_TEST(test_md3_motion_cubic_bezier);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_shape_morph_suite);
  GREATEST_MAIN_END();
}
