/**
 * @file fluent2_controls.h
 * @brief Microsoft Fluent 2 interactive controls layered over Headless CDK
 * primitives with full Control Value Accessor (CVA) bindings.
 */

#ifndef FLUENT2_FLUENT2_CONTROLS_H
#define FLUENT2_FLUENT2_CONTROLS_H

/* clang-format off */
#include "ui_button_base.h"
#include "ui_checkbox_base.h"
#include "ui_control_value_accessor.h"
#include "ui_engine.h"
#include "ui_error.h"
#include "ui_input_base.h"
#include "ui_radio_group_base.h"
#include "ui_select_base.h"
#include "ui_slide_toggle_base.h"
#include "ui_slider_base.h"
#include "ui_split_button_base.h"
#include "ui_toggle_base.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @enum fluent2_button_appearance
 * @brief Microsoft Fluent 2 button visual appearances.
 */
enum fluent2_button_appearance {
  FLUENT2_BUTTON_PRIMARY = 0,     /**< High-emphasis brand CTA */
  FLUENT2_BUTTON_STANDARD,        /**< Neutral surface with accessible stroke */
  FLUENT2_BUTTON_OUTLINE,         /**< Transparent surface with stroke */
  FLUENT2_BUTTON_SUBTLE,          /**< Borderless until hovered */
  FLUENT2_BUTTON_TRANSPARENT,     /**< Text-only link style */
  FLUENT2_BUTTON_APPEARANCE_COUNT /**< Sentinel appearance count */
};

/** @brief Opaque Fluent 2 push button wrapping `ui_button_base`. */
struct fluent2_button;
/** @brief Opaque Fluent 2 split button wrapping `ui_split_button_base`. */
struct fluent2_split_button;
/** @brief Opaque Fluent 2 latching toggle button wrapping `ui_toggle_base`. */
struct fluent2_toggle_button;
/** @brief Opaque Fluent 2 tri-state checkbox wrapping `ui_checkbox_base`. */
struct fluent2_checkbox;
/** @brief Opaque Fluent 2 radio group wrapping `ui_radio_group_base`. */
struct fluent2_radio_group;
/** @brief Opaque Fluent 2 pill switch wrapping `ui_slide_toggle_base`. */
struct fluent2_switch;
/** @brief Opaque Fluent 2 slider wrapping `ui_slider_base`. */
struct fluent2_slider;
/** @brief Opaque Fluent 2 single-line input wrapping `ui_input_base`. */
struct fluent2_input;
/** @brief Opaque Fluent 2 dropdown combobox wrapping `ui_select_base`. */
struct fluent2_combobox;

