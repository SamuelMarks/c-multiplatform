/**
 * @file cupertino_form.c
 * @brief Implementation of Cupertino Form Section, Form Row, and Text Form
 * Field Row conforming to Apple Human Interface Guidelines (HIG).
 */

/* clang-format off */
#include "cupertino/cupertino_form.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock flag to force card base destroy failure. */
int g_cupertino_form_mock_card_destroy_fail = 0;
/** @brief Mock flag to force card base set_title failure. */
int g_cupertino_form_mock_card_set_title_fail = 0;
/** @brief Mock flag to force card base set_subtitle failure. */
int g_cupertino_form_mock_card_set_subtitle_fail = 0;
/** @brief Mock flag to force form field base destroy failure. */
int g_cupertino_form_mock_field_destroy_fail = 0;
/** @brief Mock flag to force form field base set_label failure. */
int g_cupertino_form_mock_field_set_label_fail = 0;
/** @brief Mock flag to force form field base set_hint failure. */
int g_cupertino_form_mock_field_set_hint_fail = 0;
/** @brief Mock flag to force form field base set_error failure. */
int g_cupertino_form_mock_field_set_error_fail = 0;
/** @brief Mock flag to force form field base bind_form_control failure. */
int g_cupertino_form_mock_field_bind_control_fail = 0;
/** @brief Mock flag to force form field base set_has_value failure. */
int g_cupertino_form_mock_field_set_has_value_fail = 0;
/** @brief Mock flag to force input base get_component failure. */
int g_cupertino_form_mock_input_get_comp_fail = 0;
/** @brief Mock flag to force form row set_child failure. */
int g_cupertino_form_mock_row_set_child_fail = 0;
/** @brief Mock flag to force input base set_text failure. */
int g_cupertino_form_mock_input_set_text_fail = 0;
/** @brief Mock flag to force input base set_placeholder failure. */
int g_cupertino_form_mock_input_set_placeholder_fail = 0;
/** @brief Mock flag to force input base destroy failure. */
int g_cupertino_form_mock_input_destroy_fail = 0;
/** @brief Mock flag to force form row destroy failure. */
int g_cupertino_form_mock_row_destroy_fail = 0;

