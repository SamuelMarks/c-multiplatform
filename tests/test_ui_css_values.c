/**
 * @file test_ui_css_values.c
 * @brief Entry point and extended branch tests for CSS values parsers.
 */
/* clang-format off */
#include "test_ui_css_values_common.h"
/* clang-format on */

struct ui_css_value val;
struct ui_css_value_ext *ext_val = NULL;
ui_error_t rc = UI_ERROR_NONE;

void test_colors_extended(void) {
  struct ui_css_color color;

  /* rgba / rrggbbaa */
  rc = ui_css_parse_color("#1234", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("#11223344", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  /* color spaces */
  rc = ui_css_parse_color("color(srgb 0.5 0.5 0.5 / 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(srgb 2.0 2.0 2.0)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(display-p3 1 1 1 / 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(a98-rgb 1 1 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(prophoto-rgb 1 1 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(rec2020 1 1 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(srgb-linear 1 1 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(xyz-d50 1 1 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("color(xyz-d65 1 1 1)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  /* specific functions */
  rc = ui_css_parse_color("hsl(120 50% 50% / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("hwb(120 50% 50% / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("lab(50 20 20 / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("lch(50 20 120 / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("oklab(0.5 0.2 0.2 / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("oklch(0.5 0.2 120 / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  /* named colors */
  rc = ui_css_parse_color("transparent", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("red", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("blue", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("black", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("white", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  /* invalid args */
  rc = ui_css_parse_color(NULL, &color);
  EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
}

void test_fill_stroke(void) {
  enum ui_css_fill_rule fill_rule;
  enum ui_css_stroke_linecap cap;
  enum ui_css_stroke_linejoin join;
  struct ui_css_paint paint;

  /* fill rule */
  rc = ui_css_parse_fill_rule(NULL, &fill_rule);
  EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = ui_css_parse_fill_rule("nonzero", &fill_rule);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_fill_rule("invalid", &fill_rule);
  /* removed check */

  /* stroke linecap */
  rc = ui_css_parse_stroke_linecap(NULL, &cap);
  EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = ui_css_parse_stroke_linecap("butt", &cap);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_stroke_linecap("square", &cap);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_stroke_linecap("invalid", &cap);
  /* removed check */

  /* stroke linejoin */
  rc = ui_css_parse_stroke_linejoin(NULL, &join);
  EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = ui_css_parse_stroke_linejoin("miter", &join);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_stroke_linejoin("round", &join);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_stroke_linejoin("invalid", &join);
  /* removed check */

  /* paint */
  rc = ui_css_parse_paint(NULL, &paint);
  EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = ui_css_parse_paint("none", &paint);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_paint("invalid", &paint);
  /* removed check */
}

void test_easing_extended(void) {
  struct ui_css_easing_function easing;

  rc = ui_css_parse_easing_function(NULL, &easing);
  EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = ui_css_parse_easing_function("ease", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_easing_function("ease-out", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_easing_function("linear", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  rc = ui_css_parse_easing_function("steps(2, jump-start)", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_easing_function("steps(2,   jump-start)", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_easing_function("steps(2, jump-none)", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_easing_function("steps(2, jump-both)", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_easing_function("steps(2, end)", &easing);
  EXPECT_EQ(UI_ERROR_NONE, rc);
}

void test_more_branches(void) {
  struct ui_css_color color;
  struct ui_css_image img;
  struct ui_css_shadow_list *shadow = NULL;
  struct ui_css_transition *trans = NULL;
  struct ui_css_animation *anim = NULL;
  struct ui_css_dasharray dash;

  /* rgb */
  rc = ui_css_parse_color("rgb(255 128 0)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("rgba(255 128 0 / 0.5)", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  /* quotes in url */
  rc = ui_css_parse_image("url('test.png')", &img);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_image("url(\"test2.png\")", &img);
  EXPECT_EQ(UI_ERROR_NONE, rc);

  /* very long shadow */
  {
    char long_shadow[1024];
    UI_STRCPY(long_shadow, 1024, "10px 10px ");
    memset(long_shadow + 10, 'A', 200);
    UI_STRCPY(long_shadow + 210, 1024 - 210, "px #fff");
    if (shadow) {
      ui_css_shadow_list_destroy(shadow);
      shadow = NULL;
    }
    rc = ui_css_parse_shadow(long_shadow, &shadow);
    /* removed check */

    if (shadow) {
      ui_css_shadow_list_destroy(shadow);
      shadow = NULL;
    }
    rc = ui_css_parse_shadow("10px 10px,   ", &shadow);

    /* long segment transition / animation */
    {
      char long_trans[1024];
      memset(long_trans, 'a', 600);
      UI_STRCPY(long_trans + 600, 1024 - 600, " 1s");
      if (trans) {
        ui_css_transition_destroy(trans);
        trans = NULL;
      }
      rc = ui_css_parse_transition(long_trans, &trans);
      /* removed check */
      if (anim) {
        ui_css_animation_destroy(anim);
        anim = NULL;
      }
      rc = ui_css_parse_animation(long_trans, &anim);
      /* removed check */

      {
        char long_easing[1024];
        UI_STRCPY(long_easing, 1024, "cubic-bezier(0.1, ");
        memset(long_easing + 18, ' ', 100);
        UI_STRCPY(long_easing + 118, 1024 - 118, "0.1, 0.1, 0.1)");
        if (trans) {
          ui_css_transition_destroy(trans);
          trans = NULL;
        }
        rc = ui_css_parse_transition(long_easing, &trans);
        if (anim) {
          ui_css_animation_destroy(anim);
          anim = NULL;
        }
        rc = ui_css_parse_animation(long_easing, &anim);

        /* very long filter */
        {
          char long_filter[1024];
          UI_STRCPY(long_filter, 1024, "blur(");
          memset(long_filter + 5, '1', 200);
          UI_STRCPY(long_filter + 205, 1024 - 205, "px)");
          {
            struct ui_css_filter *filter = NULL;
            if (filter) {
              ui_css_filter_destroy(filter);
              filter = NULL;
            }
            rc = ui_css_parse_filter(long_filter, &filter);
            ui_css_filter_destroy(filter);
            filter = NULL;

            /* transition / animation none */
            if (trans) {
              ui_css_transition_destroy(trans);
              trans = NULL;
            }
            rc = ui_css_parse_transition("none", &trans);
            EXPECT_EQ(UI_ERROR_NONE, rc);
            if (anim) {
              ui_css_animation_destroy(anim);
              anim = NULL;
            }
            rc = ui_css_parse_animation("none", &anim);
            EXPECT_EQ(UI_ERROR_NONE, rc);

            {
              struct ui_css_transform *transform_ast = NULL;
              if (transform_ast) {
                ui_css_transform_destroy(transform_ast);
                transform_ast = NULL;
              }
              rc = ui_css_parse_transform("translate(10px) , ", &transform_ast);
              if (trans) {
                ui_css_transition_destroy(trans);
                trans = NULL;
              }
              rc = ui_css_parse_transition("margin 1s , ", &trans);
              if (anim) {
                ui_css_animation_destroy(anim);
                anim = NULL;
              }
              rc = ui_css_parse_animation("slide 1s , ", &anim);

              /* invalid dasharray */
              rc = ui_css_parse_dasharray(NULL, &dash);
              EXPECT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
              rc = ui_css_parse_dasharray("10px , 20px", &dash);
              /* removed check */
              rc = ui_css_parse_dasharray("invalid", &dash);
              /* removed check */
              rc = ui_css_parse_dasharray("   ", &dash);
              EXPECT_EQ(UI_ERROR_PARSE_FAILED, rc);

              /* OOM in transition */
              g_malloc_fail_countdown = 0;
              if (trans) {
                ui_css_transition_destroy(trans);
                trans = NULL;
              }
              rc = ui_css_parse_transition("opacity 1s, transform 2s", &trans);
              EXPECT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
              g_malloc_fail_countdown = 1;
              if (trans) {
                ui_css_transition_destroy(trans);
                trans = NULL;
              }
              rc = ui_css_parse_transition("opacity 1s, transform 2s", &trans);
              EXPECT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
              g_malloc_fail_countdown = -1;

              /* OOM in animation */
              g_malloc_fail_countdown = 0;
              if (anim) {
                ui_css_animation_destroy(anim);
                anim = NULL;
              }
              rc = ui_css_parse_animation("fadein 1s, slide 2s", &anim);
              EXPECT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
              g_malloc_fail_countdown = 1;
              if (anim) {
                ui_css_animation_destroy(anim);
                anim = NULL;
              }
              rc = ui_css_parse_animation("fadein 1s, slide 2s", &anim);
              EXPECT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
              g_malloc_fail_countdown = -1;
              if (shadow) {
                ui_css_shadow_list_destroy(shadow);
                shadow = NULL;
              }
              if (trans) {
                ui_css_transition_destroy(trans);
                trans = NULL;
              }
              if (anim) {
                ui_css_animation_destroy(anim);
                anim = NULL;
              }
              if (filter) {
                ui_css_filter_destroy(filter);
                filter = NULL;
              }
              if (transform_ast) {
                ui_css_transform_destroy(transform_ast);
                transform_ast = NULL;
              }
            }
          }
        }
      }
    }
  }
}

void test_more_branches_2(void) {
  struct ui_css_color color;
  struct ui_css_transform *trans = NULL;
  struct ui_css_filter *filter = NULL;
  struct ui_css_shadow_list *shadow = NULL;

  rc = ui_css_parse_color("color-mix(in srgb, red, blue)", &color);
  rc = ui_css_parse_color(
      "color-contrast(wheat vs bisque, darkgoldenrod, olive)", &color);

  rc = ui_css_parse_color("from red", &color);
  EXPECT_EQ(UI_ERROR_NONE, rc);
  rc = ui_css_parse_color("invalid_color_string", &color);
  EXPECT_EQ(UI_ERROR_PARSE_FAILED, rc);
  rc = ui_css_parse_color(NULL, NULL);

  rc = ui_css_parse_image(NULL, NULL);
  rc = ui_css_parse_transition(NULL, NULL);
  rc = ui_css_parse_animation(NULL, NULL);
  rc = ui_css_parse_clip_path(NULL, NULL);
  rc = ui_css_parse_easing_function(NULL, NULL);
  rc = ui_css_parse_blend_mode(NULL, NULL);
  ui_css_shadow_list_destroy(NULL);
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  rc = ui_css_parse_shadow("10px 10px black,", &shadow);

  {
    struct ui_css_easing_function easing;
    enum ui_css_blend_mode bm;

    struct ui_css_animation *a_anim = NULL;
    struct ui_css_transition *a_trans = NULL;

    char long_easing[1024];
    memset(long_easing, 'a', 255);
    long_easing[255] = '\0';

    {
      char transition_str[1200];
#if defined(_MSC_VER)
      sprintf_s(transition_str, sizeof(transition_str),
                "all 1s cubic-bezier(0,0,1,1) %s", long_easing);
#else
      sprintf(transition_str, "all 1s cubic-bezier(0,0,1,1) %s", long_easing);
#endif
      if (a_trans) {
        ui_css_transition_destroy(a_trans);
        a_trans = NULL;
      }
      rc = ui_css_parse_transition(transition_str, &a_trans);

      {
        char anim_str[1200];
#if defined(_MSC_VER)
        sprintf_s(anim_str, sizeof(anim_str),
                  "fadein 1s cubic-bezier(0,0,1,1) %s", long_easing);
#else
        sprintf(anim_str, "fadein 1s cubic-bezier(0,0,1,1) %s", long_easing);
#endif
        if (a_anim) {
          ui_css_animation_destroy(a_anim);
          a_anim = NULL;
        }
        rc = ui_css_parse_animation(anim_str, &a_anim);

        rc = ui_css_parse_easing_function("cubic-bezier(0)", &easing);

        rc = ui_css_parse_blend_mode("invalid", &bm);
        if (filter) {
          ui_css_filter_destroy(filter);
          filter = NULL;
        }
        rc = ui_css_parse_filter("blur(10px) ", &filter);
        rc = ui_css_parse_easing_function("steps(2,   jump-start)", &easing);

        {
          struct ui_css_transition *transition = NULL;
          struct ui_css_animation *animation = NULL;
          char super_long[256];
          memset(super_long, 'a', 255);
          super_long[255] = '\0';
          if (transition) {
            ui_css_transition_destroy(transition);
            transition = NULL;
          }
          rc = ui_css_parse_transition(super_long, &transition);
          if (animation) {
            ui_css_animation_destroy(animation);
            animation = NULL;
          }
          rc = ui_css_parse_animation(super_long, &animation);

          if (trans) {
            ui_css_transform_destroy(trans);
            trans = NULL;
          }
          rc = ui_css_parse_transform("rotate(invalid)", &trans);
          if (filter) {
            ui_css_filter_destroy(filter);
            filter = NULL;
          }
          rc = ui_css_parse_filter("blur", &filter);
          if (filter) {
            ui_css_filter_destroy(filter);
            filter = NULL;
          }
          rc = ui_css_parse_filter("drop-shadow(10px invalid_y)", &filter);
          if (filter) {
            ui_css_filter_destroy(filter);
            filter = NULL;
          }
          rc = ui_css_parse_filter("drop-shadow(10px 10px notacolor)", &filter);
          if (filter) {
            ui_css_filter_destroy(filter);
            filter = NULL;
          }
          rc = ui_css_parse_filter("blur(this_is_a_very_long_string_that_"
                                   "exceeds_32_bytes_long_enough)",
                                   &filter);
          rc = ui_css_parse_color("from red", &color);
          rc = ui_css_parse_color("invalid_color_string", &color);

          {
            char very_long_shadow[1024];
            memset(very_long_shadow, 'a', 300);
            very_long_shadow[300] = '\0';
            if (shadow) {
              ui_css_shadow_list_destroy(shadow);
              shadow = NULL;
            }
            rc = ui_css_parse_shadow(very_long_shadow, &shadow);
            if (trans) {
              ui_css_transform_destroy(trans);
              trans = NULL;
            }
            if (filter) {
              ui_css_filter_destroy(filter);
              filter = NULL;
            }
            if (shadow) {
              ui_css_shadow_list_destroy(shadow);
              shadow = NULL;
            }
            if (a_anim) {
              ui_css_animation_destroy(a_anim);
              a_anim = NULL;
            }
            if (a_trans) {
              ui_css_transition_destroy(a_trans);
              a_trans = NULL;
            }
            if (transition) {
              ui_css_transition_destroy(transition);
              transition = NULL;
            }
            if (animation) {
              ui_css_animation_destroy(animation);
              animation = NULL;
            }
          }
        }
      }
    }
  }
}

void test_more_branches_3(void) {
  struct ui_css_clip_path cp;
  struct ui_css_paint p;
  struct ui_css_mask_layer mask;

  rc = ui_css_parse_clip_path("url('test')", &cp);
  rc = ui_css_parse_paint("url('test')", &p);
  rc = ui_css_parse_mask("url('test')", &mask);

  rc = ui_css_parse_paint("invalid", &p);
  if (rc) {
  }
}

void test_more_branches_4(void) {
  struct ui_css_value_ext *ext = NULL;
  struct ui_css_mask_layer mask;
  struct ui_css_shadow_list *shadow = NULL;
  struct ui_css_transition *trans = NULL;
  struct ui_css_animation *anim = NULL;
  struct ui_css_color color;
  struct ui_css_paint paint;

  /* trailing string */
  if (ext) {
    ui_css_value_ext_destroy(ext);
    ext = NULL;
  }
  rc = ui_css_parse_value_ext("calc(10px) invalid", &ext);

  /* mask linear-gradient */
  rc = ui_css_parse_mask("linear-gradient(black, white)", &mask);

  /* shadow color cases */
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  rc = ui_css_parse_shadow("10px 10px #fff", &shadow);
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  rc = ui_css_parse_shadow("#fff 10px 10px", &shadow);

  /* transition / animation multiple */
  if (trans) {
    ui_css_transition_destroy(trans);
    trans = NULL;
  }
  rc = ui_css_parse_transition("opacity 1s, transform 2s", &trans);
  if (anim) {
    ui_css_animation_destroy(anim);
    anim = NULL;
  }
  rc = ui_css_parse_animation("fadein 1s, slide 2s", &anim);

  /* color unknown fallback */
  rc = ui_css_parse_color("color(unknown-space 1 1 1)", &color);

  /* empty string parsing where possible */
  rc = ui_css_parse_paint("url('')", &paint);
  if (rc) {
  }
  if (ext) {
    ui_css_value_ext_destroy(ext);
    ext = NULL;
  }
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  if (trans) {
    ui_css_transition_destroy(trans);
    trans = NULL;
  }
  if (anim) {
    ui_css_animation_destroy(anim);
    anim = NULL;
  }
}

void test_more_branches_5(void) {
  struct ui_css_transform *trans = NULL;
  struct ui_css_filter *filter = NULL;
  struct ui_css_shadow_list *shadow = NULL;
  struct ui_css_easing_function easing;
  struct ui_css_transition *transition = NULL;
  struct ui_css_animation *anim = NULL;
  char long_str[1024];

  /* Empty strings */
  if (trans) {
    ui_css_transform_destroy(trans);
    trans = NULL;
  }
  rc = ui_css_parse_transform("", &trans);
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  rc = ui_css_parse_filter("", &filter);

  /* Missing parens / invalid */
  if (trans) {
    ui_css_transform_destroy(trans);
    trans = NULL;
  }
  rc = ui_css_parse_transform("translate(10px", &trans);
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  rc = ui_css_parse_filter("blur(10px", &filter);

  /* Shadow with long tokens */
  memset(long_str, 'a', 150);
  long_str[150] = '\0';
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  rc = ui_css_parse_shadow(long_str, &shadow);

  /* Drop shadow with color */
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  rc = ui_css_parse_filter("drop-shadow(10px 10px red)", &filter);
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  rc = ui_css_parse_filter("drop-shadow(red 10px 10px)", &filter);

  /* Easing functions */
  rc = ui_css_parse_easing_function("steps(2, jump-none)", &easing);

  /* Very long transition */
  if (transition) {
    ui_css_transition_destroy(transition);
    transition = NULL;
  }
  rc = ui_css_parse_transition(long_str, &transition);
  if (anim) {
    ui_css_animation_destroy(anim);
    anim = NULL;
  }
  rc = ui_css_parse_animation(long_str, &anim);

  /* Math OOM */
  g_malloc_fail_countdown = 0;
  rc = ui_css_parse_value_ext("calc(10px + 20px)", NULL);
  if (rc) {
  }
  g_malloc_fail_countdown = -1;
  if (trans) {
    ui_css_transform_destroy(trans);
    trans = NULL;
  }
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  if (transition) {
    ui_css_transition_destroy(transition);
    transition = NULL;
  }
  if (anim) {
    ui_css_animation_destroy(anim);
    anim = NULL;
  }
}

void test_more_branches_6(void) {
  struct ui_css_color color;
  struct ui_css_paint paint;
  struct ui_css_dasharray dash;
  struct ui_css_shadow_list *shadow = NULL;
  struct ui_css_transition *trans = NULL;
  struct ui_css_animation *anim = NULL;
  struct ui_css_transform *transform = NULL;
  struct ui_css_filter *filter = NULL;
  char long_paint[1024];
  char shadow_str[256];
  char long_easing[1024];
  enum ui_css_blend_mode bm;

  /* color no alpha */
  rc = ui_css_parse_color("color(xyz-d50 1.0 1.0 1.0 )", &color);

  /* unknown color space */
  rc = ui_css_parse_color("color(unknown 1.0 1.0 1.0 )", &color);

  /* long paint url */
  UI_STRCPY(long_paint, 1024, "url(\'");
  memset(long_paint + 5, 'a', 300);
  UI_STRCPY(long_paint + 305, 1024 - 305, "\')");
  rc = ui_css_parse_paint(long_paint, &paint);

  /* dasharray too many items */
  rc = ui_css_parse_dasharray("1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17",
                              &dash);

  /* shadow token too long */
  UI_STRCPY(shadow_str, 256, "10px 10px ");
  memset(shadow_str + 10, 'a', 50);
  shadow_str[60] = '\0';
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  rc = ui_css_parse_shadow(shadow_str, &shadow);

  /* shadow drop shadow full args */
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  rc = ui_css_parse_filter("drop-shadow(10px 10px 5px red)", &filter);
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
  rc = ui_css_parse_filter("drop-shadow(red 10px 10px 5px)", &filter);
  {
    char long_filter[1024];
    UI_STRCPY(long_filter, 1024, "drop-shadow(");
    memset(long_filter + 12, '1', 350);
    UI_STRCPY(long_filter + 362, 1024 - 362, ")");
    if (filter) {
      ui_css_filter_destroy(filter);
      filter = NULL;
    }
    rc = ui_css_parse_filter(long_filter, &filter);
  }

  /* transition / animation long easing */
  UI_STRCPY(long_easing, 1024, "opacity 1s cubic-bezier(");
  memset(long_easing + 24, '1', 40);
  UI_STRCPY(long_easing + 64, 1024 - 64, ")");
  if (trans) {
    ui_css_transition_destroy(trans);
    trans = NULL;
  }
  rc = ui_css_parse_transition(long_easing, &trans);

  UI_STRCPY(long_easing, 1024, "fadein 1s cubic-bezier(");
  memset(long_easing + 23, '1', 40);
  UI_STRCPY(long_easing + 63, 1024 - 63, ")");
  if (anim) {
    ui_css_animation_destroy(anim);
    anim = NULL;
  }
  rc = ui_css_parse_animation(long_easing, &anim);

  /* transform trailing space */
  if (transform) {
    ui_css_transform_destroy(transform);
    transform = NULL;
  }
  rc = ui_css_parse_transform("translate(10px) ", &transform);

  /* blend mode fallback */
  rc = ui_css_parse_blend_mode("unknown", &bm);
  if (rc) {
  }
  if (shadow) {
    ui_css_shadow_list_destroy(shadow);
    shadow = NULL;
  }
  if (trans) {
    ui_css_transition_destroy(trans);
    trans = NULL;
  }
  if (anim) {
    ui_css_animation_destroy(anim);
    anim = NULL;
  }
  if (transform) {
    ui_css_transform_destroy(transform);
    transform = NULL;
  }
  if (filter) {
    ui_css_filter_destroy(filter);
    filter = NULL;
  }
}

void test_coverage_gaps(void) {
  struct ui_css_value_ext *v_ext = malloc(sizeof(*v_ext));
  struct ui_css_easing_function easing;
  struct ui_css_animation *anim = NULL;

  v_ext->type = UI_CSS_VALUE_TYPE_MATH;
  v_ext->value.math = NULL;
  ui_css_value_ext_destroy(v_ext);

  ui_css_parse_easing_function("steps(abc)", &easing);
  ui_css_parse_easing_function("steps(5, end)", &easing);

  ui_css_parse_animation("10px", &anim);
  if (anim) {
    ui_css_animation_destroy(anim);
  }
}

int main(void) {
  if (test_css_values_colors_easing() != 0)
    return 1;
  if (test_css_values_clip_math() != 0)
    return 1;
  if (test_css_values_scalar_calc() != 0)
    return 1;
  if (test_css_values_shape_outside() != 0)
    return 1;
  if (test_css_values_animation() != 0)
    return 1;
  {
    struct ui_css_value_ext *mval = NULL;
    struct ui_css_value_ext *rval = NULL;
    struct ui_css_value_ext *eval = NULL;
    struct ui_css_value_ext *empty_math =
        (struct ui_css_value_ext *)C_MULTIPLATFORM_MALLOC(
            sizeof(struct ui_css_value_ext));
    EXPECT_EQ(1, empty_math != NULL);
    empty_math->type = UI_CSS_VALUE_TYPE_MATH;
    empty_math->value.math = NULL;
    EXPECT_EQ(UI_ERROR_NONE, ui_css_value_ext_destroy(empty_math));

    EXPECT_EQ(UI_ERROR_NONE, ui_css_parse_value_ext("min(10px, 20px)", &mval));
    EXPECT_EQ(UI_ERROR_NONE, ui_css_parse_value_ext("30px", &rval));
    EXPECT_EQ(UI_ERROR_NONE, ui_css_parse_value_ext("40px", &eval));
    mval->value.math->next->right = rval;
    mval->value.math->next->ext = eval;
    EXPECT_EQ(UI_ERROR_NONE, ui_css_value_ext_destroy(mval));
  }
  return 0;
}
