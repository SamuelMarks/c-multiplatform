/**
 * @file ui_layout_internal.h
 * @brief Internal shared declarations for the modular CSS layout engine.
 */

#ifndef UI_LAYOUT_INTERNAL_H
#define UI_LAYOUT_INTERNAL_H

/* clang-format off */
#include "ui_layout.h"
#include "ui_css_values.h"
#include "ui_internal_mem.h"
#include "ui_web_bridge.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock hook signature for CSS computed property lookup.
 */
typedef ui_error_t (*ui_layout_get_prop_fn)(
    const struct ui_css_computed_style *style, const char *name,
    const char **out_value);

/**
 * @brief Mock hook signature for CSS style resolution.
 */
typedef ui_error_t (*ui_layout_resolve_style_fn)(
    const struct ui_css_stylesheet *sheet, const struct ui_dom_node *node,
    struct ui_css_computed_style **out_style);

/**
 * @brief Mock hook signature for CSS computed style destruction.
 */
typedef ui_error_t (*ui_layout_destroy_style_fn)(
    struct ui_css_computed_style *style);

/** @brief Fault-injection selector for flex (1) or block (2) compute. */
extern int g_layout_compute_mock_fail;

/** @brief Countdown fault-injection counter for recursive layout compute. */
extern int g_layout_compute_countdown_fail;

/** @brief Optional test override for `ui_css_computed_style_get_property`. */
extern ui_layout_get_prop_fn g_ui_layout_mock_get_prop;

/** @brief Optional test override for `ui_css_resolve_style`. */
extern ui_layout_resolve_style_fn g_ui_layout_mock_resolve_style;

/** @brief Optional test override for `ui_css_computed_style_destroy`. */
extern ui_layout_destroy_style_fn g_ui_layout_mock_destroy_style;

/**
 * @brief Executes internal layout tree null-guard coverage checks.
 * @return Error code from invalid node creation.
 */
ui_error_t run_layout_tree_coverage(void);
#endif /* UI_TEST_MOCK_ALLOC */

/**
 * @brief Queries a property from a computed CSS style (with test hook support).
 * @param[in] style Computed CSS style handle.
 * @param[in] name CSS property name.
 * @param[out] out_value Receives the property value string.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t
ui_layout_style_get_property(const struct ui_css_computed_style *style,
                             const char *name, const char **out_value);

/**
 * @brief Resolves computed CSS style for a DOM node (with test hook support).
 * @param[in] sheet Stylesheet to evaluate.
 * @param[in] node Target DOM node.
 * @param[out] out_style Receives the newly allocated computed style.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_style_resolve(const struct ui_css_stylesheet *sheet,
                                   const struct ui_dom_node *node,
                                   struct ui_css_computed_style **out_style);

/**
 * @brief Destroys a computed CSS style (with test hook support).
 * @param[in] style Computed style handle to destroy.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_style_destroy(struct ui_css_computed_style *style);

/**
 * @brief Queries an optional CSS property, normalizing `UI_ERROR_NOT_FOUND` to
 * `NULL`.
 * @param[in] style Computed CSS style handle.
 * @param[in] name CSS property name.
 * @param[out] out_val Receives the property value string, or `NULL` if absent.
 * @return `UI_ERROR_NONE` if found or absent, or a fatal error code.
 */
ui_error_t
ui_layout_get_optional_prop(const struct ui_css_computed_style *style,
                            const char *name, const char **out_val);

/**
 * @brief Copies a NUL-terminated string into a fixed-capacity buffer safely.
 * @param[out] dst Destination character buffer.
 * @param[in] dst_size Total capacity of `dst` in bytes.
 * @param[in] src Source NUL-terminated string.
 */
void write_layout_copy_str(char *dst, size_t dst_size, const char *src);