/**
 * @brief Mock wrapper for ui_card_base_destroy.
 * @param card Card base pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_card_base_destroy(struct ui_card_base *card) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_cupertino_form_mock_card_destroy_fail) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_card_base_destroy)(card));
}
#undef ui_card_base_destroy
/** @cond */
#define ui_card_base_destroy mock_card_base_destroy
/** @endcond */
/**
 * @brief Mock wrapper for ui_card_base_set_title.
 * @param card Card base pointer.
 * @param title Title text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_card_base_set_title(struct ui_card_base *card,
                                           const char *title) {
  if (g_cupertino_form_mock_card_set_title_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_card_base_set_title)(card, title);
}
#undef ui_card_base_set_title
/** @cond */
#define ui_card_base_set_title mock_card_base_set_title
/** @endcond */
/**
 * @brief Mock wrapper for ui_card_base_set_subtitle.
 * @param card Card base pointer.
 * @param subtitle Subtitle text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_card_base_set_subtitle(struct ui_card_base *card,
                                              const char *subtitle) {
  if (g_cupertino_form_mock_card_set_subtitle_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_card_base_set_subtitle)(card, subtitle);
}
#undef ui_card_base_set_subtitle
/** @cond */
#define ui_card_base_set_subtitle mock_card_base_set_subtitle
/** @endcond */
/**
 * @brief Mock wrapper for ui_form_field_base_destroy.
 * @param f Form field base pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_form_field_base_destroy(struct ui_form_field_base *f) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_cupertino_form_mock_field_destroy_fail) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_form_field_base_destroy)(f));
}
#undef ui_form_field_base_destroy
/** @cond */
#define ui_form_field_base_destroy mock_form_field_base_destroy
/** @endcond */
/**
 * @brief Mock wrapper for ui_form_field_base_set_label.
 * @param f Form field base pointer.
 * @param label Label text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_form_field_base_set_label(struct ui_form_field_base *f,
                                                 const char *label) {
  if (g_cupertino_form_mock_field_set_label_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_form_field_base_set_label)(f, label);
}
#undef ui_form_field_base_set_label
/** @cond */
#define ui_form_field_base_set_label mock_form_field_base_set_label
/** @endcond */
/**
 * @brief Mock wrapper for ui_form_field_base_set_hint.
 * @param f Form field base pointer.
 * @param hint Hint text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_form_field_base_set_hint(struct ui_form_field_base *f,
                                                const char *hint) {
  if (g_cupertino_form_mock_field_set_hint_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_form_field_base_set_hint)(f, hint);
}
#undef ui_form_field_base_set_hint
/** @cond */
#define ui_form_field_base_set_hint mock_form_field_base_set_hint
/** @endcond */
/**
 * @brief Mock wrapper for ui_form_field_base_set_error.
 * @param f Form field base pointer.
 * @param error Error text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_form_field_base_set_error(struct ui_form_field_base *f,
                                                 const char *error) {
  if (g_cupertino_form_mock_field_set_error_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_form_field_base_set_error)(f, error);
}
#undef ui_form_field_base_set_error
/** @cond */
#define ui_form_field_base_set_error mock_form_field_base_set_error
/** @endcond */
/**
 * @brief Mock wrapper for ui_form_field_base_bind_form_control.
 * @param f Form field base pointer.
 * @param fc Form control pointer.
 * @param r Reactor pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_form_field_base_bind_form_control(struct ui_form_field_base *f,
                                       struct ui_form_control *fc,
                                       struct ui_reactor *r) {
  if (g_cupertino_form_mock_field_bind_control_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_form_field_base_bind_form_control)(f, fc, r);
}
#undef ui_form_field_base_bind_form_control
/** @cond */
#define ui_form_field_base_bind_form_control                                   \
  mock_form_field_base_bind_form_control
/** @endcond */
/**
 * @brief Mock wrapper for ui_form_field_base_set_has_value.
 * @param f Form field base pointer.
 * @param has_value Boolean flag.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_form_field_base_set_has_value(struct ui_form_field_base *f,
                                   int has_value) {
  if (g_cupertino_form_mock_field_set_has_value_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_form_field_base_set_has_value)(f, has_value);
}
#undef ui_form_field_base_set_has_value
/** @cond */
#define ui_form_field_base_set_has_value mock_form_field_base_set_has_value
/** @endcond */
/**
 * @brief Mock wrapper for ui_input_base_get_component.
 * @param i Input base pointer.
 * @param out_comp Output component pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_input_base_get_component(struct ui_input_base *i,
                              struct ui_component **out_comp) {
  if (g_cupertino_form_mock_input_get_comp_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_input_base_get_component)(i, out_comp);
}
#undef ui_input_base_get_component
/** @cond */
#define ui_input_base_get_component mock_input_base_get_component
/** @endcond */
/**
 * @brief Mock wrapper for ui_input_base_set_text.
 * @param i Input base pointer.
 * @param text Input text.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_input_base_set_text(struct ui_input_base *i,
                                           const char *text) {
  if (g_cupertino_form_mock_input_set_text_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_input_base_set_text)(i, text);
}
#undef ui_input_base_set_text
/** @cond */
#define ui_input_base_set_text mock_input_base_set_text
/** @endcond */
/**
 * @brief Mock wrapper for ui_input_base_set_placeholder.
 * @param i Input base pointer.
 * @param placeholder Placeholder string.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_input_base_set_placeholder(struct ui_input_base *i,
                                                  const char *placeholder) {
  if (g_cupertino_form_mock_input_set_placeholder_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_input_base_set_placeholder)(i, placeholder);
}
#undef ui_input_base_set_placeholder
/** @cond */
#define ui_input_base_set_placeholder mock_input_base_set_placeholder
/** @endcond */
/**
 * @brief Mock wrapper for ui_input_base_destroy.
 * @param i Input base pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_input_base_destroy(struct ui_input_base *i) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_cupertino_form_mock_input_destroy_fail) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_input_base_destroy)(i));
}
#undef ui_input_base_destroy
/** @cond */
#define ui_input_base_destroy mock_input_base_destroy
/** @endcond */
/** @brief Mock flag to force input base create failure. */
int g_cupertino_form_mock_input_create_fail = 0;
/**
 * @brief Mock wrapper for ui_input_base_create.
 * @param out_input Output input base pointer.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t mock_input_base_create(struct ui_input_base **out_input) {
  if (g_cupertino_form_mock_input_create_fail) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  return (ui_input_base_create)(out_input);
}
#undef ui_input_base_create
/** @cond */
#define ui_input_base_create mock_input_base_create
/** @endcond */
/** @brief Mock flag to force form field base set_control failure. */
int g_cupertino_form_mock_field_set_control_fail = 0;
/**
 * @brief Mock wrapper for ui_form_field_base_set_control.
 * @param f Form field base pointer.
 * @param control Child component.
 * @return UI_ERROR_NONE on success, or mocked error code.
 */
