/**
 * @file ui_css_values_length_calc.c
 * @brief CSS scalar lengths, units, env(), and math expression AST parsing.
 */
/* clang-format off */
#include "ui_css_values_internal.h"
/* clang-format on */

/**
 * @brief Matches a CSS unit identifier at `str`.
 *
 * @param str Input unit suffix string.
 * @param out_len Output matched character count.
 * @param out_unit Output matched unit enum.
 */
static void parse_css_unit(const char *str, size_t *out_len,
                           enum ui_css_unit *out_unit) {
  size_t i;
  size_t j;
  /** @brief Represents a CSS unit mapping */
  static const struct {
    const char *name;      /**< Unit string name */
    enum ui_css_unit unit; /**< Corresponding unit enum */
  } units[] = {{"px", UI_CSS_UNIT_PX},       {"%", UI_CSS_UNIT_PERCENT},
               {"cqmin", UI_CSS_UNIT_CQMIN}, {"cqmax", UI_CSS_UNIT_CQMAX},
               {"cqw", UI_CSS_UNIT_CQW},     {"cqh", UI_CSS_UNIT_CQH},
               {"cqi", UI_CSS_UNIT_CQI},     {"cqb", UI_CSS_UNIT_CQB},
               {"vw", UI_CSS_UNIT_VW},       {"vh", UI_CSS_UNIT_VH},
               {"vmin", UI_CSS_UNIT_VMIN},   {"vmax", UI_CSS_UNIT_VMAX},
               {"vi", UI_CSS_UNIT_VI},       {"vb", UI_CSS_UNIT_VB},
               {"em", UI_CSS_UNIT_EM},       {"rem", UI_CSS_UNIT_REM},
               {"ms", UI_CSS_UNIT_MS},       {"s", UI_CSS_UNIT_S},
               {"deg", UI_CSS_UNIT_DEG},     {"rad", UI_CSS_UNIT_RAD},
               {"cm", UI_CSS_UNIT_CM},       {"mm", UI_CSS_UNIT_MM},
               {"in", UI_CSS_UNIT_IN},       {"pt", UI_CSS_UNIT_PT},
               {"pc", UI_CSS_UNIT_PC},       {"ex", UI_CSS_UNIT_EX},
               {"ch", UI_CSS_UNIT_CH},       {"q", UI_CSS_UNIT_Q},
               {"grad", UI_CSS_UNIT_GRAD},   {"turn", UI_CSS_UNIT_TURN},
               {"hz", UI_CSS_UNIT_HZ},       {"khz", UI_CSS_UNIT_KHZ},
               {"db", UI_CSS_UNIT_DB},       {"st", UI_CSS_UNIT_ST}};

  *out_len = 0;
  *out_unit = UI_CSS_UNIT_NONE;

  for (i = 0; i < sizeof(units) / sizeof(units[0]); ++i) {
    int match = 1;
    for (j = 0; units[i].name[j] != '\0'; ++j) {
      if (tolower((unsigned char)str[j]) != units[i].name[j]) {
        match = 0;
        break;
      }
    }
    if (match && !isalpha((unsigned char)str[j])) {
      *out_len = j;
      *out_unit = units[i].unit;
      return;
    }
  }
}

/** @brief Parses a single numeric CSS value and unit, advancing `*p_str`. */
ui_error_t ui_css_values_parse_internal(const char **p_str,
                                        struct ui_css_value *out_value) {
  const char *str = *p_str;
  char *endptr;
  double val;
  size_t ulen = 0;

  while (isspace((unsigned char)*str)) {
    str++;
  }

  if (*str == '\0') {
    return UI_ERROR_PARSE_FAILED;
  }

  val = strtod(str, &endptr);

  if (endptr == str) {
    return UI_ERROR_PARSE_FAILED;
  }

  out_value->value = (float)val;
  str = endptr;

  parse_css_unit(str, &ulen, &out_value->unit);

  if (out_value->unit == UI_CSS_UNIT_NONE) {
    if (isalpha((unsigned char)*str)) {
      out_value->unit = UI_CSS_UNIT_UNKNOWN;
      return UI_ERROR_PARSE_FAILED;
    } else {
      out_value->unit = UI_CSS_UNIT_NONE;
      *p_str = str;
      return UI_ERROR_NONE;
    }
  }
  str += ulen;
  *p_str = str;
  return UI_ERROR_NONE;
}

