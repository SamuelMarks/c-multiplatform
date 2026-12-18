/**
 * @file test_ui_css_values_missing_branches.c
 * @brief Exhaustive edge-case and branch coverage tests for CSS value parsers.
 */
/* clang-format off */
#include "test_ui_css_values_common.h"
/* clang-format on */

void test_missing_branches(void) {
  struct ui_css_value_ext *val_ext = NULL;
  struct ui_css_color color;
  struct ui_css_image img;
  struct ui_css_clip_path clip;
  struct ui_css_shape_outside shape;
  struct ui_css_transform *transform = NULL;
  struct ui_css_filter *filter = NULL;
  struct ui_css_transition *trans = NULL;
  struct ui_css_animation *anim = NULL;

  /* env parsing */
  rc = ui_css_parse_value_ext("env(safe-area-inset-top)", &val_ext);
  if (rc == UI_ERROR_NONE) {
    ui_css_value_ext_destroy(val_ext);
    val_ext = NULL;
  }
  rc = ui_css_parse_value_ext("env(safe-area-inset-top, 10px)", &val_ext);
  if (rc == UI_ERROR_NONE) {
    ui_css_value_ext_destroy(val_ext);
    val_ext = NULL;
  }
  rc = ui_css_parse_value_ext("env(safe-area-inset-top", &val_ext);
#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  rc = ui_css_parse_value_ext("env(safe-area-inset-top)", &val_ext);
  g_malloc_fail_countdown = -1;
  g_malloc_fail_countdown = 1;
  rc = ui_css_parse_value_ext("env(safe-area-inset-top)", &val_ext);
  g_malloc_fail_countdown = -1;
#endif

  rc = ui_css_parse_color("#12Z", &color);
  rc = ui_css_parse_color("#123Z", &color);
  rc = ui_css_parse_color("#12345Z", &color);
  rc = ui_css_parse_color("#1234567Z", &color);

  rc = ui_css_parse_color("rgb(300 300 300 / 0.5)", &color);
  rc = ui_css_parse_color("rgb(1 2)", &color);
  rc = ui_css_parse_animation("1s none", &anim);
  if (anim)
    ui_css_animation_destroy(anim);
  anim = NULL;

  /* quote combinations for missing branches */
  rc = ui_css_parse_image("url(\"ab\")", &img);
  rc = ui_css_parse_image("url(\"ab)", &img);
  rc = ui_css_parse_image("url(ab\")", &img);
  rc = ui_css_parse_image("url('ab')", &img);
  rc = ui_css_parse_image("url('ab)", &img);
  rc = ui_css_parse_image("url(ab')", &img);

  rc = ui_css_parse_clip_path("url(\"ab\")", &clip);
  rc = ui_css_parse_clip_path("url(\"ab)", &clip);
  rc = ui_css_parse_clip_path("url(ab\")", &clip);
  rc = ui_css_parse_clip_path("url('ab')", &clip);
  rc = ui_css_parse_clip_path("url('ab)", &clip);
  rc = ui_css_parse_clip_path("url(ab')", &clip);

  {
    struct ui_css_paint paint;
    rc = ui_css_parse_paint("url(\"ab\")", &paint);
    rc = ui_css_parse_paint("url(\"ab)", &paint);
    rc = ui_css_parse_paint("url(ab\")", &paint);
    rc = ui_css_parse_paint("url('ab')", &paint);
    rc = ui_css_parse_paint("url('ab)", &paint);
    rc = ui_css_parse_paint("url(ab')", &paint);
  }

  rc = ui_css_parse_image("url('t')", &img);

  rc =
      ui_css_parse_filter("drop-shadow(10px 10px 10px 10px 10px red)", &filter);

  {
    struct ui_css_shadow_list *shadows = NULL;
    rc = ui_css_parse_shadow("10px 10px 10px 10px 10px 10px red", &shadows);
    if (shadows)
      ui_css_shadow_list_destroy(shadows);
  }

  rc = ui_css_parse_image("url(ab)", &img);
  {
    struct ui_css_paint paint;
    rc = ui_css_parse_paint("url(abc", &paint);
  }
  rc = ui_css_parse_image("url(abc", &img);
  rc = ui_css_parse_clip_path("url(abc", &clip);

  /* transition / animation with wrong unit (px) */
  rc = ui_css_parse_transition("opacity 1px", &trans);
  if (trans)
    ui_css_transition_destroy(trans);
  rc = ui_css_parse_animation("slidein 1px", &anim);
  if (anim)
    ui_css_animation_destroy(anim);

  /* ui_css_parse_image url(a) (len == 1) */
  rc = ui_css_parse_image("url(a)", &img);

  /* clip path and shape outside paren_start < paren_end (false) */
  rc = ui_css_parse_clip_path("circle)(", &clip);
  rc = ui_css_parse_clip_path(")circle(", &clip);
  rc = ui_css_parse_shape_outside("circle)(", &shape);

  /* clip path long url */
  {
    char long_clip_url[1024];
    UI_STRCPY(long_clip_url, 1024, "url(");
    memset(long_clip_url + 4, 'B', 300);
    UI_STRCPY(long_clip_url + 304, 1024 - 304, ")");
    rc = ui_css_parse_clip_path(long_clip_url, &clip);
  }

  /* paint */
  {
    struct ui_css_paint paint;
    rc = ui_css_parse_paint("currentcolor", &paint);
    rc = ui_css_parse_paint("url(a)", &paint);
  }

  /* paint long url */
  {
    char long_paint_url[1024];
    UI_STRCPY(long_paint_url, 1024, "url(");
    memset(long_paint_url + 4, 'C', 300);
    UI_STRCPY(long_paint_url + 304, 1024 - 304, ")");
    {
      struct ui_css_paint paint;
      rc = ui_css_parse_paint(long_paint_url, &paint);
    }
  }

  /* shadow 5 lengths to hit length_idx >= 4 */
  {
    struct ui_css_shadow_list *shadows = NULL;
    rc = ui_css_parse_shadow("10px 10px 10px 10px 10px red", &shadows);
    if (shadows)
      ui_css_shadow_list_destroy(shadows);
  }

  /* rgb commas */
  rc = ui_css_parse_color("rgb(255, 128, 255)", &color);
  rc = ui_css_parse_color("rgb(0, 0, 0)", &color);
  rc = ui_css_parse_color("rgb(1.5, 1.5, 1.5)", &color);

  /* clip path shape arguments long */
  {
    char long_clip_shape[1024];
    UI_STRCPY(long_clip_shape, 1024, "circle(");
    memset(long_clip_shape + 7, 'a', 300);
    UI_STRCPY(long_clip_shape + 307, 1024 - 307, ")");
    rc = ui_css_parse_clip_path(long_clip_shape, &clip);
  }

  /* shape outside arguments long */
  {
    char long_shape[1024];
    UI_STRCPY(long_shape, 1024, "circle(");
    memset(long_shape + 7, 'a', 300);
    UI_STRCPY(long_shape + 307, 1024 - 307, ")");
    rc = ui_css_parse_shape_outside(long_shape, &shape);
  }

  /* shadow invalid unit fallback */
  {
    struct ui_css_shadow_list *shadows = NULL;
    rc = ui_css_parse_shadow("10 10", &shadows);
    if (shadows)
      ui_css_shadow_list_destroy(shadows);
  }

  /* shadow valid unit but missing things */
  {
    struct ui_css_shadow_list *shadows = NULL;
    rc = ui_css_parse_shadow("10px", &shadows);
    if (shadows)
      ui_css_shadow_list_destroy(shadows);
  }

  /* paint url quotes */
  {
    struct ui_css_paint paint;
    rc = ui_css_parse_paint("url(\"t\")", &paint);
    rc = ui_css_parse_paint("url('t')", &paint);
  }

  /* clip path url quotes */
  rc = ui_css_parse_clip_path("url(\"t\")", &clip);
  rc = ui_css_parse_clip_path("url('t')", &clip);

  /* easing function steps matched == 1 */
  {
    struct ui_css_easing_function ease;
    rc = ui_css_parse_easing_function("steps(5)", &ease);
  }

  /* transition empty string */
  rc = ui_css_parse_transition("", &trans);
  if (trans)
    ui_css_transition_destroy(trans);

  /* transition with 2 ms times */
  rc = ui_css_parse_transition("opacity 1ms 2ms", &trans);
  if (trans)
    ui_css_transition_destroy(trans);
  trans = NULL;

  /* transition with 3 times to trigger fallback */
  rc = ui_css_parse_transition("opacity 1s 2s 3s", &trans);
  if (trans)
    ui_css_transition_destroy(trans);
  trans = NULL;

  /* animation empty string */
  rc = ui_css_parse_animation("", &anim);
  if (anim)
    ui_css_animation_destroy(anim);

  /* animation with 2 ms times */
  rc = ui_css_parse_animation("slidein 1ms 2ms 3", &anim);
  if (anim)
    ui_css_animation_destroy(anim);
  anim = NULL;

  /* animation with 3 times to trigger fallback */
  rc = ui_css_parse_animation("slidein 1s 2s 3s", &anim);
  if (anim)
    ui_css_animation_destroy(anim);
  anim = NULL;

  /* null checks */
  rc = ui_css_parse_filter("blur(5px)", NULL);
  rc = ui_css_parse_filter(NULL, &filter);

  /* xyz colors */
  rc = ui_css_parse_color("color(xyz 1 1 1)", &color);
  rc = ui_css_parse_color("color(invalid 1 1 1)", &color);

  /* NULL params */
  {
    rc = ui_css_parse_fill_rule("nonzero", NULL);
    rc = ui_css_parse_stroke_linecap("round", NULL);
    rc = ui_css_parse_stroke_linejoin("miter", NULL);
    rc = ui_css_parse_paint("none", NULL);
    rc = ui_css_parse_dasharray("5px", NULL);
    rc = ui_css_parse_easing_function("ease", NULL);
    rc = ui_css_parse_transition("none", NULL);
    {
      struct ui_css_animation *a = NULL;
      rc = ui_css_parse_animation("none", &a);
      if (a)
        ui_css_animation_destroy(a);
      rc = ui_css_parse_animation("none", NULL);
    }
  }

  /* clip-path quotes */
  rc = ui_css_parse_clip_path("url(\"test)", &clip);
  rc = ui_css_parse_clip_path("url('test)", &clip);
  rc = ui_css_parse_clip_path("url()", &clip);

  /* paint url quotes */
  {
    struct ui_css_paint paint;
    rc = ui_css_parse_paint("url(\"test)", &paint);
    rc = ui_css_parse_paint("url('test)", &paint);
    rc = ui_css_parse_paint("url()", &paint);
    rc = ui_css_parse_paint("currentColor", &paint);
  }

  /* filter invalid names (same length) */
  rc = ui_css_parse_filter("inva(1)", &filter);
  rc = ui_css_parse_filter("sepiz(1)", &filter);
  rc = ui_css_parse_filter("inveru(1)", &filter);
  rc = ui_css_parse_filter("opacitx(1)", &filter);
  rc = ui_css_parse_filter("contrasy(1)", &filter);
  rc = ui_css_parse_filter("grayscalx(1)", &filter);
  rc = ui_css_parse_filter("brightnesy(1)", &filter);
  rc = ui_css_parse_filter("drop-shadoz(1)", &filter);

  /* easing function steps */
  {
    struct ui_css_easing_function ease;
    rc = ui_css_parse_easing_function("steps(5, jump-start)", &ease);
    rc = ui_css_parse_easing_function("steps(5, jump-end)", &ease);
    rc = ui_css_parse_easing_function("steps(5, jump-none)", &ease);
    rc = ui_css_parse_easing_function("steps(5, jump-both)", &ease);
    rc = ui_css_parse_easing_function("steps(5, start)", &ease);
    rc = ui_css_parse_easing_function("steps(5, invalid)", &ease);
  }

  /* transition and animation delays & long names */
  rc = ui_css_parse_transition("opacity 1s 2s", &trans);
  if (trans)
    ui_css_transition_destroy(trans);
  trans = NULL;

  rc = ui_css_parse_animation("slidein 1s 2s 3", &anim);
  if (anim)
    ui_css_animation_destroy(anim);
  anim = NULL;

  {
    char long_name[1024];
    memset(long_name, 'a', 100);
    long_name[100] = '\0';
#if defined(_MSC_VER)
    strcat_s(long_name, sizeof(long_name), " 1s");
#else
    strcat(long_name, " 1s");
#endif

    rc = ui_css_parse_transition(long_name, &trans);
    if (trans)
      ui_css_transition_destroy(trans);
    trans = NULL;

    rc = ui_css_parse_animation(long_name, &anim);
    if (anim)
      ui_css_animation_destroy(anim);
    anim = NULL;
  }

  /* color missing branch: length 6 */
  rc = ui_css_parse_color("#12345", &color);

  /* rgb missing branches: b > 1.0f */
  rc = ui_css_parse_color("rgb(255 128 255)", &color);

  /* css functions failing sscanf */
  rc = ui_css_parse_color("hsl(120)", &color);
  rc = ui_css_parse_color("hwb(120)", &color);
  rc = ui_css_parse_color("lab(50)", &color);
  rc = ui_css_parse_color("lch(50)", &color);
  rc = ui_css_parse_color("oklab(0.5)", &color);
  rc = ui_css_parse_color("oklch(0.5)", &color);
  rc = ui_css_parse_color("color(srgb 0.5)", &color);

  /* ui_css_parse_image null arguments */
  rc = ui_css_parse_image(NULL, &img);
  rc = ui_css_parse_image("url('x')", NULL);

  /* ui_css_parse_image bad quotes */
  rc = ui_css_parse_image("url(\"test)", &img);
  rc = ui_css_parse_image("url('test)", &img);

  /* ui_css_parse_image too long url */
  {
    char long_img[1024];
    UI_STRCPY(long_img, 1024, "url(");
    memset(long_img + 4, 'B', 300);
    UI_STRCPY(long_img + 304, 1024 - 304, ")");
    rc = ui_css_parse_image(long_img, &img);
  }

  /* hit val->value.env == NULL */
  {
    struct ui_css_value_ext *fake_ext = malloc(sizeof(struct ui_css_value_ext));
    if (fake_ext) {
      fake_ext->type = UI_CSS_VALUE_TYPE_ENV;
      fake_ext->value.env = NULL;
      ui_css_value_ext_destroy(fake_ext);
    }
  }

  /* Invalid color lengths (trigger sscanf failures) */
  rc = ui_css_parse_color("#1ZZ", &color);
  rc = ui_css_parse_color("#12ZZ", &color);
  rc = ui_css_parse_color("#1234ZZ", &color);
  rc = ui_css_parse_color("#123456ZZ", &color);

  /* rgb floats <= 1.0f */
  rc = ui_css_parse_color("rgb(0.5, 0.5, 0.5)", &color);
  rc = ui_css_parse_color("rgb(0.5 0.5 0.5)", &color);
  rc = ui_css_parse_color("rgb(0.5 0.5 0.5 / 1)", &color);

  /* functions without alpha */
  rc = ui_css_parse_color("hsl(120 50% 50%)", &color);
  rc = ui_css_parse_color("hwb(120 50% 50%)", &color);
  rc = ui_css_parse_color("lab(50 20 20)", &color);
  rc = ui_css_parse_color("lch(50 20 120)", &color);
  rc = ui_css_parse_color("oklab(0.5 0.2 0.2)", &color);
  rc = ui_css_parse_color("oklch(0.5 0.2 120)", &color);

  rc = ui_css_parse_color("red", NULL);

  /* SVG linecap, linejoin, fill_rule errors */
  {
    enum ui_css_fill_rule rule;
    enum ui_css_stroke_linecap cap;
    enum ui_css_stroke_linejoin join;
    struct ui_css_paint paint;
    struct ui_css_dasharray dash;
    struct ui_css_easing_function ease;

    rc = ui_css_parse_fill_rule("invalid", &rule);
    rc = ui_css_parse_stroke_linecap("invalid", &cap);
    rc = ui_css_parse_stroke_linejoin("invalid", &join);
    rc = ui_css_parse_paint("invalid", &paint);
    rc = ui_css_parse_dasharray("invalid", &dash);
    rc = ui_css_parse_easing_function("invalid", &ease);
    rc = ui_css_parse_easing_function("steps(invalid)", &ease);
    rc = ui_css_parse_easing_function("steps(1, invalid)", &ease);
  }

  rc = ui_css_parse_clip_path("url(my-clip-path)", &clip);

  {
    char long_clip_path[1024];
    UI_STRCPY(long_clip_path, 1024, "url(");
    memset(long_clip_path + 4, 'a', 300);
    UI_STRCPY(long_clip_path + 304, 1024 - 304, ")");
    rc = ui_css_parse_clip_path(long_clip_path, &clip);
  }

  rc = ui_css_parse_shape_outside("url(my-shape)", &shape);
  rc = ui_css_parse_shape_outside("circle(50%) margin-box", &shape);
  rc = ui_css_parse_shape_outside("circle(50%", &shape);

  rc = ui_css_parse_transform("abcd(1)", &transform);
  rc = ui_css_parse_transform("abcde(1)", &transform);
  rc = ui_css_parse_transform("abcdef(1)", &transform);
  rc = ui_css_parse_transform("abcdefg(1)", &transform);
  rc = ui_css_parse_transform("abcdefgh(1)", &transform);
  rc = ui_css_parse_transform("abcdefghi(1)", &transform);
  rc = ui_css_parse_transform("abcdefghij(1)", &transform);
  rc = ui_css_parse_transform("abcdefghijk(1)", &transform);
  rc = ui_css_parse_transform("translate(10px", &transform);

  rc = ui_css_parse_animation("cubic-bezier(0,0,1,1", &anim);
  rc = ui_css_parse_animation("steps(1,start", &anim);

  rc = ui_css_parse_transition("cubic-bezier(0,0,1,1", &trans);
  rc = ui_css_parse_transition("steps(1,start", &trans);
}
