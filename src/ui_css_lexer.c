/**
 * @file ui_css_lexer.c
 * @brief Strict C89 state-machine CSS tokenizer and token string duplication
 * helpers.
 */
/* clang-format off */
#include "ui_css_parser_internal.h"
/* clang-format on */

/**
 * @brief Advances the tokenizer cursor by one byte.
 *
 * @param tz Active tokenizer state.
 */
static void write_advance_pos(struct ui_css_tokenizer *tz) { tz->pos++; }

/**
 * @brief Peeks the byte at the current tokenizer cursor.
 *
 * @param tz Active tokenizer state.
 * @return Current character byte.
 */
static char get_peek_char(const struct ui_css_tokenizer *tz) {
  return tz->text[tz->pos];
}

/**
 * @brief Checks whether `c` is a valid CSS identifier start character.
 *
 * @param c Character to test.
 * @param out_is_start Output flag set to non-zero if valid start character.
 */
static void is_ident_start(char c, int *out_is_start) {
  *out_is_start = isalpha((unsigned char)c) || c == '_' || c == '-';
}

/**
 * @brief Checks whether `c` is a valid CSS identifier continuation character.
 *
 * @param c Character to test.
 * @param out_is_char Output flag set to non-zero if valid continuation
 * character.
 */
static void is_ident_char(char c, int *out_is_char) {
  *out_is_char = isalnum((unsigned char)c) || c == '_' || c == '-';
}

/**
 * @brief Skips leading ASCII whitespace and CSS block comments.
 *
 * @param tz Active tokenizer state.
 */
static void trim_ws_and_comments(struct ui_css_tokenizer *tz) {
  char c;
  while (tz->pos < tz->len) {
    c = get_peek_char(tz);
    if (isspace((unsigned char)c)) {
      write_advance_pos(tz);
    } else if (c == '/' && tz->pos + 1 < tz->len &&
               tz->text[tz->pos + 1] == '*') {
      write_advance_pos(tz);
      write_advance_pos(tz);
      while (tz->pos < tz->len) {
        c = get_peek_char(tz);
        if (c == '*' && tz->pos + 1 < tz->len && tz->text[tz->pos + 1] == '/') {
          write_advance_pos(tz);
          write_advance_pos(tz);
          break;
        }
        write_advance_pos(tz);
      }
    } else {
      break;
    }
  }
}

