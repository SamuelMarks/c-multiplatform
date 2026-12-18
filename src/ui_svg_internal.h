/**
 * @file ui_svg_internal.h
 * @brief Internal shared macros and mock hooks for SVG path parsing and
 * tessellation.
 */

#ifndef UI_SVG_INTERNAL_H
#define UI_SVG_INTERNAL_H

/* clang-format off */
#include "../include/ui_svg.h"
#include "ui_internal_mem.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @cond */
#define UI_SVG_ABS(x) ((x) < 0.0f ? -(x) : (x))
/** @endcond */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection flag for skip_whitespace_and_commas. */
extern int g_mock_svg_skip_ws_fail;
/** @brief Fault-injection countdown for reflect_point. */
extern int g_mock_svg_reflect_fail;
/** @brief Fault-injection countdown for triangle_area. */
extern int g_mock_svg_triangle_area_fail;
/** @brief Fault-injection flag for is_point_in_triangle. */
extern int g_mock_svg_point_in_triangle_fail;

/**
 * @brief Test wrapper for skip_whitespace_and_commas.
 * @param[in,out] ptr Pointer to current string cursor.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_skip_ws(const char **ptr);

/**
 * @brief Test wrapper for parse_float.
 * @param[in,out] ptr Pointer to current string cursor.
 * @param[out] out_val Output float value.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_parse_float(const char **ptr, float *out_val);

/**
 * @brief Test wrapper for reflect_point.
 * @param[out] out_p Output reflected point.
 * @param[in] p Control point to reflect.
 * @param[in] ref Reference pivot point.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_reflect_point(struct ui_svg_point *out_p,
                                     const struct ui_svg_point *p,
                                     const struct ui_svg_point *ref);

/**
 * @brief Test wrapper for triangle_area.
 * @param[in] a First triangle vertex.
 * @param[in] b Second triangle vertex.
 * @param[in] c Third triangle vertex.
 * @param[out] out_area Output signed double-area value.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_triangle_area(struct ui_svg_point a,
                                     struct ui_svg_point b,
                                     struct ui_svg_point c, float *out_area);

/**
 * @brief Test wrapper for is_point_in_triangle.
 * @param[in] p Point to test.
 * @param[in] a First triangle vertex.
 * @param[in] b Second triangle vertex.
 * @param[in] c Third triangle vertex.
 * @param[out] out_match Output 1 if inside, 0 otherwise.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
ui_error_t ui_test_svg_is_point_in_triangle(struct ui_svg_point p,
                                            struct ui_svg_point a,
                                            struct ui_svg_point b,
                                            struct ui_svg_point c,
                                            int *out_match);
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_SVG_INTERNAL_H */