/** @brief Parses a string into a simple numeric CSS value and unit. */
ui_error_t ui_css_parse_value(const char *str, struct ui_css_value *out_value) {
  ui_error_t rc;

  if (!str || !out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_css_values_parse_internal(&str, out_value);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  while (isspace((unsigned char)*str)) {
    str++;
  }

  if (*str != '\0') {
    return UI_ERROR_PARSE_FAILED;
  }

  return UI_ERROR_NONE;
}

static ui_error_t parse_expression(const char **p_str,
                                   struct ui_css_value_ext **out_expr);

/** @brief Advances a string pointer past leading whitespace characters. */
void ui_css_values_trim_whitespace(const char **p_str) {
  while (isspace((unsigned char)**p_str)) {
    (*p_str)++;
  }
}

/**
 * @brief Matches and consumes a literal keyword prefix at `*p_str`.
 *
 * @param p_str Pointer to string cursor.
 * @param kw Keyword prefix to match.
 * @return 1 if matched and consumed, 0 otherwise.
 */
static int is_matching_keyword(const char **p_str, const char *kw) {
  size_t len = strlen(kw);
  if (strncmp(*p_str, kw, len) == 0) {
    *p_str += len;
    return 1;
  }
  return 0;
}

/**
 * @brief Allocates and initializes a CSS math expression AST node.
 *
 * @param op Math operator or function enum.
 * @param out_node Output pointer receiving the allocated node.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
static ui_error_t create_math_node(enum ui_css_math_op op,
                                   struct ui_css_math_expr **out_node) {
  struct ui_css_math_expr *node =
      (struct ui_css_math_expr *)C_MULTIPLATFORM_MALLOC(
          sizeof(struct ui_css_math_expr));
  if (node) {
    node->op = op;
    node->left = NULL;
    node->right = NULL;
    node->ext = NULL;
    node->next = NULL;
    *out_node = node;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Wraps a math AST node in an extended CSS value object.
 *
 * @param math Math AST node.
 * @param out_ext Output extended CSS value pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
static ui_error_t create_value_ext_math(struct ui_css_math_expr *math,
                                        struct ui_css_value_ext **out_ext) {
  struct ui_css_value_ext *ext =
      (struct ui_css_value_ext *)C_MULTIPLATFORM_MALLOC(
          sizeof(struct ui_css_value_ext));
  if (ext) {
    ext->type = UI_CSS_VALUE_TYPE_MATH;
    ext->value.math = math;
    *out_ext = ext;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Wraps a scalar CSS value in an extended CSS value object.
 *
 * @param scalar Scalar value to copy.
 * @param out_ext Output extended CSS value pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
static ui_error_t create_value_ext_scalar(const struct ui_css_value *scalar,
                                          struct ui_css_value_ext **out_ext) {
  struct ui_css_value_ext *ext =
      (struct ui_css_value_ext *)C_MULTIPLATFORM_MALLOC(
          sizeof(struct ui_css_value_ext));
  if (ext) {
    ext->type = UI_CSS_VALUE_TYPE_SCALAR;
    ext->value.scalar = *scalar;
    *out_ext = ext;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Creates an `env()` extended CSS value node with an optional fallback.
 *
 * @param name Environment variable name.
 * @param fallback Optional fallback extended CSS value (ownership transferred).
 * @param out_ext Output extended CSS value pointer.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_OUT_OF_MEMORY`.
 */
static ui_error_t create_value_ext_env(const char *name,
                                       struct ui_css_value_ext *fallback,
                                       struct ui_css_value_ext **out_ext) {
  struct ui_css_env_ref *env_ref = NULL;
  struct ui_css_value_ext *ext = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  env_ref = (struct ui_css_env_ref *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_env_ref));
  if (!env_ref) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  UI_STRNCPY(env_ref->name, sizeof(env_ref->name), name,
             sizeof(env_ref->name) - 1);
  env_ref->name[sizeof(env_ref->name) - 1] = '\0';
  env_ref->fallback = fallback;

  ext = (struct ui_css_value_ext *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_css_value_ext));
  if (!ext) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  ext->type = UI_CSS_VALUE_TYPE_ENV;
  ext->value.env = env_ref;
  *out_ext = ext;
  return UI_ERROR_NONE;

cleanup:
  if (fallback) {
    rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(fallback));
  }
  if (env_ref) {
    C_MULTIPLATFORM_FREE(env_ref);
  }
  return rc;
}