/** @brief Lexes the next token from `tz`, skipping whitespace and comments. */
void parse_css_lexer_next_tok(struct ui_css_tokenizer *tz,
                              struct ui_css_token *out_token) {
  struct ui_css_token t;
  char c;

  trim_ws_and_comments(tz);

  t.start = tz->text + tz->pos;
  t.length = 0;

  if (tz->pos >= tz->len) {
    t.type = TOKEN_EOF;
    *out_token = t;
    return;
  }

  c = get_peek_char(tz);

  switch (c) {
  case '{': {
    write_advance_pos(tz);
    t.type = TOKEN_LBRACE;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '}': {
    write_advance_pos(tz);
    t.type = TOKEN_RBRACE;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '[': {
    write_advance_pos(tz);
    t.type = TOKEN_LBRACKET;
    t.length = 1;
    *out_token = t;
    return;
  }
  case ']': {
    write_advance_pos(tz);
    t.type = TOKEN_RBRACKET;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '(': {
    write_advance_pos(tz);
    t.type = TOKEN_LPAREN;
    t.length = 1;
    *out_token = t;
    return;
  }
  case ')': {
    write_advance_pos(tz);
    t.type = TOKEN_RPAREN;
    t.length = 1;
    *out_token = t;
    return;
  }
  case ':': {
    write_advance_pos(tz);
    t.type = TOKEN_COLON;
    t.length = 1;
    *out_token = t;
    return;
  }
  case ';': {
    write_advance_pos(tz);
    t.type = TOKEN_SEMICOLON;
    t.length = 1;
    *out_token = t;
    return;
  }
  case ',': {
    write_advance_pos(tz);
    t.type = TOKEN_COMMA;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '.': {
    write_advance_pos(tz);
    t.type = TOKEN_DOT;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '#': {
    write_advance_pos(tz);
    t.type = TOKEN_HASH;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '*': {
    write_advance_pos(tz);
    c = get_peek_char(tz);
    if (c == '=') {
      write_advance_pos(tz);
      t.type = TOKEN_SUBSTRING_MATCH;
      t.length = 2;
    } else {
      t.type = TOKEN_ASTERISK;
      t.length = 1;
    }
    *out_token = t;
    return;
  }
  case '=': {
    write_advance_pos(tz);
    t.type = TOKEN_EQUALS;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '^': {
    write_advance_pos(tz);
    c = get_peek_char(tz);
    if (c == '=') {
      write_advance_pos(tz);
      t.type = TOKEN_PREFIX_MATCH;
      t.length = 2;
      *out_token = t;
      return;
    }
    t.type = TOKEN_ERROR;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '$': {
    write_advance_pos(tz);
    c = get_peek_char(tz);
    if (c == '=') {
      write_advance_pos(tz);
      t.type = TOKEN_SUFFIX_MATCH;
      t.length = 2;
      *out_token = t;
      return;
    }
    t.type = TOKEN_ERROR;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '|': {
    write_advance_pos(tz);
    c = get_peek_char(tz);
    if (c == '=') {
      write_advance_pos(tz);
      t.type = TOKEN_DASH_MATCH;
      t.length = 2;
      *out_token = t;
      return;
    }
    t.type = TOKEN_ERROR;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '~': {
    write_advance_pos(tz);
    c = get_peek_char(tz);
    if (c == '=') {
      write_advance_pos(tz);
      t.type = TOKEN_INCLUDE_MATCH;
      t.length = 2;
      *out_token = t;
      return;
    }
    t.type = TOKEN_ERROR;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '@': {
    int is_start = 0;
    write_advance_pos(tz);
    c = get_peek_char(tz);
    is_ident_start(c, &is_start);
    if (is_start) {
      while (tz->pos < tz->len) {
        int is_char = 0;
        c = get_peek_char(tz);
        is_ident_char(c, &is_char);
        if (!is_char) {
          break;
        }
        write_advance_pos(tz);
      }
      t.type = TOKEN_AT_KEYWORD;
      t.length = (size_t)((tz->text + tz->pos) - t.start);
      *out_token = t;
      return;
    }
    t.type = TOKEN_ERROR;
    t.length = 1;
    *out_token = t;
    return;
  }
  case '"':
  case '\'': {
    char quote = c;
    write_advance_pos(tz);
    while (tz->pos < tz->len) {
      c = get_peek_char(tz);
      if (c == quote) {
        break;
      }
      if (c == '\\') {
        write_advance_pos(tz);
      }
      write_advance_pos(tz);
    }
    if (tz->pos < tz->len) {
      write_advance_pos(tz);
    }
    t.type = TOKEN_STRING;
    t.length = (size_t)((tz->text + tz->pos) - t.start);
    *out_token = t;
    return;
  }
  default: {
    int is_start = 0;
    is_ident_start(c, &is_start);
    if (is_start) {
      while (tz->pos < tz->len) {
        int is_char = 0;
        c = get_peek_char(tz);
        is_ident_char(c, &is_char);
        if (!is_char) {
          break;
        }
        write_advance_pos(tz);
      }
      t.type = TOKEN_IDENT;
      t.length = (size_t)((tz->text + tz->pos) - t.start);
      *out_token = t;
      return;
    } else if (isdigit((unsigned char)c) || c == '+') {
      while (tz->pos < tz->len) {
        c = get_peek_char(tz);
        if (isspace((unsigned char)c) || c == ';' || c == '}' || c == '{') {
          break;
        }
        write_advance_pos(tz);
      }
      t.type = TOKEN_IDENT;
      t.length = (size_t)((tz->text + tz->pos) - t.start);
      *out_token = t;
      return;
    } else {
      write_advance_pos(tz);
      t.type = TOKEN_ERROR;
      t.length = 1;
      *out_token = t;
      return;
    }
  }
  }
}

/** @brief Allocates a NUL-terminated copy of a token's text span. */
ui_error_t ui_css_lexer_dup_token_str(const struct ui_css_token *t,
                                      char **out_str) {
  char *s = (char *)C_MULTIPLATFORM_MALLOC(t->length + 1);
  if (!s) {
    *out_str = NULL;
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memcpy(s, t->start, t->length);
  s[t->length] = '\0';
  *out_str = s;
  return UI_ERROR_NONE;
}

/** @brief Allocates a NUL-terminated copy of `[start, end)` trimmed right. */
ui_error_t ui_css_lexer_dup_range_trim(const char *start, const char *end,
                                       char **out_str) {
  const char *s = start;
  const char *e = end;
  size_t len;
  char *res;

  while (e > s && isspace((unsigned char)*(e - 1))) {
    e--;
  }

  len = (size_t)(e - s);
  res = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
  if (!res) {
    *out_str = NULL;
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memcpy(res, s, len);
  res[len] = '\0';
  *out_str = res;
  return UI_ERROR_NONE;
}
