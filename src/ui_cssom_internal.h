/**
 * @file ui_cssom_internal.h
 * @brief Internal shared CSSOM selector matching, specificity, and cascade
 * helpers.
 */

#ifndef UI_CSSOM_INTERNAL_H
#define UI_CSSOM_INTERNAL_H

/* clang-format off */
#include "ui_cssom.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Checks whether a whitespace-delimited class list contains a class.
 *
 * @param class_list Whitespace-delimited class attribute string.
 * @param class_name Target class name to search for.
 * @param out_found Output flag set to 1 if found, 0 otherwise.
 */
void is_cssom_class_in_list(const char *class_list, const char *class_name,
                            int *out_found);

/**
 * @brief Checks whether a condition string starts with a standalone keyword.
 *
 * @param p Pointer into the condition string.
 * @param word Keyword to test (e.g. "not", "and", "or", "selector").
 * @param out_matched Output flag set to 1 if matched, 0 otherwise.
 */
void is_cssom_cond_word(const char *p, const char *word, int *out_matched);

/**
 * @brief Computes CSS selector specificity tuple `(a, b, c)`.
 *
 * @param sel Selector node.
 * @param a Output count of ID selectors.
 * @param b Output count of class, attribute, and pseudo-class selectors.
 * @param c Output count of type and pseudo-element selectors.
 */
void get_cssom_selector_specificity(const struct ui_css_selector *sel, int *a,
                                    int *b, int *c);

/**
 * @brief Checks whether a DOM node falls within an `@scope` start/end boundary.
 *
 * @param scope_start Optional scoping root selector list.
 * @param scope_end Optional scoping limit selector list.
 * @param node DOM node being styled.
 * @param out_matched Output flag set to 1 if inside scope, 0 otherwise.
 */
void is_cssom_in_scope(const struct ui_css_selector *scope_start,
                       const struct ui_css_selector *scope_end,
                       const struct ui_dom_node *node, int *out_matched);

/**
 * @brief Checks whether any ancestor of a DOM node matches a selector list.
 *
 * @param selectors_list Head of selector list.
 * @param node DOM node whose ancestors are inspected.
 * @param out_matched Output flag set to 1 if an ancestor matches, 0 otherwise.
 */
void has_cssom_matching_ancestor(const struct ui_css_selector *selectors_list,
                                 const struct ui_dom_node *node,
                                 int *out_matched);

/**
 * @brief Evaluates whether a single CSS selector matches a DOM node.
 *
 * @param selector Selector to evaluate.
 * @param node DOM node to test.
 * @param out_matched Output flag set to 1 if matched, 0 otherwise.
 */
void is_cssom_selector_matching(const struct ui_css_selector *selector,
                                const struct ui_dom_node *node,
                                int *out_matched);

/**
 * @brief Allocates and zero-initializes an empty computed CSS style object.
 *
 * @param out_style Non-NULL output pointer receiving the allocated style.
 * @return `UI_ERROR_NONE` on success, `UI_ERROR_INVALID_ARGUMENT` if
 * `out_style` is NULL, or `UI_ERROR_OUT_OF_MEMORY` on allocation failure.
 */
ui_error_t
ui_cssom_computed_style_create(struct ui_css_computed_style **out_style);

/**
 * @brief Inserts or updates a computed property according to CSS cascade rules.
 *
 * @param style Target computed style object.
 * @param property_name CSS property name.
 * @param property_value CSS property value string.
 * @param is_important 1 if `!important`, 0 otherwise.
 * @param layer_order Cascade layer order index.
 * @param spec_a Specificity component A (IDs).
 * @param spec_b Specificity component B (classes, attributes, pseudo-classes).
 * @param spec_c Specificity component C (types, pseudo-elements).
 * @param source_order Document source order counter.
 * @return `UI_ERROR_NONE` on success, or an error code on allocation failure.
 */
ui_error_t ui_cssom_append_computed_declaration(
    struct ui_css_computed_style *style, const char *property_name,
    const char *property_value, int is_important, int layer_order, int spec_a,
    int spec_b, int spec_c, int source_order);

/**
 * @brief Evaluates an `@supports` condition expression.
 *
 * @param condition Condition string to parse and evaluate.
 * @param out_matched Output flag set to 1 if supported, 0 otherwise.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_PARSE_FAILED` on invalid
 * syntax.
 */
ui_error_t ui_cssom_eval_supports_condition(const char *condition,
                                            int *out_matched);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_CSSOM_INTERNAL_H */
