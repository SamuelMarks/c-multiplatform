/**
 * @file fluent2_controls.c
 * @brief Microsoft Fluent 2 interactive controls delegating state and CVA
 * behavior directly to Headless CDK base components.
 */

/* clang-format off */
#include "fluent2/fluent2_controls.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection flag for ui_split_button_base_get_main_button. */
int g_fluent2_mock_split_main_fail = 0;

/**
 * @brief Mock wrapper for ui_split_button_base_get_main_button.
 * @param sb Split button base pointer.
 * @param out_btn Output primary button pointer.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_fluent2_split_get_main(struct ui_split_button_base *sb,
                                              struct ui_button_base **out_btn) {
  if (g_fluent2_mock_split_main_fail) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_split_button_base_get_main_button)(sb, out_btn);
}
#undef ui_split_button_base_get_main_button
/** @cond */
#define ui_split_button_base_get_main_button mock_fluent2_split_get_main
/** @endcond */
#endif

/** @brief Fluent 2 push button wrapper struct. */
struct fluent2_button {
  struct ui_button_base *base;               /**< Headless button primitive */
  enum fluent2_button_appearance appearance; /**< Visual appearance token */
};

/** @brief Fluent 2 split button wrapper struct. */
struct fluent2_split_button {
  struct ui_split_button_base *base; /**< Headless split button primitive */
};

/** @brief Fluent 2 toggle button wrapper struct. */
struct fluent2_toggle_button {
  struct ui_toggle_base *base; /**< Headless toggle primitive */
};

/** @brief Fluent 2 tri-state checkbox wrapper struct. */
struct fluent2_checkbox {
  struct ui_checkbox_base *base; /**< Headless checkbox primitive */
};

/** @brief Fluent 2 radio group wrapper struct. */
struct fluent2_radio_group {
  struct ui_radio_group_base *base; /**< Headless radio group primitive */
};

/** @brief Fluent 2 pill switch wrapper struct. */
struct fluent2_switch {
  struct ui_slide_toggle_base *base; /**< Headless slide toggle primitive */
};

/** @brief Fluent 2 slider wrapper struct. */
struct fluent2_slider {
  struct ui_slider_base *base; /**< Headless slider primitive */
};

/** @brief Fluent 2 underlined text input wrapper struct. */
struct fluent2_input {
  struct ui_input_base *base; /**< Headless input primitive */
};

/** @brief Fluent 2 combobox wrapper struct. */
struct fluent2_combobox {
  struct ui_select_base *base; /**< Headless select primitive */
};

