/**
 * @file ui_slider_base.c
 * @brief ui_slider_base.c implementation.
 */
/* clang-format off */
#include "ui_slider_base.h"
#include "ui_bidi_manager.h"
#include "ui_internal_mem.h"
#include "ui_css_parser.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/* clang-format on */

/*
 * \file ui_slider_base.c
 * \brief Slider base component implementation.
 */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#ifdef UI_TEST_MOCK_ALLOC
int g_slider_mock_set_attribute_fail = 0;
int g_slider_mock_remove_attribute_fail = 0;
int g_slider_mock_parse_css_fail = 0;
int g_slider_mock_set_style_fail = 0;
int g_slider_mock_gesture_destroy_fail = 0;
int g_slider_mock_comp_destroy_fail = 0;
int g_slider_mock_dom_destroy_fail = 0;
int g_slider_mock_bidi_fail = 0;

/**
 * @brief Mock ui_dom_node_set_attribute for failure testing.
 * @param node DOM node.
 * @param name Attribute name.
 * @param value Attribute value.
 * @return Error code.
 */
static ui_error_t mock_slider_set_attribute(struct ui_dom_node *node,
                                            const char *name,
                                            const char *value) {
  if (g_slider_mock_set_attribute_fail > 0) {
    g_slider_mock_set_attribute_fail--;
    if (g_slider_mock_set_attribute_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_set_attribute)(node, name, value);
}
#undef ui_dom_node_set_attribute
/** @cond */
#define ui_dom_node_set_attribute mock_slider_set_attribute
/** @endcond */

/**
 * @brief Mock ui_dom_node_remove_attribute for failure testing.
 * @param node DOM node.
 * @param name Attribute name.
 * @return Error code.
 */
static ui_error_t mock_slider_remove_attribute(struct ui_dom_node *node,
                                               const char *name) {
  if (g_slider_mock_remove_attribute_fail > 0) {
    g_slider_mock_remove_attribute_fail--;
    if (g_slider_mock_remove_attribute_fail == 0) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_remove_attribute)(node, name);
}
#undef ui_dom_node_remove_attribute
/** @cond */
#define ui_dom_node_remove_attribute mock_slider_remove_attribute
/** @endcond */

/**
 * @brief Mock ui_css_parse_stylesheet for failure testing.
 * @param css CSS source string.
 * @param out_sheet Output stylesheet pointer.
 * @return Error code.
 */
static ui_error_t mock_slider_parse_css(const char *css,
                                        struct ui_css_stylesheet **out_sheet) {
  if (g_slider_mock_parse_css_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_css_parse_stylesheet)(css, out_sheet);
}
#undef ui_css_parse_stylesheet
/** @cond */
#define ui_css_parse_stylesheet mock_slider_parse_css
/** @endcond */

/**
 * @brief Mock ui_component_set_default_style for failure testing.
 * @param comp Component.
 * @param sheet Stylesheet.
 * @return Error code.
 */
static ui_error_t mock_slider_set_style(struct ui_component *comp,
                                        struct ui_css_stylesheet *sheet) {
  if (g_slider_mock_set_style_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_set_default_style)(comp, sheet);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_slider_set_style
/** @endcond */

/**
 * @brief Mock ui_gesture_recognizer_destroy for failure testing.
 * @param recognizer Recognizer to destroy.
 * @return Error code.
 */
static ui_error_t
mock_slider_gesture_destroy(struct ui_gesture_recognizer *recognizer) {
  ui_error_t rc = (ui_gesture_recognizer_destroy)(recognizer);
  if (g_slider_mock_gesture_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_gesture_recognizer_destroy
/** @cond */
#define ui_gesture_recognizer_destroy mock_slider_gesture_destroy
/** @endcond */

/**
 * @brief Mock ui_component_destroy for failure testing.
 * @param comp Component to destroy.
 * @return Error code.
 */
static ui_error_t mock_slider_comp_destroy(struct ui_component *comp) {
  ui_error_t rc = (ui_component_destroy)(comp);
  if (g_slider_mock_comp_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_slider_comp_destroy
/** @endcond */

/**
 * @brief Mock ui_dom_node_destroy for failure testing.
 * @param node DOM node to destroy.
 * @return Error code.
 */
static ui_error_t mock_slider_dom_destroy(struct ui_dom_node *node) {
  ui_error_t rc = (ui_dom_node_destroy)(node);
  if (g_slider_mock_dom_destroy_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_slider_dom_destroy
/** @endcond */

/**
 * @brief Mock ui_bidi_normalize_horizontal_key for failure testing.
 * @param key Input key code.
 * @param out_key Output normalized key code.
 * @return Error code.
 */
static ui_error_t mock_slider_bidi(enum ui_key_code key,
                                   enum ui_key_code *out_key) {
  if (g_slider_mock_bidi_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_bidi_normalize_horizontal_key)(key, out_key);
}
#undef ui_bidi_normalize_horizontal_key
/** @cond */
#define ui_bidi_normalize_horizontal_key mock_slider_bidi
/** @endcond */
#endif

/** @brief Default CSS stylesheet */
static const char ui_slider_base_default_css[] = {
    105, 110, 112, 117, 116, 91,  116, 121, 112, 101, 61,  34,  114, 97,  110,
    103, 101, 34,  93,  32,  123, 32,  98,  97,  99,  107, 103, 114, 111, 117,
    110, 100, 58,  32,  118, 97,  114, 40,  45,  45,  115, 108, 105, 100, 101,
    114, 45,  116, 114, 97,  99,  107, 45,  98,  103, 44,  32,  35,  100, 100,
    100, 41,  59,  32,  104, 101, 105, 103, 104, 116, 58,  32,  118, 97,  114,
    40,  45,  45,  115, 108, 105, 100, 101, 114, 45,  116, 114, 97,  99,  107,
    45,  104, 101, 105, 103, 104, 116, 44,  32,  52,  112, 120, 41,  59,  32,
    98,  111, 114, 100, 101, 114, 45,  114, 97,  100, 105, 117, 115, 58,  32,
    118, 97,  114, 40,  45,  45,  115, 108, 105, 100, 101, 114, 45,  116, 104,
    117, 109, 98,  45,  114, 97,  100, 105, 117, 115, 44,  32,  50,  112, 120,
    41,  59,  32,  45,  119, 101, 98,  107, 105, 116, 45,  97,  112, 112, 101,
    97,  114, 97,  110, 99,  101, 58,  32,  110, 111, 110, 101, 59,  32,  99,
    117, 114, 115, 111, 114, 58,  32,  112, 111, 105, 110, 116, 101, 114, 59,
    32,  125, 32,  105, 110, 112, 117, 116, 91,  116, 121, 112, 101, 61,  34,
    114, 97,  110, 103, 101, 34,  93,  58,  58,  45,  119, 101, 98,  107, 105,
    116, 45,  115, 108, 105, 100, 101, 114, 45,  116, 104, 117, 109, 98,  32,
    123, 32,  45,  119, 101, 98,  107, 105, 116, 45,  97,  112, 112, 101, 97,
    114, 97,  110, 99,  101, 58,  32,  110, 111, 110, 101, 59,  32,  98,  97,
    99,  107, 103, 114, 111, 117, 110, 100, 58,  32,  118, 97,  114, 40,  45,
    45,  115, 108, 105, 100, 101, 114, 45,  116, 104, 117, 109, 98,  45,  98,
    103, 44,  32,  35,  48,  48,  55,  98,  102, 102, 41,  59,  32,  119, 105,
    100, 116, 104, 58,  32,  118, 97,  114, 40,  45,  45,  115, 108, 105, 100,
    101, 114, 45,  116, 104, 117, 109, 98,  45,  115, 105, 122, 101, 44,  32,
    49,  54,  112, 120, 41,  59,  32,  104, 101, 105, 103, 104, 116, 58,  32,
    118, 97,  114, 40,  45,  45,  115, 108, 105, 100, 101, 114, 45,  116, 104,
    117, 109, 98,  45,  115, 105, 122, 101, 44,  32,  49,  54,  112, 120, 41,
    59,  32,  98,  111, 114, 100, 101, 114, 45,  114, 97,  100, 105, 117, 115,
    58,  32,  118, 97,  114, 40,  45,  45,  115, 108, 105, 100, 101, 114, 45,
    116, 104, 117, 109, 98,  45,  114, 97,  100, 105, 117, 115, 44,  32,  53,
    48,  37,  41,  59,  32,  125, 32,  105, 110, 112, 117, 116, 91,  116, 121,
    112, 101, 61,  34,  114, 97,  110, 103, 101, 34,  93,  91,  97,  114, 105,
    97,  45,  100, 105, 115, 97,  98,  108, 101, 100, 61,  34,  116, 114, 117,
    101, 34,  93,  32,  123, 32,  111, 112, 97,  99,  105, 116, 121, 58,  32,
    118, 97,  114, 40,  45,  45,  115, 108, 105, 100, 101, 114, 45,  100, 105,
    115, 97,  98,  108, 101, 100, 45,  111, 112, 97,  99,  105, 116, 121, 44,
    32,  48,  46,  53,  41,  59,  32,  99,  117, 114, 115, 111, 114, 58,  32,
    110, 111, 116, 45,  97,  108, 108, 111, 119, 101, 100, 59,  32,  125, 0};

/**
 * @struct ui_slider_base
 * \brief ui_slider_base structure.
 * \details Internal state for the slider base component.
 */
struct ui_slider_base {
  struct ui_component *component;                   /**< component */
  struct ui_gesture_recognizer *gesture_recognizer; /**< gesture_recognizer */
  float min_val;                                    /**< min_val */
  float max_val;                                    /**< max_val */
  float value;                                      /**< value */
  float step;                                       /**< step */
  int disabled;                                     /**< disabled */
  ui_slider_on_change_t on_change;                  /**< on_change */
  void *user_data;                                  /**< user_data */

  ui_error_t (*cva_on_change)(union ui_signal_payload new_value,
                              void *user_data); /**< user_data) */
  void *cva_on_change_user_data;                /**< cva_on_change_user_data */

  ui_error_t (*cva_on_touched)(void *user_data); /**< user_data) */
  void *cva_on_touched_user_data; /**< cva_on_touched_user_data */
};

/**
 * \brief Updates the DOM state for the slider.
 * \param slider The slider component.
 * \return UI_ERROR_NONE on success.
 */
static ui_error_t update_dom_state(struct ui_slider_base *slider);

/**
 * \brief Updates the DOM state for the slider.
 * \param slider The slider component.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief update_dom_state.
 * @param slider Parameter slider.
 * @return Return value.
 */
static ui_error_t update_dom_state(struct ui_slider_base *slider) {
  ui_error_t rc;

  if (slider->component) {
    if (slider->component->shadow_root) {
      char buf[64];

      /* In a real implementation we'd use robust string formatting macros.
         For this structural example, we rely on standard sprintf/snprintf. */
#if defined(_MSC_VER)
      sprintf_s(buf, sizeof(buf), "%f", slider->value);
#else
      sprintf(buf, "%f", slider->value);
#endif
      rc = ui_dom_node_set_attribute(slider->component->shadow_root,
                                     "aria-valuenow", buf);
      if (rc != UI_ERROR_NONE)
        return rc;
      rc = ui_dom_node_set_attribute(slider->component->shadow_root, "value",
                                     buf);
      if (rc != UI_ERROR_NONE)
        return rc;

#if defined(_MSC_VER)
      sprintf_s(buf, sizeof(buf), "%f", slider->min_val);
#else
      sprintf(buf, "%f", slider->min_val);
#endif
      rc = ui_dom_node_set_attribute(slider->component->shadow_root,
                                     "aria-valuemin", buf);
      if (rc != UI_ERROR_NONE)
        return rc;
      rc =
          ui_dom_node_set_attribute(slider->component->shadow_root, "min", buf);
      if (rc != UI_ERROR_NONE)
        return rc;

#if defined(_MSC_VER)
      sprintf_s(buf, sizeof(buf), "%f", slider->max_val);
#else
      sprintf(buf, "%f", slider->max_val);
#endif
      rc = ui_dom_node_set_attribute(slider->component->shadow_root,
                                     "aria-valuemax", buf);
      if (rc != UI_ERROR_NONE)
        return rc;
      rc =
          ui_dom_node_set_attribute(slider->component->shadow_root, "max", buf);
      if (rc != UI_ERROR_NONE)
        return rc;

      if (slider->disabled) {
        rc = ui_dom_node_set_attribute(slider->component->shadow_root,
                                       "disabled", "");
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_dom_node_set_attribute(slider->component->shadow_root,
                                       "aria-disabled", "true");
        if (rc != UI_ERROR_NONE)
          return rc;
      } else {
        rc = ui_dom_node_remove_attribute(slider->component->shadow_root,
                                          "disabled");
        if (rc != UI_ERROR_NONE)
          return rc;
        rc = ui_dom_node_remove_attribute(slider->component->shadow_root,
                                          "aria-disabled");
        if (rc != UI_ERROR_NONE)
          return rc;
      }
    }
  }
  return UI_ERROR_NONE;
}

/**
 * \brief Triggers a CVA change event.
 * \param slider The slider component.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief trigger_cva_change.
 * @param slider Parameter slider.
 * @return Return value.
 */
static ui_error_t trigger_cva_change(struct ui_slider_base *slider) {
  if (slider->cva_on_change) {
    union ui_signal_payload payload;
    payload.float_val = slider->value;
    return slider->cva_on_change(payload, slider->cva_on_change_user_data);
  }
  return UI_ERROR_NONE;
}

/**
 * \brief Triggers a CVA touched event.
 * \param slider The slider component.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief trigger_cva_touched.
 * @param slider Parameter slider.
 * @return Return value.
 */
static ui_error_t trigger_cva_touched(struct ui_slider_base *slider) {
  if (slider->cva_on_touched) {
    return slider->cva_on_touched(slider->cva_on_touched_user_data);
  }
  return UI_ERROR_NONE;
}

/**
 * \brief Writes a value from CVA.
 * \param component The slider component.
 * \param value The value to write.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief slider_cva_write_value.
 * @param component Parameter component.
 * @param value Parameter value.
 * @return Return value.
 */
static ui_error_t slider_cva_write_value(void *component,
                                         union ui_signal_payload value) {
  struct ui_slider_base *slider = (struct ui_slider_base *)component;

  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;

  return ui_slider_base_set_value(slider, value.float_val);
}

/**
 * \brief Registers an on-change callback for CVA.
 * \param component The slider component.
 * \param callback The callback to register.
 * \param user_data User data for the callback.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief slider_cva_register_on_change.
 * @param component Parameter component.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t slider_cva_register_on_change(
    void *component,
    ui_error_t (*callback)(union ui_signal_payload new_value, void *user_data),
    void *user_data) {
  struct ui_slider_base *slider = (struct ui_slider_base *)component;
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  slider->cva_on_change = callback;
  slider->cva_on_change_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * \brief Registers an on-touched callback for CVA.
 * \param component The slider component.
 * \param callback The callback to register.
 * \param user_data User data for the callback.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief slider_cva_register_on_touched.
 * @param component Parameter component.
 * @param callback Parameter callback.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t slider_cva_register_on_touched(
    void *component, ui_error_t (*callback)(void *user_data), void *user_data) {
  struct ui_slider_base *slider = (struct ui_slider_base *)component;
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  slider->cva_on_touched = callback;
  slider->cva_on_touched_user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * \brief Sets the disabled state from CVA.
 * \param component The slider component.
 * \param is_disabled The disabled state.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief slider_cva_set_disabled_state.
 * @param component Parameter component.
 * @param is_disabled Parameter is_disabled.
 * @return Return value.
 */
static ui_error_t slider_cva_set_disabled_state(void *component,
                                                int is_disabled) {
  struct ui_slider_base *slider = (struct ui_slider_base *)component;
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  return ui_slider_base_set_disabled(slider, is_disabled);
}

/**
 * \brief Creates a new slider base component.
 * \param out_slider Pointer to store the component.
 * \param out_cva Optional pointer to store the CVA.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_create(struct ui_slider_base **out_slider,
                                 struct ui_control_value_accessor *out_cva) {
  struct ui_slider_base *slider = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_dom_node *root_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_slider) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  slider = (struct ui_slider_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_slider_base));
  if (!slider) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(slider, 0, sizeof(*slider));

  slider->min_val = 0.0f;
  slider->max_val = 100.0f;
  slider->value = 0.0f;
  slider->step = 0.0f;

  rc = ui_component_create(&slider->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_gesture_recognizer_create(&slider->gesture_recognizer);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(root_node, "input");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "type", "range");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "role", "slider");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "tabindex", "0");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_css_parse_stylesheet(ui_slider_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_component_set_default_style(slider->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  slider->component->shadow_root = root_node;
  root_node = NULL; /* Owned by component now */

  rc = update_dom_state(slider);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (out_cva) {
    out_cva->component = slider;
    out_cva->write_value = slider_cva_write_value;
    out_cva->register_on_change = slider_cva_register_on_change;
    out_cva->register_on_touched = slider_cva_register_on_touched;
    out_cva->set_disabled_state = slider_cva_set_disabled_state;
  }

  *out_slider = slider;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (slider->gesture_recognizer) {
    rc = ui_error_coalesce_destroy(
        rc, ui_gesture_recognizer_destroy(slider->gesture_recognizer));
  }
  if (slider->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(slider->component));
  }
  C_MULTIPLATFORM_FREE(slider);
  return rc;
}

/**
 * \brief Destroys a slider base component.
 * \param slider The component to destroy.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_destroy(struct ui_slider_base *slider) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!slider)
    return UI_ERROR_NONE;
  slider->on_change = NULL;
  slider->user_data = NULL;
  slider->cva_on_change = NULL;
  slider->cva_on_change_user_data = NULL;
  slider->cva_on_touched = NULL;
  slider->cva_on_touched_user_data = NULL;
  if (slider->gesture_recognizer) {
    rc = ui_error_coalesce_destroy(
        rc, ui_gesture_recognizer_destroy(slider->gesture_recognizer));
    slider->gesture_recognizer = NULL;
  }
  if (slider->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(slider->component));
    slider->component = NULL;
  }
  C_MULTIPLATFORM_FREE(slider);
  return rc;
}

/**
 * \brief Sets the minimum value.
 * \param slider The slider component.
 * \param min The minimum value.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_min(struct ui_slider_base *slider, float min) {
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  slider->min_val = min;
  if (slider->max_val < slider->min_val)
    slider->max_val = slider->min_val;
  if (slider->value < slider->min_val) {
    ui_error_t set_rc = ui_slider_base_set_value(slider, slider->min_val);
    if (set_rc != UI_ERROR_NONE)
      return set_rc;
  }
  return update_dom_state(slider);
}

/**
 * \brief Sets the maximum value.
 * \param slider The slider component.
 * \param max The maximum value.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_max(struct ui_slider_base *slider, float max) {
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  slider->max_val = max;
  if (slider->min_val > slider->max_val)
    slider->min_val = slider->max_val;
  if (slider->value > slider->max_val) {
    ui_error_t set_rc = ui_slider_base_set_value(slider, slider->max_val);
    if (set_rc != UI_ERROR_NONE)
      return set_rc;
  }
  return update_dom_state(slider);
}

/**
 * \brief Sets the current value.
 * \param slider The slider component.
 * \param value The value to set.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_value(struct ui_slider_base *slider,
                                    float value) {
  ui_error_t rc;

  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;

  if (value < slider->min_val)
    value = slider->min_val;
  if (value > slider->max_val)
    value = slider->max_val;

  if (slider->step > 0.0f) {
    /* Snapping logic */
    float steps = (value - slider->min_val) / slider->step;
    value = slider->min_val + (float)floor(steps + 0.5f) * slider->step;
    if (value > slider->max_val)
      value = slider->max_val;
  }

  if (slider->value != value) {
    slider->value = value;
    rc = update_dom_state(slider);
    if (rc != UI_ERROR_NONE)
      return rc;
    if (slider->on_change) {
      ui_error_t oc_rc =
          slider->on_change(slider, slider->value, slider->user_data);
      if (oc_rc != UI_ERROR_NONE)
        return oc_rc;
    }
    rc = trigger_cva_change(slider);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Gets the current value.
 * \param slider The slider component.
 * \param out_value Pointer to store the value.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_get_value(const struct ui_slider_base *slider,
                                    float *out_value) {
  if (!slider || !out_value)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_value = slider->value;
  return UI_ERROR_NONE;
}

/**
 * \brief Sets the step value.
 * \param slider The slider component.
 * \param step The step value.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_step(struct ui_slider_base *slider, float step) {
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  if (step < 0.0f)
    step = 0.0f;
  slider->step = step;
  return ui_slider_base_set_value(slider,
                                  slider->value); /* Re-snap if necessary */
}

/**
 * \brief Sets the disabled state.
 * \param slider The slider component.
 * \param disabled The disabled state.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_disabled(struct ui_slider_base *slider,
                                       int disabled) {
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  slider->disabled = disabled;
  return update_dom_state(slider);
}

/**
 * \brief Sets the on change callback.
 * \param slider The slider component.
 * \param on_change The callback function.
 * \param user_data User data for the callback.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_on_change(struct ui_slider_base *slider,
                                        ui_slider_on_change_t on_change,
                                        void *user_data) {
  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  slider->on_change = on_change;
  slider->user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * \brief Sets the value based on a normalized position (0.0 to 1.0).
 * \param slider The slider component.
 * \param normalized_position The normalized position.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_set_normalized_value(struct ui_slider_base *slider,
                                               float normalized_position) {
  float range;
  float new_value;
  ui_error_t rc;

  if (!slider)
    return UI_ERROR_INVALID_ARGUMENT;
  if (slider->disabled)
    return UI_ERROR_NONE;

  if (normalized_position < 0.0f)
    normalized_position = 0.0f;
  if (normalized_position > 1.0f)
    normalized_position = 1.0f;

  range = slider->max_val - slider->min_val;
  new_value = slider->min_val + (range * normalized_position);

  rc = trigger_cva_touched(slider);
  if (rc != UI_ERROR_NONE)
    return rc;
  return ui_slider_base_set_value(slider, new_value);
}

/**
 * \brief Processes an event.
 * \param slider The slider component.
 * \param event The event.
 * \param timestamp_ms The timestamp.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_process_event(struct ui_slider_base *slider,
                                        const struct ui_event *event,
                                        double timestamp_ms) {
  ui_error_t rc;

  if (timestamp_ms > 0.0) {
  }
  if (!slider || !event)
    return UI_ERROR_INVALID_ARGUMENT;
  if (slider->disabled)
    return UI_ERROR_NONE;

  if (event->type == UI_EVENT_KEY_DOWN) {
    float increment = slider->step > 0.0f
                          ? slider->step
                          : (slider->max_val - slider->min_val) * 0.1f;
    enum ui_key_code key =
        (enum ui_key_code)event->event_data.keyboard.key_code;

    if (increment == 0.0f)
      increment = 1.0f;

    rc = ui_bidi_normalize_horizontal_key(key, &key);
    if (rc != UI_ERROR_NONE)
      return rc;

    if (key == UI_KEY_LEFT || key == UI_KEY_DOWN) {
      rc = trigger_cva_touched(slider);
      if (rc != UI_ERROR_NONE)
        return rc;
      return ui_slider_base_set_value(slider, slider->value - increment);
    } else if (key == UI_KEY_RIGHT || key == UI_KEY_UP) {
      rc = trigger_cva_touched(slider);
      if (rc != UI_ERROR_NONE)
        return rc;
      return ui_slider_base_set_value(slider, slider->value + increment);
    } else if (key == UI_KEY_HOME) {
      rc = trigger_cva_touched(slider);
      if (rc != UI_ERROR_NONE)
        return rc;
      return ui_slider_base_set_value(slider, slider->min_val);
    } else if (key == UI_KEY_END) {
      rc = trigger_cva_touched(slider);
      if (rc != UI_ERROR_NONE)
        return rc;
      return ui_slider_base_set_value(slider, slider->max_val);
    }
  }

  return UI_ERROR_NONE;
}
/**
 * \brief Gets the base component for the slider.
 * \param slider The slider component.
 * \param out_component Pointer to store the component.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_slider_base_get_component(struct ui_slider_base *slider,
                                        struct ui_component **out_component) {
  if (!slider || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = slider->component;
  return UI_ERROR_NONE;
}