static ui_error_t
mock_form_field_base_set_control(struct ui_form_field_base *f,
                                 struct ui_component *control) {
  if (g_cupertino_form_mock_field_set_control_fail) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_form_field_base_set_control)(f, control);
}
#undef ui_form_field_base_set_control
/** @cond */
#define ui_form_field_base_set_control mock_form_field_base_set_control
/** @endcond */

#endif /* UI_TEST_MOCK_ALLOC */

/**
 * @brief Helper restoring previous input text on failure.
 * @param input Input base pointer.
 * @param text Previous text value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t rollback_input_text_destroy(struct ui_input_base *input,
                                              const char *text) {
  return ui_input_base_set_text(input, text);
}

/**
 * @brief write_copied_string function.
 * @param dst Parameter `dst`.
 * @param sz Parameter `sz`.
 * @param src Parameter `src`.
 */
static void write_copied_string(char *dst, size_t sz, const char *src) {
#if defined(_MSC_VER)
  strcpy_s(dst, sz, src);
#else
  strncpy(dst, src, sz - 1);
  dst[sz - 1] = '\0';
#endif
}

/* --- CVA Helper Callbacks for Cupertino Text Form Field Row --- */

/**
 * @brief cupertino_text_form_field_cva_write_value function.
 * @param component Parameter `component`.
 * @param value Parameter `value`.
 * @return Result of `cupertino_text_form_field_cva_write_value` (`ui_error_t`).
 */
