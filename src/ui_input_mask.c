/**
 * @file ui_input_mask.c
 * @brief ui_input_mask.c implementation.
 */
/*
 * @file ui_input_mask.c
 * @brief Implementation of input masking logic.
 */
#ifdef _MSC_VER
#endif

/* clang-format off */
#include "ui_input_mask.h"

#include <stdlib.h>
#include "ui_internal_mem.h"
#include <string.h>
#include <ctype.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_input_mask_mock_fail = 0;

/**
 * @brief mock_input_mask_set_on_change.
 * @param input Parameter input.
 * @param on_change Parameter on_change.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t mock_input_mask_set_on_change(struct ui_input_base *input,
                                                ui_input_on_change_t on_change,
                                                void *user_data) {
  if (g_input_mask_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_input_mask_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_input_base_set_on_change)(input, on_change, user_data);
}
#undef ui_input_base_set_on_change
/** @cond */
#define ui_input_base_set_on_change mock_input_mask_set_on_change
/** @endcond */

/**
 * @brief mock_input_mask_get_text.
 * @param input Parameter input.
 * @param out_text Parameter out_text.
 * @return Return value.
 */
static ui_error_t mock_input_mask_get_text(const struct ui_input_base *input,
                                           const char **out_text) {
  if (g_input_mask_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_input_base_get_text)(input, out_text);
}
#undef ui_input_base_get_text
/** @cond */
#define ui_input_base_get_text mock_input_mask_get_text
/** @endcond */

/**
 * @brief mock_input_mask_set_text.
 * @param input Parameter input.
 * @param text Parameter text.
 * @return Return value.
 */
static ui_error_t mock_input_mask_set_text(struct ui_input_base *input,
                                           const char *text) {
  if (g_input_mask_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_input_base_set_text)(input, text);
}
#undef ui_input_base_set_text
/** @cond */
#define ui_input_base_set_text mock_input_mask_set_text
/** @endcond */
#endif

/** @def MAX_MASK_LEN
 * @brief Maximum mask length
 */

#define MAX_MASK_LEN 256

/**
 * @struct ui_input_mask
 * @struct ui_input_mask
 * @brief Internal state for an input mask processor.
 */
struct ui_input_mask {
  struct ui_input_base *input;        /**< input */
  char pattern[MAX_MASK_LEN];         /**< pattern */
  char raw_value[MAX_MASK_LEN];       /**< raw_value */
  char formatted_value[MAX_MASK_LEN]; /**< formatted_value */
  int is_processing;
  /**< is_processing */ /* guard against recursive updates */
};

/**
 * @brief Callback triggered when the bound input's text changes.
 * @param[in,out] input The bound input widget.
 * @param[in] text The new text value.
 * @param[in,out] user_data Pointer to the input mask context.
 * @return UI_ERROR_NONE on success.
 */
/**
 * @brief on_input_change.
 * @param input Parameter input.
 * @param text Parameter text.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
static ui_error_t on_input_change(struct ui_input_base *input, const char *text,
                                  void *user_data) {
  struct ui_input_mask *mask = (struct ui_input_mask *)user_data;
  if (!input) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (mask->is_processing) {
    return UI_ERROR_NONE;
  }
  return ui_input_mask_process_text(mask, text);
}

/**
 * @brief Creates a new input mask context.
 * @param[out] out_mask Pointer to store the created mask context.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_input_mask_create(struct ui_input_mask **out_mask) {
  struct ui_input_mask *mask;

  if (!out_mask) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  mask = (struct ui_input_mask *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_input_mask));
  if (!mask) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  mask->input = NULL;
  mask->pattern[0] = '\0';
  mask->raw_value[0] = '\0';
  mask->formatted_value[0] = '\0';
  mask->is_processing = 0;

  *out_mask = mask;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets or clears an input widget's on_change callback during teardown.
 * @param input Target input widget.
 * @param cb Callback function (or NULL to clear).
 * @param user_data User data pointer.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t input_mask_set_on_change_destroy(struct ui_input_base *input,
                                                   ui_input_on_change_t cb,
                                                   void *user_data) {
  return ui_input_base_set_on_change(input, cb, user_data);
}

/**
 * @brief Destroys an input mask context.
 * @param[in,out] mask The mask context to destroy.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_input_mask_destroy(struct ui_input_mask *mask) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!mask) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (mask->input) {
    rc = ui_error_coalesce_destroy(
        rc, input_mask_set_on_change_destroy(mask->input, NULL, NULL));
    mask->input = NULL;
  }
  C_MULTIPLATFORM_FREE(mask);
  return rc;
}

/**
 * @brief Binds an input mask to an input base widget.
 * @param[in,out] mask The mask context.
 * @param[in,out] input The input widget to bind to.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_input_mask_bind(struct ui_input_mask *mask,
                              struct ui_input_base *input) {
  struct ui_input_base *prev_input = NULL;
  const char *tmp_text = NULL;
  int callback_installed = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!mask || !input) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  prev_input = mask->input;
  mask->input = input;
  rc = ui_input_base_set_on_change(input, on_input_change, mask);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  callback_installed = 1;

  /* initial formatting */
  rc = ui_input_base_get_text(input, &tmp_text);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_input_mask_process_text(mask, tmp_text);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (prev_input && prev_input != input) {
    rc = ui_error_coalesce_destroy(
        rc, input_mask_set_on_change_destroy(prev_input, NULL, NULL));
  }
  return rc;

