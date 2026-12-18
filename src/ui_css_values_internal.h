/**
 * @file ui_css_values_internal.h
 * @brief Internal shared helpers and portability macros for CSS value parsers.
 */

#ifndef UI_CSS_VALUES_INTERNAL_H
#define UI_CSS_VALUES_INTERNAL_H

/* clang-format off */
#include "ui_css_values.h"
#include "ui_types.h"
#include "ui_internal_mem.h"
#include "strtok_posix.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifndef UI_SSCANF
#if defined(_MSC_VER)
/** @cond */
#define UI_SSCANF sscanf_s
/** @endcond */
#else
/** @cond */
#define UI_SSCANF sscanf
/** @endcond */
#endif
#endif

#ifndef UI_STRTOK
#if defined(_MSC_VER)
/** @cond */
#define UI_STRTOK(str, delim, ctx) strtok_s((str), (delim), (ctx))
/** @endcond */
#else
/** @cond */
#define UI_STRTOK(str, delim, ctx) strtok_r((str), (delim), (ctx))
/** @endcond */
#endif
#endif

/**
 * @brief Advances a string pointer past leading whitespace characters.
 *
 * @param p_str Pointer to string cursor.
 */
void ui_css_values_trim_whitespace(const char **p_str);

/**
 * @brief Parses a single numeric CSS value and unit, advancing `*p_str`.
 *
 * @param p_str Pointer to string cursor.
 * @param out_value Output parsed scalar value and unit.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_PARSE_FAILED` on invalid
 * input.
 */
ui_error_t ui_css_values_parse_internal(const char **p_str,
                                        struct ui_css_value *out_value);

/**
 * @brief Extracts a CSS geometry box keyword from a string.
 *
 * @param str Input CSS string.
 * @param out_box Output geometry box enum (`UI_CSS_GEOMETRY_BOX_NONE` if none).
 */
void parse_css_values_geometry_box(const char *str,
                                   enum ui_css_geometry_box *out_box);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_CSS_VALUES_INTERNAL_H */