/**
 * @brief Allocates and initializes a layout tree node.
 * @param[in] dom_node Backing DOM node, or `NULL` for anonymous boxes.
 * @param[in] style Computed CSS style transferred to the node, or `NULL`.
 * @param[in] is_anonymous Non-zero when creating an anonymous wrapper box.
 * @param[out] out_node Receives the allocated layout node.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_create_node(const struct ui_dom_node *dom_node,
                                 struct ui_css_computed_style *style,
                                 int is_anonymous,
                                 struct ui_layout_node **out_node);

/**
 * @brief Recursively generates a layout subtree from a DOM node and stylesheet.
 * @param[in] dom_node Root DOM node of the subtree.
 * @param[in] stylesheet Active CSS stylesheet.
 * @param[out] out_layout_node Receives the generated layout node, or `NULL` for
 * `display: none`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t
ui_layout_build_tree_recursive(const struct ui_dom_node *dom_node,
                               const struct ui_css_stylesheet *stylesheet,
                               struct ui_layout_node **out_layout_node);

/**
 * @brief Initializes defaults and resolves all CSS box-model metrics on a node.
 * @param[in,out] node Target layout node.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_compute_box_model(struct ui_layout_node *node);

/**
 * @brief Resolves typography, writing-mode, color, background, and border-image
 * properties on a layout node.
 * @param[in,out] node Target layout node with non-NULL `computed_style`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_apply_visual_typography_props(struct ui_layout_node *node);

/**
 * @brief Resolves fragmentation, multi-column, overflow, alignment, and flex
 * item/container properties on a layout node.
 * @param[in,out] node Target layout node with non-NULL `computed_style`.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_apply_flow_flex_props(struct ui_layout_node *node);

/**
 * @brief Computes normal-flow block, multi-column, and inline child layout.
 * @param[in,out] node Block container layout node.
 * @param[in] available_width Available containing block width.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_compute_block(struct ui_layout_node *node,
                                   float available_width);

/**
 * @brief Computes multi-pass flexbox line wrapping, grow/shrink, and alignment.
 * @param[in,out] node Flex container layout node.
 * @param[in] available_width Available containing block width.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t ui_layout_compute_flex(struct ui_layout_node *node,
                                  float available_width);

/**
 * @brief Resolves a CSS length value into pixels.
 * @param[in] val_str CSS length string.
 * @param[out] out_length Receives resolved pixel length.
 * @return `UI_ERROR_NONE` on success, or a parse error code.
 */
ui_error_t ui_layout_resolve_length(const char *val_str, float *out_length);

/**
 * @brief Resolves a CSS sizing value (`auto`, intrinsic keywords, `%`, or px).
 * @param[in] val_str CSS size string.
 * @param[out] out_length Receives numeric size or percentage value.
 * @param[out] out_type Receives the resolved size unit category.
 * @return `UI_ERROR_NONE` on success, or a parse error code.
 */
ui_error_t ui_layout_resolve_size(const char *val_str, float *out_length,
                                  enum ui_layout_size_type *out_type);

/**
 * @brief Parses a 1-to-4 token CSS box-edge shorthand (`margin`, `padding`,
 * `border-width`).
 * @param[in] shorthand CSS shorthand string.
 * @param[out] out_metrics Receives Top, Right, Bottom, Left resolved lengths.
 * @return `UI_ERROR_NONE` on success, or a parse error code.
 */
ui_error_t ui_layout_parse_shorthand_4(const char *shorthand,
                                       float out_metrics[4]);

/**
 * @brief Parses a CSS `background-size` declaration.
 * @param[in] val CSS value string.
 * @param[out] out_size Receives parsed background size structure.
 * @return `UI_ERROR_NONE` on success, or a parse error code.
 */
ui_error_t
ui_layout_parse_background_size(const char *val,
                                struct ui_layout_background_size *out_size);

/**
 * @brief Parses a uniform CSS `border-radius` length into all four corners.
 * @param[in] val CSS length string.
 * @param[out] out_radius Receives `[4][2]` corner radii.
 * @return `UI_ERROR_NONE` on success, or a parse error code.
 */