cleanup:
  if (callback_installed) {
    rc = ui_error_coalesce_destroy(
        rc, input_mask_set_on_change_destroy(input, NULL, NULL));
  }
  mask->input = prev_input;
  return rc;
}

/**
 * @brief Sets the formatting pattern for the input mask.
 * @param[in,out] mask The mask context.
 * @param[in] pattern The mask pattern string (e.g. "999-999-9999").
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_input_mask_set_pattern(struct ui_input_mask *mask,
                                     const char *pattern) {
  if (!mask || !pattern) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#if defined(_MSC_VER)
  strncpy_s(mask->pattern, MAX_MASK_LEN, pattern, _TRUNCATE);
#else
  strncpy(mask->pattern, pattern, MAX_MASK_LEN - 1);
  mask->pattern[MAX_MASK_LEN - 1] = '\0';
#endif

  if (mask->input) {
    ui_error_t rc = ui_input_mask_process_text(mask, mask->raw_value);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Gets the unformatted raw value entered by the user.
 * @param[in] mask The mask context.
 * @param[out] out_raw Pointer to store the raw value string.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_input_mask_get_raw_value(struct ui_input_mask *mask,
                                       const char **out_raw) {
  if (!mask || !out_raw) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_raw = mask->raw_value;
  return UI_ERROR_NONE;
}

/**
 * @brief Processes a new text string against the mask pattern.
 * @param[in,out] mask The mask context.
 * @param[in] text The input text string to process.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_input_mask_process_text(struct ui_input_mask *mask,
                                      const char *text) {
  size_t p_idx = 0;
  size_t t_idx = 0;
  size_t r_idx = 0;
  size_t f_idx = 0;

  if (!mask || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  mask->is_processing = 1;

  while (mask->pattern[p_idx] != '\0' && text[t_idx] != '\0' &&
         f_idx < MAX_MASK_LEN - 1) {

    char p_char = mask->pattern[p_idx];
    char t_char = text[t_idx];

    if (p_char == '9') {
      if (isdigit(t_char)) {
        mask->raw_value[r_idx++] = t_char;
        mask->formatted_value[f_idx++] = t_char;
        p_idx++;
        t_idx++;
      } else {
        t_idx++; /* skip invalid input char */
      }
    } else if (p_char == 'a' || p_char == 'A') {
      if (isalpha(t_char)) {
        mask->raw_value[r_idx++] = t_char;
        mask->formatted_value[f_idx++] = t_char;
        p_idx++;
        t_idx++;
      } else {
        t_idx++;
      }
    } else if (p_char == '*') {
      if (isalnum(t_char)) {
        mask->raw_value[r_idx++] = t_char;
        mask->formatted_value[f_idx++] = t_char;
        p_idx++;
        t_idx++;
      } else {
        t_idx++;
      }
    } else {
      /* literal match */
      mask->formatted_value[f_idx++] = p_char;
      if (t_char == p_char) {
        t_idx++; /* consume matching literal from input */
      }
      p_idx++;
    }
  }

  mask->raw_value[r_idx] = '\0';
  mask->formatted_value[f_idx] = '\0';

  if (mask->input) {
    ui_error_t rc;
    rc = ui_input_base_set_text(mask->input, mask->formatted_value);
    if (rc != UI_ERROR_NONE) {
      mask->is_processing = 0;
      return rc;
    }
  }

  mask->is_processing = 0;
  return UI_ERROR_NONE;
}