ui_error_t fluent2_button_create(struct ui_engine *engine,
                                 enum fluent2_button_appearance appearance,
                                 struct fluent2_button **out_button) {
  struct fluent2_button *btn;
  ui_error_t rc;

  if (!engine || !out_button ||
      (unsigned int)appearance >=
          (unsigned int)FLUENT2_BUTTON_APPEARANCE_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  btn = (struct fluent2_button *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_button));
  if (!btn) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  btn->base = NULL;
  btn->appearance = appearance;

  rc = ui_button_base_create(&btn->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(btn);
    return rc;
  }

  *out_button = btn;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_button_destroy(struct fluent2_button *button) {
  struct ui_button_base *base;
  if (!button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = button->base;
  C_MULTIPLATFORM_FREE(button);
  return ui_button_base_destroy(base);
}

ui_error_t fluent2_button_set_text(struct fluent2_button *button,
                                   const char *text) {
  if (!button) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_button_base_set_text(button->base, text);
}

ui_error_t
fluent2_button_get_appearance(const struct fluent2_button *button,
                              enum fluent2_button_appearance *out_appearance) {
  if (!button || !out_appearance) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_appearance = button->appearance;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_button_get_base(struct fluent2_button *button,
                                   struct ui_button_base **out_base) {
  if (!button || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = button->base;
  return UI_ERROR_NONE;
}

ui_error_t
fluent2_split_button_create(struct ui_engine *engine,
                            struct fluent2_split_button **out_split) {
  struct fluent2_split_button *sp;
  ui_error_t rc;

  if (!engine || !out_split) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  sp = (struct fluent2_split_button *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_split_button));
  if (!sp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  sp->base = NULL;

  rc = ui_split_button_base_create(&sp->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(sp);
    return rc;
  }

  *out_split = sp;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_split_button_destroy(struct fluent2_split_button *split) {
  struct ui_split_button_base *base;
  if (!split) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = split->base;
  C_MULTIPLATFORM_FREE(split);
  return ui_split_button_base_destroy(base);
}

ui_error_t fluent2_split_button_set_text(struct fluent2_split_button *split,
                                         const char *text) {
  struct ui_button_base *main_btn = NULL;
  ui_error_t rc;

  if (!split || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_split_button_base_get_main_button(split->base, &main_btn);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_button_base_set_text(main_btn, text);
}

ui_error_t
fluent2_split_button_get_base(struct fluent2_split_button *split,
                              struct ui_split_button_base **out_base) {
  if (!split || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = split->base;
  return UI_ERROR_NONE;
}

ui_error_t
fluent2_toggle_button_create(struct ui_engine *engine,
                             struct fluent2_toggle_button **out_toggle,
                             struct ui_control_value_accessor *out_cva) {
  struct fluent2_toggle_button *tb;
  ui_error_t rc;

  if (!engine || !out_toggle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tb = (struct fluent2_toggle_button *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_toggle_button));
  if (!tb) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  tb->base = NULL;

  rc = ui_toggle_base_create(UI_TOGGLE_TYPE_CHECKBOX, &tb->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(tb);
    return rc;
  }

  *out_toggle = tb;
  if (out_cva) {
    return ui_toggle_base_get_cva(tb->base, out_cva);
  }
  return UI_ERROR_NONE;
}

ui_error_t fluent2_toggle_button_destroy(struct fluent2_toggle_button *toggle) {
  struct ui_toggle_base *base;
  if (!toggle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = toggle->base;
  C_MULTIPLATFORM_FREE(toggle);
  return ui_toggle_base_destroy(base);
}

ui_error_t
fluent2_toggle_button_set_checked(struct fluent2_toggle_button *toggle,
                                  int checked) {
  if (!toggle) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_toggle_base_set_checked(toggle->base, checked);
}

ui_error_t
fluent2_toggle_button_is_checked(const struct fluent2_toggle_button *toggle,
                                 int *out_checked) {
  if (!toggle || !out_checked) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_toggle_base_is_checked(toggle->base, out_checked);
}

ui_error_t fluent2_checkbox_create(struct ui_engine *engine,
                                   struct fluent2_checkbox **out_checkbox,
                                   struct ui_control_value_accessor *out_cva) {
  struct fluent2_checkbox *cb;
  ui_error_t rc;

  if (!engine || !out_checkbox) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cb = (struct fluent2_checkbox *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_checkbox));
  if (!cb) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  cb->base = NULL;

  rc = ui_checkbox_base_create(&cb->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(cb);
    return rc;
  }

  *out_checkbox = cb;
  if (out_cva) {
    return ui_checkbox_base_get_cva(cb->base, out_cva);
  }
  return UI_ERROR_NONE;
}

ui_error_t fluent2_checkbox_destroy(struct fluent2_checkbox *checkbox) {
  struct ui_checkbox_base *base;
  if (!checkbox) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = checkbox->base;
  C_MULTIPLATFORM_FREE(checkbox);
  return ui_checkbox_base_destroy(base);
}

ui_error_t fluent2_checkbox_set_state(struct fluent2_checkbox *checkbox,
                                      enum ui_checkbox_state state) {
  if (!checkbox) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_checkbox_base_set_state(checkbox->base, state);
}

ui_error_t fluent2_checkbox_get_state(struct fluent2_checkbox *checkbox,
                                      enum ui_checkbox_state *out_state) {
  if (!checkbox || !out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_checkbox_base_get_state(checkbox->base, out_state);
}

ui_error_t fluent2_checkbox_set_label(struct fluent2_checkbox *checkbox,
                                      const char *label) {
  if (!checkbox || !label) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_checkbox_base_set_label(checkbox->base, label);
}

ui_error_t
fluent2_radio_group_create(struct ui_engine *engine,
                           struct fluent2_radio_group **out_group,
                           struct ui_control_value_accessor *out_cva) {
  struct fluent2_radio_group *rg;
  ui_error_t rc;

  if (!engine || !out_group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rg = (struct fluent2_radio_group *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_radio_group));
  if (!rg) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  rg->base = NULL;

  rc = ui_radio_group_base_create(&rg->base, out_cva);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(rg);
    return rc;
  }

  *out_group = rg;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_radio_group_destroy(struct fluent2_radio_group *group) {
  struct ui_radio_group_base *base;
  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = group->base;
  C_MULTIPLATFORM_FREE(group);
  return ui_radio_group_base_destroy(base);
}

ui_error_t fluent2_radio_group_get_base(struct fluent2_radio_group *group,
                                        struct ui_radio_group_base **out_base) {
  if (!group || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = group->base;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_switch_create(struct ui_engine *engine,
                                 struct fluent2_switch **out_switch,
                                 struct ui_control_value_accessor *out_cva) {
  struct fluent2_switch *sw;
  ui_error_t rc;

  if (!engine || !out_switch) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  sw = (struct fluent2_switch *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_switch));
  if (!sw) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  sw->base = NULL;

  rc = ui_slide_toggle_base_create(&sw->base, out_cva);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(sw);
    return rc;
  }

  *out_switch = sw;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_switch_destroy(struct fluent2_switch *sw) {
  struct ui_slide_toggle_base *base;
  if (!sw) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = sw->base;
  C_MULTIPLATFORM_FREE(sw);
  return ui_slide_toggle_base_destroy(base);
}

ui_error_t fluent2_switch_set_checked(struct fluent2_switch *sw, int checked) {
  if (!sw) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_slide_toggle_base_set_checked(sw->base, checked);
}

ui_error_t fluent2_switch_get_checked(const struct fluent2_switch *sw,
                                      int *out_checked) {
  if (!sw || !out_checked) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_slide_toggle_base_get_checked(sw->base, out_checked);
}

ui_error_t fluent2_slider_create(struct ui_engine *engine,
                                 struct fluent2_slider **out_slider,
                                 struct ui_control_value_accessor *out_cva) {
  struct fluent2_slider *sl;
  ui_error_t rc;

  if (!engine || !out_slider) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  sl = (struct fluent2_slider *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_slider));
  if (!sl) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  sl->base = NULL;

  rc = ui_slider_base_create(&sl->base, out_cva);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(sl);
    return rc;
  }

  *out_slider = sl;
  return UI_ERROR_NONE;
}

ui_error_t fluent2_slider_destroy(struct fluent2_slider *slider) {
  struct ui_slider_base *base;
  if (!slider) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = slider->base;
  C_MULTIPLATFORM_FREE(slider);
  return ui_slider_base_destroy(base);
}

ui_error_t fluent2_slider_configure(struct fluent2_slider *slider,
                                    float min_val, float max_val, float value) {
  ui_error_t rc;
  if (!slider || max_val <= min_val) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_slider_base_set_min(slider->base, min_val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_slider_base_set_max(slider->base, max_val);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return ui_slider_base_set_value(slider->base, value);
}

ui_error_t fluent2_slider_get_value(const struct fluent2_slider *slider,
                                    float *out_value) {
  if (!slider || !out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_slider_base_get_value(slider->base, out_value);
}

ui_error_t fluent2_input_create(struct ui_engine *engine,
                                struct fluent2_input **out_input,
                                struct ui_control_value_accessor *out_cva) {
  struct fluent2_input *in;
  ui_error_t rc;

  if (!engine || !out_input) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  in = (struct fluent2_input *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_input));
  if (!in) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  in->base = NULL;

  rc = ui_input_base_create(&in->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(in);
    return rc;
  }

  *out_input = in;
  if (out_cva) {
    return ui_input_base_get_cva(in->base, out_cva);
  }
  return UI_ERROR_NONE;
}

ui_error_t fluent2_input_destroy(struct fluent2_input *input) {
  struct ui_input_base *base;
  if (!input) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = input->base;
  C_MULTIPLATFORM_FREE(input);
  return ui_input_base_destroy(base);
}

ui_error_t fluent2_input_set_text_and_placeholder(struct fluent2_input *input,
                                                  const char *text,
                                                  const char *placeholder) {
  ui_error_t rc;
  if (!input || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_input_base_set_text(input->base, text);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (placeholder) {
    return ui_input_base_set_placeholder(input->base, placeholder);
  }
  return UI_ERROR_NONE;
}

ui_error_t fluent2_input_get_text(const struct fluent2_input *input,
                                  const char **out_text) {
  if (!input || !out_text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_input_base_get_text(input->base, out_text);
}

ui_error_t fluent2_combobox_create(struct ui_engine *engine,
                                   struct fluent2_combobox **out_combo,
                                   struct ui_control_value_accessor *out_cva) {
  struct fluent2_combobox *cb;
  ui_error_t rc;

  if (!engine || !out_combo) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cb = (struct fluent2_combobox *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct fluent2_combobox));
  if (!cb) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  cb->base = NULL;

  rc = ui_select_base_create(&cb->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(cb);
    return rc;
  }

  *out_combo = cb;
  if (out_cva) {
    return ui_select_base_get_cva(cb->base, out_cva);
  }
  return UI_ERROR_NONE;
}

ui_error_t fluent2_combobox_destroy(struct fluent2_combobox *combo) {
  struct ui_select_base *base;
  if (!combo) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  base = combo->base;
  C_MULTIPLATFORM_FREE(combo);
  return ui_select_base_destroy(base);
}

ui_error_t fluent2_combobox_add_option(struct fluent2_combobox *combo,
                                       const char *label, const char *value) {
  if (!combo || !label || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_select_base_add_option(combo->base, label, value);
}

ui_error_t fluent2_combobox_get_base(struct fluent2_combobox *combo,
                                     struct ui_select_base **out_base) {
  if (!combo || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_base = combo->base;
  return UI_ERROR_NONE;
}