/**
 * @brief Creates a Fluent 2 push button.
 * @param engine Non-NULL UI engine handle.
 * @param appearance Visual appearance token.
 * @param out_button Receives allocated Fluent 2 button.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_button_create(
    struct ui_engine *engine, enum fluent2_button_appearance appearance,
    struct fluent2_button **out_button);

/**
 * @brief Destroys a Fluent 2 push button.
 * @param button Button handle to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_button_destroy(struct fluent2_button *button);

/**
 * @brief Sets display label text on a Fluent 2 button.
 * @param button Button handle.
 * @param text Label string.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_button_set_text(struct fluent2_button *button, const char *text);

/**
 * @brief Queries appearance variant of a Fluent 2 button.
 * @param button Button handle.
 * @param out_appearance Receives appearance enum.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_button_get_appearance(const struct fluent2_button *button,
                              enum fluent2_button_appearance *out_appearance);

/**
 * @brief Retrieves underlying `ui_button_base` primitive.
 * @param button Button handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_button_get_base(
    struct fluent2_button *button, struct ui_button_base **out_base);

/**
 * @brief Creates a Fluent 2 split button.
 * @param engine Non-NULL UI engine handle.
 * @param out_split Receives allocated split button.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_split_button_create(
    struct ui_engine *engine, struct fluent2_split_button **out_split);

/**
 * @brief Destroys a Fluent 2 split button.
 * @param split Split button handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_split_button_destroy(struct fluent2_split_button *split);

/**
 * @brief Sets primary action text on a Fluent 2 split button.
 * @param split Split button handle.
 * @param text Label string.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_split_button_set_text(
    struct fluent2_split_button *split, const char *text);

/**
 * @brief Retrieves underlying `ui_split_button_base` primitive.
 * @param split Split button handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_split_button_get_base(
    struct fluent2_split_button *split, struct ui_split_button_base **out_base);

/**
 * @brief Creates a Fluent 2 latching toggle button.
 * @param engine Non-NULL UI engine handle.
 * @param out_toggle Receives allocated toggle button.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_toggle_button_create(
    struct ui_engine *engine, struct fluent2_toggle_button **out_toggle,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 latching toggle button.
 * @param toggle Toggle button handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_toggle_button_destroy(struct fluent2_toggle_button *toggle);

/**
 * @brief Sets checked state on a Fluent 2 toggle button.
 * @param toggle Toggle button handle.
 * @param checked Non-zero for checked, 0 for unchecked.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_toggle_button_set_checked(
    struct fluent2_toggle_button *toggle, int checked);

/**
 * @brief Queries checked state on a Fluent 2 toggle button.
 * @param toggle Toggle button handle.
 * @param out_checked Receives 1 if checked, 0 if unchecked.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_toggle_button_is_checked(
    const struct fluent2_toggle_button *toggle, int *out_checked);

/**
 * @brief Creates a Fluent 2 tri-state checkbox.
 * @param engine Non-NULL UI engine handle.
 * @param out_checkbox Receives allocated checkbox.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_checkbox_create(
    struct ui_engine *engine, struct fluent2_checkbox **out_checkbox,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 checkbox.
 * @param checkbox Checkbox handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_checkbox_destroy(struct fluent2_checkbox *checkbox);

/**
 * @brief Sets tri-state (`UNCHECKED`, `CHECKED`, `INDETERMINATE`) on a Fluent 2
 * checkbox.
 * @param checkbox Checkbox handle.
 * @param state Desired checkbox state.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_checkbox_set_state(
    struct fluent2_checkbox *checkbox, enum ui_checkbox_state state);

/**
 * @brief Queries current tri-state of a Fluent 2 checkbox.
 * @param checkbox Checkbox handle.
 * @param out_state Receives current checkbox state.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_checkbox_get_state(
    struct fluent2_checkbox *checkbox, enum ui_checkbox_state *out_state);

/**
 * @brief Sets text label on a Fluent 2 checkbox.
 * @param checkbox Checkbox handle.
 * @param label Label string.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_checkbox_set_label(
    struct fluent2_checkbox *checkbox, const char *label);

/**
 * @brief Creates a Fluent 2 radio group.
 * @param engine Non-NULL UI engine handle.
 * @param out_group Receives allocated radio group.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_radio_group_create(
    struct ui_engine *engine, struct fluent2_radio_group **out_group,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 radio group.
 * @param group Radio group handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_radio_group_destroy(struct fluent2_radio_group *group);

/**
 * @brief Retrieves underlying `ui_radio_group_base` primitive.
 * @param group Radio group handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_radio_group_get_base(
    struct fluent2_radio_group *group, struct ui_radio_group_base **out_base);

/**
 * @brief Creates a Fluent 2 pill switch.
 * @param engine Non-NULL UI engine handle.
 * @param out_switch Receives allocated Fluent 2 switch.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_switch_create(
    struct ui_engine *engine, struct fluent2_switch **out_switch,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 pill switch.
 * @param sw Switch handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_switch_destroy(struct fluent2_switch *sw);

/**
 * @brief Sets checked state on a Fluent 2 pill switch.
 * @param sw Switch handle.
 * @param checked Non-zero for ON, 0 for OFF.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_switch_set_checked(struct fluent2_switch *sw, int checked);

/**
 * @brief Queries checked state on a Fluent 2 pill switch.
 * @param sw Switch handle.
 * @param out_checked Receives 1 if ON, 0 if OFF.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_switch_get_checked(const struct fluent2_switch *sw, int *out_checked);

/**
 * @brief Creates a Fluent 2 slider control.
 * @param engine Non-NULL UI engine handle.
 * @param out_slider Receives allocated Fluent 2 slider.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_slider_create(
    struct ui_engine *engine, struct fluent2_slider **out_slider,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 slider control.
 * @param slider Slider handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_slider_destroy(struct fluent2_slider *slider);

/**
 * @brief Configures `[min_val, max_val]` and current `value` on a Fluent 2
 * slider.
 * @param slider Slider handle.
 * @param min_val Minimum track value.
 * @param max_val Maximum track value.
 * @param value Current slider value.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_slider_configure(
    struct fluent2_slider *slider, float min_val, float max_val, float value);

/**
 * @brief Queries current value of a Fluent 2 slider.
 * @param slider Slider handle.
 * @param out_value Receives current slider value.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_slider_get_value(const struct fluent2_slider *slider, float *out_value);

/**
 * @brief Creates a Fluent 2 underlined text input control.
 * @param engine Non-NULL UI engine handle.
 * @param out_input Receives allocated Fluent 2 input.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_input_create(struct ui_engine *engine, struct fluent2_input **out_input,
                     struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 text input control.
 * @param input Input handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_input_destroy(struct fluent2_input *input);

/**
 * @brief Sets text content and optional placeholder on a Fluent 2 input.
 * @param input Input handle.
 * @param text Current text string.
 * @param placeholder Optional placeholder string (or NULL).
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_input_set_text_and_placeholder(
    struct fluent2_input *input, const char *text, const char *placeholder);

/**
 * @brief Queries current text content of a Fluent 2 input.
 * @param input Input handle.
 * @param out_text Receives borrowed current text string.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_input_get_text(
    const struct fluent2_input *input, const char **out_text);

/**
 * @brief Creates a Fluent 2 dropdown combobox control.
 * @param engine Non-NULL UI engine handle.
 * @param out_combo Receives allocated combobox.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_combobox_create(
    struct ui_engine *engine, struct fluent2_combobox **out_combo,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 dropdown combobox control.
 * @param combo Combobox handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_combobox_destroy(struct fluent2_combobox *combo);

/**
 * @brief Appends a selectable option to a Fluent 2 combobox.
 * @param combo Combobox handle.
 * @param label Display text.
 * @param value Option value string.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_combobox_add_option(
    struct fluent2_combobox *combo, const char *label, const char *value);

/**
 * @brief Retrieves underlying `ui_select_base` primitive.
 * @param combo Combobox handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_combobox_get_base(
    struct fluent2_combobox *combo, struct ui_select_base **out_base);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FLUENT2_FLUENT2_CONTROLS_H */