/**
 * @brief Recursively destroys a CSS math expression AST node.
 *
 * @param math Math node to destroy.
 * @return `UI_ERROR_NONE` on success, or a coalesced error code.
 */
static ui_error_t math_node_destroy(struct ui_css_math_expr *math) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!math) {
    return UI_ERROR_NONE;
  }

  rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(math->left));
  if (math->right) {
    rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(math->right));
  }
  if (math->ext) {
    rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(math->ext));
  }

  while (math->next) {
    struct ui_css_math_expr *next = math->next;
    math->next = next->next;
    rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(next->left));
    if (next->right) {
      rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(next->right));
    }
    if (next->ext) {
      rc = ui_error_coalesce_destroy(rc, ui_css_value_ext_destroy(next->ext));
    }
    C_MULTIPLATFORM_FREE(next);
  }
  C_MULTIPLATFORM_FREE(math);
  return rc;
}

/** @brief Destroys an extended CSS value. */
ui_error_t ui_css_value_ext_destroy(struct ui_css_value_ext *val) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!val) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (val->type == UI_CSS_VALUE_TYPE_MATH) {
    rc = ui_error_coalesce_destroy(rc, math_node_destroy(val->value.math));
  } else if (val->type == UI_CSS_VALUE_TYPE_ENV && val->value.env) {
    if (val->value.env->fallback) {
      rc = ui_error_coalesce_destroy(
          rc, ui_css_value_ext_destroy(val->value.env->fallback));
    }
    C_MULTIPLATFORM_FREE(val->value.env);
  }
  C_MULTIPLATFORM_FREE(val);
  return rc;
}