static ui_error_t
cupertino_text_form_field_cva_write_value(void *component,
                                          union ui_signal_payload value) {
  struct cupertino_text_form_field_row *field_row;
  const char *str;

  if (!component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  field_row = (struct cupertino_text_form_field_row *)component;
  str = (const char *)value.ptr_val;
  return cupertino_text_form_field_row_set_text(field_row, str ? str : "");
}

/**
 * @brief cupertino_text_form_field_cva_set_disabled_state function.
 * @param component Parameter `component`.
 * @param is_disabled Parameter `is_disabled`.
 * @return Result of `cupertino_text_form_field_cva_set_disabled_state`
 * (`ui_error_t`).
 */
static ui_error_t
cupertino_text_form_field_cva_set_disabled_state(void *component,
                                                 ui_bool_t is_disabled) {
  struct cupertino_text_form_field_row *field_row;

  if (!component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  field_row = (struct cupertino_text_form_field_row *)component;
  if (!field_row->row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return cupertino_form_row_set_disabled(field_row->row, is_disabled ? 1 : 0);
}

/* --- Cupertino Form Section Implementation --- */

/** @brief cupertino_form_section_create function. */
ui_error_t
cupertino_form_section_create(struct ui_engine *engine,
                              enum cupertino_form_section_style style,
                              struct cupertino_form_section **out_section) {
  struct cupertino_form_section *section;
  ui_error_t rc;

  if (!engine || !out_section ||
      (unsigned)style >= (unsigned)CUPERTINO_FORM_SECTION_STYLE_COUNT) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  section = (struct cupertino_form_section *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct cupertino_form_section));
  if (!section) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(section, 0, sizeof(struct cupertino_form_section));
  section->style = style;
  section->corner_radius =
      (style == CUPERTINO_FORM_SECTION_INSET_GROUPED) ? 10.0f : 0.0f;
  section->margin =
      (style == CUPERTINO_FORM_SECTION_INSET_GROUPED) ? 16.0f : 0.0f;
  section->background_color =
      UI_COLOR_ARGB(255, 0xFF, 0xFF, 0xFF); /* SystemBackground */
  section->header_color =
      UI_COLOR_ARGB(153, 0x3C, 0x3C, 0x43); /* SecondaryLabel */
  section->footer_color =
      UI_COLOR_ARGB(153, 0x3C, 0x3C, 0x43); /* SecondaryLabel */

  rc = ui_card_base_create(&section->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(section);
    return rc;
  }

  *out_section = section;
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_section_destroy function. */
ui_error_t
cupertino_form_section_destroy(struct cupertino_form_section *section) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!section) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (section->base) {
    rc = ui_error_coalesce_destroy(rc, ui_card_base_destroy(section->base));
    section->base = NULL;
  }

  C_MULTIPLATFORM_FREE(section);
  return rc;
}

/** @brief cupertino_form_section_set_header function. */
ui_error_t
cupertino_form_section_set_header(struct cupertino_form_section *section,
                                  const char *header) {
  char tmp_header[128];
  ui_error_t rc;

  if (!section) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (header) {
    write_copied_string(tmp_header, sizeof(tmp_header), header);
  } else {
    tmp_header[0] = '\0';
  }

  if (section->base) {
    rc = ui_card_base_set_title(section->base, tmp_header);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(section->header_text, tmp_header, sizeof(section->header_text));
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_section_set_footer function. */
ui_error_t
cupertino_form_section_set_footer(struct cupertino_form_section *section,
                                  const char *footer) {
  char tmp_footer[256];
  ui_error_t rc;

  if (!section) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (footer) {
    write_copied_string(tmp_footer, sizeof(tmp_footer), footer);
  } else {
    tmp_footer[0] = '\0';
  }

  if (section->base) {
    rc = ui_card_base_set_subtitle(section->base, tmp_footer);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(section->footer_text, tmp_footer, sizeof(section->footer_text));
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_section_set_content function. */
ui_error_t
cupertino_form_section_set_content(struct cupertino_form_section *section,
                                   struct ui_component *content) {
  if (!section) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_card_base_set_content(section->base, content);
}

/** @brief cupertino_form_section_get_base function. */
ui_error_t
cupertino_form_section_get_base(struct cupertino_form_section *section,
                                struct ui_card_base **out_base) {
  if (!section || !out_base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_base = section->base;
  return UI_ERROR_NONE;
}

/* --- Cupertino Form Row Implementation --- */

/** @brief cupertino_form_row_create function. */
ui_error_t cupertino_form_row_create(struct ui_engine *engine,
                                     struct cupertino_form_row **out_row) {
  struct cupertino_form_row *row;
  ui_error_t rc;

  if (!engine || !out_row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  row = (struct cupertino_form_row *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct cupertino_form_row));
  if (!row) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(row, 0, sizeof(struct cupertino_form_row));
  row->prefix_color = UI_COLOR_ARGB(255, 0x00, 0x00, 0x00); /* Label */
  row->helper_color = UI_COLOR_ARGB(153, 0x3C, 0x3C, 0x43); /* SecondaryLabel */
  row->error_color = UI_COLOR_ARGB(255, 0xFF, 0x3B, 0x30);  /* SystemRed */
  row->is_disabled = 0;

  rc = ui_form_field_base_create(&row->field);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(row);
    return rc;
  }

  *out_row = row;
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_row_destroy function. */
ui_error_t cupertino_form_row_destroy(struct cupertino_form_row *row) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (row->field) {
    rc = ui_error_coalesce_destroy(rc, ui_form_field_base_destroy(row->field));
    row->field = NULL;
  }

  C_MULTIPLATFORM_FREE(row);
  return rc;
}

/** @brief cupertino_form_row_set_prefix_label function. */
ui_error_t cupertino_form_row_set_prefix_label(struct cupertino_form_row *row,
                                               const char *label) {
  char tmp_label[128];
  ui_error_t rc;

  if (!row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (label) {
    write_copied_string(tmp_label, sizeof(tmp_label), label);
  } else {
    tmp_label[0] = '\0';
  }

  if (row->field) {
    rc = ui_form_field_base_set_label(row->field, tmp_label);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(row->prefix_label, tmp_label, sizeof(row->prefix_label));
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_row_set_helper_text function. */
ui_error_t cupertino_form_row_set_helper_text(struct cupertino_form_row *row,
                                              const char *helper) {
  char tmp_helper[128];
  ui_error_t rc;

  if (!row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (helper) {
    write_copied_string(tmp_helper, sizeof(tmp_helper), helper);
  } else {
    tmp_helper[0] = '\0';
  }

  if (row->field) {
    rc = ui_form_field_base_set_hint(row->field, tmp_helper);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(row->helper_text, tmp_helper, sizeof(row->helper_text));
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_row_set_error_text function. */
ui_error_t cupertino_form_row_set_error_text(struct cupertino_form_row *row,
                                             const char *error_text) {
  char tmp_error[128];
  ui_error_t rc;

  if (!row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (error_text) {
    write_copied_string(tmp_error, sizeof(tmp_error), error_text);
  } else {
    tmp_error[0] = '\0';
  }

  if (row->field) {
    rc =
        ui_form_field_base_set_error(row->field, error_text ? tmp_error : NULL);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(row->error_text, tmp_error, sizeof(row->error_text));
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_row_set_child function. */
ui_error_t cupertino_form_row_set_child(struct cupertino_form_row *row,
                                        struct ui_component *child) {
  if (!row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_form_field_base_set_control(row->field, child);
}

/** @brief cupertino_form_row_set_disabled function. */
ui_error_t cupertino_form_row_set_disabled(struct cupertino_form_row *row,
                                           int disabled) {
  if (!row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  row->is_disabled = disabled ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief cupertino_form_row_get_field function. */
ui_error_t cupertino_form_row_get_field(struct cupertino_form_row *row,
                                        struct ui_form_field_base **out_field) {
  if (!row || !out_field) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_field = row->field;
  return UI_ERROR_NONE;
}

/* --- Cupertino Text Form Field Row Implementation --- */

/** @brief cupertino_text_form_field_row_create function. */
ui_error_t cupertino_text_form_field_row_create(
    struct ui_engine *engine,
    struct cupertino_text_form_field_row **out_field_row,
    struct ui_control_value_accessor **out_cva) {
  struct cupertino_text_form_field_row *field_row = NULL;
  struct ui_component *input_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_field_row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  field_row = (struct cupertino_text_form_field_row *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct cupertino_text_form_field_row));
  if (!field_row) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(field_row, 0, sizeof(struct cupertino_text_form_field_row));

  rc = cupertino_form_row_create(engine, &field_row->row);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_input_base_create(&field_row->input);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_input_base_get_component(field_row->input, &input_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = cupertino_form_row_set_child(field_row->row, input_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  field_row->cva.component = field_row;
  field_row->cva.write_value = cupertino_text_form_field_cva_write_value;
  field_row->cva.set_disabled_state =
      cupertino_text_form_field_cva_set_disabled_state;

  if (out_cva) {
    *out_cva = &field_row->cva;
  }

  *out_field_row = field_row;
  field_row = NULL;

cleanup:
  if (field_row) {
    if (field_row->row) {
      rc = ui_error_coalesce_destroy(
          rc, cupertino_form_row_destroy(field_row->row));
    }
    if (field_row->input) {
      rc = ui_error_coalesce_destroy(rc,
                                     ui_input_base_destroy(field_row->input));
    }
    C_MULTIPLATFORM_FREE(field_row);
  }
  return rc;
}

/** @brief cupertino_text_form_field_row_destroy function. */
ui_error_t cupertino_text_form_field_row_destroy(
    struct cupertino_text_form_field_row *field_row) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!field_row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (field_row->row) {
    rc = ui_error_coalesce_destroy(rc,
                                   cupertino_form_row_destroy(field_row->row));
    field_row->row = NULL;
  }

  if (field_row->input) {
    rc = ui_error_coalesce_destroy(rc, ui_input_base_destroy(field_row->input));
    field_row->input = NULL;
  }

  C_MULTIPLATFORM_FREE(field_row);
  return rc;
}

/** @brief cupertino_text_form_field_row_set_text function. */
ui_error_t cupertino_text_form_field_row_set_text(
    struct cupertino_text_form_field_row *field_row, const char *text) {
  char tmp_text[256];
  int need_rollback_input = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!field_row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (text) {
    write_copied_string(tmp_text, sizeof(tmp_text), text);
  } else {
    tmp_text[0] = '\0';
  }

  if (field_row->input) {
    rc = ui_input_base_set_text(field_row->input, tmp_text);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    need_rollback_input = 1;
  }

  if (field_row->row && field_row->row->field) {
    rc = ui_form_field_base_set_has_value(field_row->row->field,
                                          (tmp_text[0] != '\0') ? 1 : 0);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  need_rollback_input = 0;
  memcpy(field_row->text_value, tmp_text, sizeof(field_row->text_value));

cleanup:
  if (need_rollback_input) {
    rc = ui_error_coalesce_destroy(
        rc,
        rollback_input_text_destroy(field_row->input, field_row->text_value));
  }
  return rc;
}

/** @brief cupertino_text_form_field_row_get_text function. */
ui_error_t cupertino_text_form_field_row_get_text(
    const struct cupertino_text_form_field_row *field_row,
    const char **out_text) {
  if (!field_row || !out_text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_text = field_row->text_value;
  return UI_ERROR_NONE;
}

/** @brief cupertino_text_form_field_row_set_placeholder function. */
ui_error_t cupertino_text_form_field_row_set_placeholder(
    struct cupertino_text_form_field_row *field_row, const char *placeholder) {
  char tmp_placeholder[128];
  ui_error_t rc;

  if (!field_row) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (placeholder) {
    write_copied_string(tmp_placeholder, sizeof(tmp_placeholder), placeholder);
  } else {
    tmp_placeholder[0] = '\0';
  }

  if (field_row->input) {
    rc = ui_input_base_set_placeholder(field_row->input, tmp_placeholder);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  memcpy(field_row->placeholder, tmp_placeholder,
         sizeof(field_row->placeholder));
  return UI_ERROR_NONE;
}

/** @brief cupertino_text_form_field_row_bind_form_control function. */
ui_error_t cupertino_text_form_field_row_bind_form_control(
    struct cupertino_text_form_field_row *field_row,
    struct ui_form_control *form_control, struct ui_reactor *reactor) {
  ui_error_t rc;

  if (!field_row || !form_control || !reactor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (field_row->row && field_row->row->field) {
    rc = ui_form_field_base_bind_form_control(field_row->row->field,
                                              form_control, reactor);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  field_row->form_control = form_control;
  field_row->reactor = reactor;
  return UI_ERROR_NONE;
}