ui_error_t ui_layout_parse_border_radius(const char *val,
                                         float out_radius[4][2]);

/**
 * @brief Parses a CSS `text-size-adjust` declaration.
 * @param[in] val CSS value string.
 * @param[out] out_adjust Receives parsed text size adjustment structure.
 * @return `UI_ERROR_NONE` on success, or a parse error code.
 */
ui_error_t
ui_layout_parse_text_size_adjust(const char *val,
                                 struct ui_layout_text_size_adjust *out_adjust);

/**
 * @brief Parses a CSS fragmentation break keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_break`.
 */
void parse_layout_break(const char *val, enum ui_layout_break *out_val);

/**
 * @brief Parses a CSS `overflow` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_overflow`.
 */
void parse_layout_overflow(const char *val, enum ui_layout_overflow *out_val);

/**
 * @brief Parses a CSS Exclusions `wrap-flow` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_wrap_flow`.
 */
void parse_layout_wrap_flow(const char *val, enum ui_layout_wrap_flow *out_val);

/**
 * @brief Parses a CSS Exclusions `wrap-through` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_wrap_through`.
 */
void parse_layout_wrap_through(const char *val,
                               enum ui_layout_wrap_through *out_val);

/**
 * @brief Parses a CSS `white-space` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_white_space`.
 */
void parse_layout_white_space(const char *val,
                              enum ui_layout_white_space *out_val);

/**
 * @brief Parses a CSS `text-align` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_text_align`.
 */
void parse_layout_text_align(const char *val,
                             enum ui_layout_text_align *out_val);

/**
 * @brief Parses a CSS `word-break` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_word_break`.
 */
void parse_layout_word_break(const char *val,
                             enum ui_layout_word_break *out_val);

/**
 * @brief Parses a CSS `hyphens` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_hyphens`.
 */
void parse_layout_hyphens(const char *val, enum ui_layout_hyphens *out_val);

/**
 * @brief Parses a single-axis CSS `background-repeat` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_background_repeat`.
 */
void parse_layout_background_repeat_single(
    const char *val, enum ui_layout_background_repeat *out_val);

/**
 * @brief Parses a CSS `box-decoration-break` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_box_decoration_break`.
 */
void parse_layout_box_decoration_break(
    const char *val, enum ui_layout_box_decoration_break *out_val);

/**
 * @brief Parses a CSS `box-shadow` declaration.
 * @param[in] val CSS shadow value string.
 * @param[out] shadows Destination shadow array.
 * @param[out] count Receives populated shadow count.
 */
void parse_layout_box_shadow(const char *val,
                             struct ui_layout_box_shadow *shadows, int *count);

/**
 * @brief Parses a CSS `margin-trim` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_margin_trim`.
 */
void parse_layout_margin_trim(const char *val,
                              enum ui_layout_margin_trim *out_val);

/**
 * @brief Parses a CSS `aspect-ratio` declaration.
 * @param[in] val CSS ratio value string.
 * @param[out] out_val Receives width/height ratio (`0.0f` for `auto`).
 */
void parse_layout_aspect_ratio(const char *val, float *out_val);

/**
 * @brief Parses a CSS `writing-mode` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_writing_mode`.
 */
void parse_layout_writing_mode(const char *val,
                               enum ui_layout_writing_mode *out_val);

/**
 * @brief Parses a CSS `direction` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_direction`.
 */
void parse_layout_direction(const char *val, enum ui_layout_direction *out_val);

/**
 * @brief Parses a CSS `unicode-bidi` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_unicode_bidi`.
 */
void parse_layout_unicode_bidi(const char *val,
                               enum ui_layout_unicode_bidi *out_val);

/**
 * @brief Parses a CSS `line-grid` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_line_grid`.
 */
void parse_layout_line_grid(const char *val, enum ui_layout_line_grid *out_val);

