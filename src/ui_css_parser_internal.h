/**
 * @file ui_css_parser_internal.h
 * @brief Internal token definitions, lexer primitives, and selector parser
 * declarations.
 */

#ifndef UI_CSS_PARSER_INTERNAL_H
#define UI_CSS_PARSER_INTERNAL_H

/* clang-format off */
#include "ui_css_parser.h"
#include "ui_error.h"
#include "ui_internal_mem.h"
#include <ctype.h>
#include <string.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Internal CSS token kinds emitted by the state-machine lexer.
 */
enum ui_css_token_type {
  TOKEN_EOF,             /**< End of file */
  TOKEN_IDENT,           /**< Identifier */
  TOKEN_HASH,            /**< Hash (#) */
  TOKEN_DOT,             /**< Dot (.) */
  TOKEN_COLON,           /**< Colon (:) */
  TOKEN_SEMICOLON,       /**< Semicolon (;) */
  TOKEN_COMMA,           /**< Comma (,) */
  TOKEN_LBRACE,          /**< Left brace ({) */
  TOKEN_RBRACE,          /**< Right brace (}) */
  TOKEN_LBRACKET,        /**< Left bracket ([) */
  TOKEN_RBRACKET,        /**< Right bracket (]) */
  TOKEN_LPAREN,          /**< Left parenthesis (() */
  TOKEN_RPAREN,          /**< Right parenthesis ()) */
  TOKEN_EQUALS,          /**< Equals (=) */
  TOKEN_PREFIX_MATCH,    /**< Prefix match (^=) */
  TOKEN_SUFFIX_MATCH,    /**< Suffix match ($=) */
  TOKEN_SUBSTRING_MATCH, /**< Substring match (*=) */
  TOKEN_DASH_MATCH,      /**< Dash match (|=) */
  TOKEN_INCLUDE_MATCH,   /**< Include match (~=) */
  TOKEN_ASTERISK,        /**< Asterisk (*) */
  TOKEN_STRING,          /**< String */
  TOKEN_AT_KEYWORD,      /**< At keyword (@) */
  TOKEN_ERROR            /**< Error */
};

/**
 * @brief Represents a single lexed CSS token span.
 */
struct ui_css_token {
  enum ui_css_token_type type; /**< Token classification. */
  const char *start;           /**< Pointer to first character in source. */
  size_t length;               /**< Byte length of token span. */
};

/**
 * @brief Represents the cursor state of the CSS tokenizer.
 */
struct ui_css_tokenizer {
  const char *text; /**< Source CSS text buffer. */
  size_t pos;       /**< Current byte offset. */
  size_t len;       /**< Total byte length of `text`. */
};

/**
 * @brief Lexes the next token from `tz`, skipping whitespace and comments.
 *
 * @param tz Active tokenizer state.
 * @param out_token Output token structure.
 */
void parse_css_lexer_next_tok(struct ui_css_tokenizer *tz,
                              struct ui_css_token *out_token);

/**
 * @brief Allocates a NUL-terminated copy of a token's text span.
 *
 * @param t Token to copy.
 * @param out_str Output allocated string pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
ui_error_t ui_css_lexer_dup_token_str(const struct ui_css_token *t,
                                      char **out_str);

/**
 * @brief Allocates a NUL-terminated copy of `[start, end)` with trailing
 * whitespace trimmed.
 *
 * @param start Range start pointer.
 * @param end Range end pointer.
 * @param out_str Output allocated string pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
ui_error_t ui_css_lexer_dup_range_trim(const char *start, const char *end,
                                       char **out_str);

/**
 * @brief Parses a selector list up to `{`, `)`, or `EOF`.
 *
 * @param tz Active tokenizer state.
 * @param inout_token Current lookahead token (updated on exit).
 * @param out_selectors Output linked list of parsed selectors.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
ui_error_t
ui_css_parser_parse_selectors(struct ui_css_tokenizer *tz,
                              struct ui_css_token *inout_token,
                              struct ui_css_selector **out_selectors);

/**
 * @brief Peeks ahead inside a style rule block to decide whether the next item
 * is a nested rule rather than a property declaration.
 *
 * @param tz Current tokenizer state (inspected by copy).
 * @param first_token Current lookahead token.
 * @param out_is_nested Output flag set to 1 if nested rule, 0 otherwise.
 */
void is_css_parser_nested_rule(const struct ui_css_tokenizer *tz,
                               struct ui_css_token first_token,
                               int *out_is_nested);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_CSS_PARSER_INTERNAL_H */