/**
 * @brief Parses a CSS math primary, parenthesized group, `env()`, or scalar.
 *
 * @param p_str Pointer to string cursor.
 * @param out_expr Output extended CSS value pointer.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t parse_function(const char **p_str,
                                 struct ui_css_value_ext **out_expr) {
  ui_error_t rc = UI_ERROR_NONE;

  if (**p_str == '(') {
    (*p_str)++;
    rc = parse_expression(p_str, out_expr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ')') {
      ui_css_value_ext_destroy(*out_expr);
      *out_expr = NULL;
      return UI_ERROR_PARSE_FAILED;
    }
    (*p_str)++;
    return UI_ERROR_NONE;
  }

  if (is_matching_keyword(p_str, "calc(")) {
    rc = parse_expression(p_str, out_expr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ')') {
      ui_css_value_ext_destroy(*out_expr);
      *out_expr = NULL;
      return UI_ERROR_PARSE_FAILED;
    }
    (*p_str)++;
    return UI_ERROR_NONE;
  }

  if (is_matching_keyword(p_str, "min(")) {
    struct ui_css_math_expr *node = NULL;
    struct ui_css_math_expr *tail = NULL;
    rc = create_math_node(UI_CSS_MATH_OP_MIN, &node);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    tail = node;

    rc = parse_expression(p_str, &node->left);
    if (rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(node);
      return rc;
    }

    ui_css_values_trim_whitespace(p_str);
    while (**p_str == ',') {
      struct ui_css_math_expr *next_arg = NULL;
      (*p_str)++;

      rc = create_math_node(UI_CSS_MATH_OP_MIN, &next_arg);
      if (rc != UI_ERROR_NONE) {
        goto cleanup_min;
      }

      rc = parse_expression(p_str, &next_arg->left);
      if (rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(next_arg);
        goto cleanup_min;
      }

      tail->next = next_arg;
      tail = next_arg;
      ui_css_values_trim_whitespace(p_str);
    }

    if (**p_str != ')') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_min;
    }
    (*p_str)++;

    rc = create_value_ext_math(node, out_expr);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_min;
    }
    return UI_ERROR_NONE;

  cleanup_min:
    math_node_destroy(node);
    return rc;
  }

  if (is_matching_keyword(p_str, "max(")) {
    struct ui_css_math_expr *node = NULL;
    struct ui_css_math_expr *tail = NULL;
    rc = create_math_node(UI_CSS_MATH_OP_MAX, &node);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    tail = node;

    rc = parse_expression(p_str, &node->left);
    if (rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(node);
      return rc;
    }

    ui_css_values_trim_whitespace(p_str);
    while (**p_str == ',') {
      struct ui_css_math_expr *next_arg = NULL;
      (*p_str)++;

      rc = create_math_node(UI_CSS_MATH_OP_MAX, &next_arg);
      if (rc != UI_ERROR_NONE) {
        goto cleanup_max;
      }

      rc = parse_expression(p_str, &next_arg->left);
      if (rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(next_arg);
        goto cleanup_max;
      }

      tail->next = next_arg;
      tail = next_arg;
      ui_css_values_trim_whitespace(p_str);
    }

    if (**p_str != ')') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_max;
    }
    (*p_str)++;

    rc = create_value_ext_math(node, out_expr);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_max;
    }
    return UI_ERROR_NONE;

  cleanup_max:
    math_node_destroy(node);
    return rc;
  }

  if (is_matching_keyword(p_str, "clamp(")) {
    struct ui_css_math_expr *node = NULL;
    rc = create_math_node(UI_CSS_MATH_OP_CLAMP, &node);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    rc = parse_expression(p_str, &node->left);
    if (rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(node);
      return rc;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ',') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_clamp;
    }
    (*p_str)++;

    rc = parse_expression(p_str, &node->right);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_clamp;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ',') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_clamp;
    }
    (*p_str)++;

    rc = parse_expression(p_str, &node->ext);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_clamp;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ')') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_clamp;
    }
    (*p_str)++;

    rc = create_value_ext_math(node, out_expr);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_clamp;
    }
    return UI_ERROR_NONE;

  cleanup_clamp:
    math_node_destroy(node);
    return rc;
  }

  if (is_matching_keyword(p_str, "atan2(")) {
    struct ui_css_math_expr *node = NULL;
    rc = create_math_node(UI_CSS_MATH_OP_ATAN2, &node);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }

    rc = parse_expression(p_str, &node->left);
    if (rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(node);
      return rc;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ',') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_atan2;
    }
    (*p_str)++;

    rc = parse_expression(p_str, &node->right);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_atan2;
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ')') {
      rc = UI_ERROR_PARSE_FAILED;
      goto cleanup_atan2;
    }
    (*p_str)++;

    rc = create_value_ext_math(node, out_expr);
    if (rc != UI_ERROR_NONE) {
      goto cleanup_atan2;
    }
    return UI_ERROR_NONE;

  cleanup_atan2:
    math_node_destroy(node);
    return rc;
  }

  if (is_matching_keyword(p_str, "env(")) {
    char name[64];
    struct ui_css_value_ext *fallback = NULL;
    size_t n = 0;
    ui_css_values_trim_whitespace(p_str);

    while (**p_str && **p_str != ',' && **p_str != ')' &&
           !isspace((unsigned char)**p_str)) {
      if (n < sizeof(name) - 1) {
        name[n++] = **p_str;
      }
      (*p_str)++;
    }
    name[n] = '\0';

    ui_css_values_trim_whitespace(p_str);
    if (**p_str == ',') {
      (*p_str)++;
      ui_css_values_trim_whitespace(p_str);
      rc = parse_expression(p_str, &fallback);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }

    ui_css_values_trim_whitespace(p_str);
    if (**p_str != ')') {
      ui_css_value_ext_destroy(fallback);
      return UI_ERROR_PARSE_FAILED;
    }
    (*p_str)++;

    rc = create_value_ext_env(name, fallback, out_expr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return UI_ERROR_NONE;
  }

  {
    const char *keywords[] = {"sin(",  "cos(",  "tan(",
                              "asin(", "acos(", "atan("};
    enum ui_css_math_op ops[] = {UI_CSS_MATH_OP_SIN,  UI_CSS_MATH_OP_COS,
                                 UI_CSS_MATH_OP_TAN,  UI_CSS_MATH_OP_ASIN,
                                 UI_CSS_MATH_OP_ACOS, UI_CSS_MATH_OP_ATAN};
    size_t i;
    int matched = -1;

    for (i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
      if (is_matching_keyword(p_str, keywords[i])) {
        matched = (int)i;
        break;
      }
    }

    if (matched >= 0) {
      struct ui_css_math_expr *node = NULL;
      rc = create_math_node(ops[matched], &node);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }

      rc = parse_expression(p_str, &node->left);
      if (rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(node);
        return rc;
      }

      ui_css_values_trim_whitespace(p_str);
      if (**p_str != ')') {
        math_node_destroy(node);
        return UI_ERROR_PARSE_FAILED;
      }
      (*p_str)++;

      rc = create_value_ext_math(node, out_expr);
      if (rc != UI_ERROR_NONE) {
        math_node_destroy(node);
        return rc;
      }
      return UI_ERROR_NONE;
    }
  }

  {
    struct ui_css_value scalar;
    rc = ui_css_values_parse_internal(p_str, &scalar);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    {
      ui_error_t ext_rc = create_value_ext_scalar(&scalar, out_expr);
      if (ext_rc != UI_ERROR_NONE) {
        return ext_rc;
      }
      return UI_ERROR_NONE;
    }
  }
}

/**
 * @brief Parses multiplicative (`*`, `/`) CSS math terms.
 *
 * @param p_str Pointer to string cursor.
 * @param out_expr Output extended CSS value pointer.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t parse_term(const char **p_str,
                             struct ui_css_value_ext **out_expr) {
  struct ui_css_value_ext *left = NULL;
  ui_error_t rc = parse_function(p_str, &left);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (;;) {
    const char *saved = *p_str;
    ui_css_values_trim_whitespace(p_str);
    if (**p_str == '*' || **p_str == '/') {
      char op_char = **p_str;
      struct ui_css_value_ext *right = NULL;
      struct ui_css_math_expr *node;

      (*p_str)++;
      rc = parse_function(p_str, &right);
      if (rc != UI_ERROR_NONE) {
        ui_css_value_ext_destroy(left);
        return rc;
      }

      rc = create_math_node(
          op_char == '*' ? UI_CSS_MATH_OP_MUL : UI_CSS_MATH_OP_DIV, &node);
      if (rc != UI_ERROR_NONE) {
        ui_css_value_ext_destroy(left);
        ui_css_value_ext_destroy(right);
        return rc;
      }
      node->left = left;
      node->right = right;

      rc = create_value_ext_math(node, &left);
      if (rc != UI_ERROR_NONE) {
        math_node_destroy(node);
        return rc;
      }
    } else {
      *p_str = saved;
      break;
    }
  }

  *out_expr = left;
  return UI_ERROR_NONE;
}

/**
 * @brief Parses additive (`+`, `-`) CSS math expressions.
 *
 * @param p_str Pointer to string cursor.
 * @param out_expr Output extended CSS value pointer.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
static ui_error_t parse_expression(const char **p_str,
                                   struct ui_css_value_ext **out_expr) {
  struct ui_css_value_ext *left = NULL;
  ui_error_t rc = parse_term(p_str, &left);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  for (;;) {
    const char *saved = *p_str;
    int has_leading_space = isspace((unsigned char)**p_str);
    ui_css_values_trim_whitespace(p_str);

    if (**p_str == '+' || **p_str == '-') {
      char op_char = **p_str;
      struct ui_css_value_ext *right = NULL;
      struct ui_css_math_expr *node;

      if (!has_leading_space) {
        *p_str = saved;
        break;
      }

      (*p_str)++;

      if (!isspace((unsigned char)**p_str)) {
        *p_str = saved;
        break;
      }

      rc = parse_term(p_str, &right);
      if (rc != UI_ERROR_NONE) {
        ui_css_value_ext_destroy(left);
        return rc;
      }

      rc = create_math_node(
          op_char == '+' ? UI_CSS_MATH_OP_ADD : UI_CSS_MATH_OP_SUB, &node);
      if (rc != UI_ERROR_NONE) {
        ui_css_value_ext_destroy(left);
        ui_css_value_ext_destroy(right);
        return rc;
      }
      node->left = left;
      node->right = right;

      rc = create_value_ext_math(node, &left);
      if (rc != UI_ERROR_NONE) {
        math_node_destroy(node);
        return rc;
      }
    } else {
      *p_str = saved;
      break;
    }
  }

  *out_expr = left;
  return UI_ERROR_NONE;
}

/** @brief Parses an extended CSS value string, including math functions. */
ui_error_t ui_css_parse_value_ext(const char *str,
                                  struct ui_css_value_ext **out_value) {
  ui_error_t rc;

  if (!str || !out_value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_value = NULL;

  rc = parse_expression(&str, out_value);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  ui_css_values_trim_whitespace(&str);
  if (*str != '\0') {
    ui_css_value_ext_destroy(*out_value);
    *out_value = NULL;
    return UI_ERROR_PARSE_FAILED;
  }

  return UI_ERROR_NONE;
}