/**
 * @brief Parses a CSS `line-snap` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_line_snap`.
 */
void parse_layout_line_snap(const char *val, enum ui_layout_line_snap *out_val);

/**
 * @brief Parses a CSS `box-snap` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_box_snap`.
 */
void parse_layout_box_snap(const char *val, enum ui_layout_box_snap *out_val);

/**
 * @brief Parses a CSS `block-step-insert` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_block_step_insert`.
 */
void parse_layout_block_step_insert(const char *val,
                                    enum ui_layout_block_step_insert *out_val);

/**
 * @brief Parses a CSS `block-step-align` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_block_step_align`.
 */
void parse_layout_block_step_align(const char *val,
                                   enum ui_layout_block_step_align *out_val);

/**
 * @brief Parses a CSS `block-step-round` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_block_step_round`.
 */
void parse_layout_block_step_round(const char *val,
                                   enum ui_layout_block_step_round *out_val);

/**
 * @brief Parses a CSS `color-scheme` declaration into bitmask flags.
 * @param[in] val CSS value string.
 * @param[out] out_val Receives parsed `enum ui_layout_color_scheme`.
 */
void parse_layout_color_scheme(const char *val,
                               enum ui_layout_color_scheme *out_val);

/**
 * @brief Parses a CSS `print-color-adjust` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_print_color_adjust`.
 */
void parse_layout_print_color_adjust(
    const char *val, enum ui_layout_print_color_adjust *out_val);

/**
 * @brief Parses a CSS `forced-color-adjust` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_forced_color_adjust`.
 */
void parse_layout_forced_color_adjust(
    const char *val, enum ui_layout_forced_color_adjust *out_val);

/**
 * @brief Parses a CSS `text-orientation` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_text_orientation`.
 */
void parse_layout_text_orientation(const char *val,
                                   enum ui_layout_text_orientation *out_val);

/**
 * @brief Parses CSS `text-decoration-line` flags.
 * @param[in] val CSS value string.
 * @param[out] out_val Receives bitmask of `UI_LAYOUT_TEXT_DECORATION_LINE_*`.
 */
void parse_layout_text_decoration_line(const char *val, int *out_val);

/**
 * @brief Parses a CSS `text-decoration-style` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_text_decoration_style`.
 */
void parse_layout_text_decoration_style(
    const char *val, enum ui_layout_text_decoration_style *out_val);

/**
 * @brief Parses a CSS `font-style` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_font_style`.
 */
void parse_layout_font_style(const char *val,
                             enum ui_layout_font_style *out_val);

/**
 * @brief Parses a CSS `font-stretch` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_font_stretch`.
 */
void parse_layout_font_stretch(const char *val,
                               enum ui_layout_font_stretch *out_val);

/**
 * @brief Parses a CSS `font-weight` keyword or numeric weight.
 * @param[in] val CSS value string.
 * @param[out] out_val Receives numeric weight (100..900).
 */
void parse_layout_font_weight(const char *val, int *out_val);

/**
 * @brief Parses a CSS Box Alignment keyword.
 * @param[in] val CSS keyword string.
 * @param[in] default_val Fallback alignment when keyword is unrecognized.
 * @param[out] out_val Receives parsed `enum ui_layout_alignment`.
 */
void parse_layout_alignment(const char *val,
                            enum ui_layout_alignment default_val,
                            enum ui_layout_alignment *out_val);

/**
 * @brief Parses a CSS `flex-direction` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_flex_direction`.
 */
void parse_layout_flex_direction(const char *val,
                                 enum ui_layout_flex_direction *out_val);

/**
 * @brief Parses a CSS `flex-wrap` keyword.
 * @param[in] val CSS keyword string.
 * @param[out] out_val Receives parsed `enum ui_layout_flex_wrap`.
 */
void parse_layout_flex_wrap(const char *val, enum ui_layout_flex_wrap *out_val);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_LAYOUT_INTERNAL_H */
