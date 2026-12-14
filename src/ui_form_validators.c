/**
 * @file ui_form_validators.c
 * @brief Standard, pattern, email, numeric range, and `c-orm` column form
 * validators backed by `c-frontend-core` (`cfc/form_validators.h`).
 */

/* clang-format off */
#include "ui_form_validators.h"
#include "ui_form_control.h"
#include "ui_form_node_internal.h"
#include "ui_signal_internal.h"
#include <string.h>
/* clang-format on */

/**
 * @brief Invokes a `cfc_validator_fn` and translates its `cfc_bool_e` result
 * and `cfc_error_e` status into UI types.
 *
 * @param fn Target `cfc_validator_fn`.
 * @param cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param cfc_val Candidate `cfc_signal_payload_u` payload.
 * @param user_data Optional validator userdata.
 * @param out_is_valid Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_invoke_cfc_validator(cfc_validator_fn fn,
                                          cfc_form_control_t *cfc_ctrl,
                                          cfc_signal_payload_u cfc_val,
                                          void *user_data,
                                          ui_bool_t *out_is_valid) {
  cfc_bool_e cfc_ok = CFC_FALSE;
  cfc_error_e cfc_rc;

  /** @cond */
#define UI_VAL_CALL_CFC(f, c, v, u, o) (f)((c), (v), (u), (o), NULL)
  /** @endcond */
  cfc_rc = UI_VAL_CALL_CFC(fn, cfc_ctrl, cfc_val, user_data, &cfc_ok);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_is_valid = (cfc_ok == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Evaluates a `cfc_validator_fn` against a temporary
 * `cfc_form_control_t` routed through `g_ui_cfc_allocator` when `control ==
 * NULL` or when evaluating a raw `UI_SIGNAL_TYPE_POINTER` string payload.
 *
 * @param fn Target `cfc_validator_fn`.
 * @param cfc_type Temporary control signal type.
 * @param init_p Initial control payload.
 * @param eval_p Candidate payload to validate.
 * @param user_data Optional validator userdata.
 * @param out_is_valid Non-NULL output receiving `UI_TRUE` or `UI_FALSE`.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_eval_temp_cfc_validator(cfc_validator_fn fn,
                                             cfc_signal_type_e cfc_type,
                                             cfc_signal_payload_u init_p,
                                             cfc_signal_payload_u eval_p,
                                             void *user_data,
                                             ui_bool_t *out_is_valid) {
  cfc_form_control_t *tmp_ctrl = NULL;
  cfc_form_control_config_t cfg;
  cfc_error_e cfc_rc;
  ui_error_t rc;

  memset(&cfg, 0, sizeof(cfg));
  cfg.allocator = &g_ui_cfc_allocator;
  cfc_rc = cfc_form_control_create(init_p, cfc_type, &cfg, &tmp_ctrl);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  rc = ui_invoke_cfc_validator(fn, tmp_ctrl, eval_p, user_data, out_is_valid);
  if (rc != UI_ERROR_NONE) {
    return ui_error_coalesce_cfc(rc, cfc_form_control_destroy(&tmp_ctrl));
  }
  return ui_error_map_cfc(cfc_form_control_destroy(&tmp_ctrl));
}

/**
 * @brief Unwraps a live `ui_form_control_t *` into its underlying
 * `cfc_form_control_t *` and `cfc_signal_type_e`.
 *
 * @param control Non-NULL UI form control.
 * @param out_cfc Non-NULL output receiving `cfc_form_control_t *`.
 * @param out_vtype Non-NULL output receiving `cfc_signal_type_e`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t ui_validator_unwrap_ctrl(struct ui_form_control *control,
                                           cfc_form_control_t **out_cfc,
                                           cfc_signal_type_e *out_vtype) {
  cfc_form_control_t *cfc_ctrl = NULL;
  ui_error_t rc;

  rc = ui_form_control_get_cfc(control, &cfc_ctrl);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_cfc = cfc_ctrl;
  return ui_error_map_cfc(cfc_form_control_get_value_type(cfc_ctrl, out_vtype));
}

ui_error_t ui_validator_required(struct ui_form_control *control,
                                 union ui_signal_payload value, void *user_data,
                                 ui_bool_t *out_is_valid) {
  cfc_form_control_t *cfc_ctrl = NULL;
  cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_POINTER;
  ui_error_t rc;

  if (!out_is_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (control != NULL) {
    rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (vtype == CFC_SIGNAL_TYPE_STRING) {
      cfc_signal_payload_u cfc_val;
      memset(&cfc_val, 0, sizeof(cfc_val));
      cfc_val.str_val = (char *)value.ptr_val;
      return ui_invoke_cfc_validator(cfc_validator_required, cfc_ctrl, cfc_val,
                                     user_data, out_is_valid);
    }
    if (vtype == CFC_SIGNAL_TYPE_BOOL) {
      cfc_signal_payload_u cfc_val;
      memset(&cfc_val, 0, sizeof(cfc_val));
      cfc_val.bool_val = (value.bool_val != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
      return ui_invoke_cfc_validator(cfc_validator_required, cfc_ctrl, cfc_val,
                                     user_data, out_is_valid);
    }
  }

  if (value.ptr_val != NULL) {
    const char *str = (const char *)value.ptr_val;
    *out_is_valid = (str[0] != '\0') ? UI_TRUE : UI_FALSE;
  } else {
    *out_is_valid = UI_FALSE;
  }
  return UI_ERROR_NONE;
}

ui_error_t ui_validators_required(ui_validator_fn *out_fn) {
  if (!out_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_fn = ui_validator_required;
  return UI_ERROR_NONE;
}

ui_error_t ui_validator_pattern(struct ui_form_control *control,
                                union ui_signal_payload value, void *user_data,
                                ui_bool_t *out_is_valid) {
  const char *pattern = (const char *)user_data;
  const char *text = (const char *)value.ptr_val;
  struct ui_form_control *unused_ctrl = control;
  cfc_bool_e matched = CFC_FALSE;
  cfc_error_e cfc_rc;

  control = unused_ctrl;
  if (!out_is_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!text || !pattern) {
    *out_is_valid = UI_FALSE;
    return UI_ERROR_NONE;
  }

  cfc_rc = cfc_pattern_match(pattern, text, &matched);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_is_valid = (matched == CFC_TRUE) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

ui_error_t ui_validators_pattern(ui_validator_fn *out_fn) {
  if (!out_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_fn = ui_validator_pattern;
  return UI_ERROR_NONE;
}

ui_error_t ui_validator_min_length(struct ui_form_control *control,
                                   union ui_signal_payload value,
                                   void *user_data, ui_bool_t *out_is_valid) {
  int min_len = 0;
  const char *str = (const char *)value.ptr_val;

  if (!out_is_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (user_data) {
    min_len = *(const int *)user_data;
  }
  if (min_len <= 0) {
    *out_is_valid = UI_TRUE;
    return UI_ERROR_NONE;
  }

  if (control != NULL) {
    cfc_form_control_t *cfc_ctrl = NULL;
    cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_POINTER;
    ui_error_t rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (vtype == CFC_SIGNAL_TYPE_STRING) {
      cfc_signal_payload_u cfc_val;
      size_t min_sz = (size_t)min_len;
      memset(&cfc_val, 0, sizeof(cfc_val));
      cfc_val.str_val = (char *)(size_t)str;
      return ui_invoke_cfc_validator(cfc_validator_min_length, cfc_ctrl,
                                     cfc_val, &min_sz, out_is_valid);
    }
  }

  if (!str) {
    *out_is_valid = UI_FALSE;
    return UI_ERROR_NONE;
  }
  *out_is_valid = ((int)strlen(str) >= min_len) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

ui_error_t ui_validators_min_length(ui_validator_fn *out_fn) {
  if (!out_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_fn = ui_validator_min_length;
  return UI_ERROR_NONE;
}

ui_error_t ui_validator_max_length(struct ui_form_control *control,
                                   union ui_signal_payload value,
                                   void *user_data, ui_bool_t *out_is_valid) {
  int max_len = 0;
  const char *str = (const char *)value.ptr_val;

  if (!out_is_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (user_data) {
    max_len = *(const int *)user_data;
  }
  if (max_len < 0) {
    *out_is_valid = UI_FALSE;
    return UI_ERROR_NONE;
  }

  if (control != NULL) {
    cfc_form_control_t *cfc_ctrl = NULL;
    cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_POINTER;
    ui_error_t rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (vtype == CFC_SIGNAL_TYPE_STRING) {
      cfc_signal_payload_u cfc_val;
      size_t max_sz = (size_t)max_len;
      memset(&cfc_val, 0, sizeof(cfc_val));
      cfc_val.str_val = (char *)(size_t)str;
      return ui_invoke_cfc_validator(cfc_validator_max_length, cfc_ctrl,
                                     cfc_val, &max_sz, out_is_valid);
    }
  }

  if (!str) {
    *out_is_valid = UI_TRUE;
    return UI_ERROR_NONE;
  }
  *out_is_valid = ((int)strlen(str) <= max_len) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

ui_error_t ui_validators_max_length(ui_validator_fn *out_fn) {
  if (!out_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_fn = ui_validator_max_length;
  return UI_ERROR_NONE;
}

ui_error_t ui_validator_email(struct ui_form_control *control,
                              union ui_signal_payload value, void *user_data,
                              ui_bool_t *out_is_valid) {
  const char *str = (const char *)value.ptr_val;
  cfc_signal_payload_u init_p;
  cfc_signal_payload_u eval_p;

  if (!out_is_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!str || str[0] == '\0') {
    *out_is_valid = UI_FALSE;
    return UI_ERROR_NONE;
  }

  if (control != NULL) {
    cfc_form_control_t *cfc_ctrl = NULL;
    cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_POINTER;
    ui_error_t rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    if (vtype == CFC_SIGNAL_TYPE_STRING) {
      memset(&eval_p, 0, sizeof(eval_p));
      eval_p.str_val = (char *)(size_t)str;
      return ui_invoke_cfc_validator(cfc_validator_email, cfc_ctrl, eval_p,
                                     user_data, out_is_valid);
    }
  }

  memset(&init_p, 0, sizeof(init_p));
  init_p.str_val = (char *)(size_t) "";
  memset(&eval_p, 0, sizeof(eval_p));
  eval_p.str_val = (char *)(size_t)str;
  return ui_eval_temp_cfc_validator(cfc_validator_email, CFC_SIGNAL_TYPE_STRING,
                                    init_p, eval_p, user_data, out_is_valid);
}

ui_error_t ui_validators_email(ui_validator_fn *out_fn) {
  if (!out_fn) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_fn = ui_validator_email;
  return UI_ERROR_NONE;
}

ui_error_t ui_validator_range_int32(struct ui_form_control *control,
                                    union ui_signal_payload value,
                                    void *user_data, ui_bool_t *out_is_valid) {
  cfc_form_control_t *cfc_ctrl = NULL;
  cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_INT32;
  cfc_signal_payload_u cfc_val;
  ui_error_t rc;

  if (!out_is_valid || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (control == NULL) {
    memset(&cfc_val, 0, sizeof(cfc_val));
    cfc_val.i32_val = (int32_t)value.int_val;
    return ui_eval_temp_cfc_validator(cfc_validator_range_int32,
                                      CFC_SIGNAL_TYPE_INT32, cfc_val, cfc_val,
                                      user_data, out_is_valid);
  }

  rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(&cfc_val, 0, sizeof(cfc_val));
  if (vtype == CFC_SIGNAL_TYPE_STRING) {
    cfc_val.str_val = (char *)value.ptr_val;
  } else {
    cfc_val.i32_val = (int32_t)value.int_val;
  }
  return ui_invoke_cfc_validator(cfc_validator_range_int32, cfc_ctrl, cfc_val,
                                 user_data, out_is_valid);
}

ui_error_t ui_validator_range_float64(struct ui_form_control *control,
                                      union ui_signal_payload value,
                                      void *user_data,
                                      ui_bool_t *out_is_valid) {
  cfc_form_control_t *cfc_ctrl = NULL;
  cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_FLOAT32;
  cfc_signal_payload_u cfc_val;
  ui_error_t rc;

  if (!out_is_valid || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (control == NULL) {
    memset(&cfc_val, 0, sizeof(cfc_val));
    cfc_val.f32_val = value.float_val;
    return ui_eval_temp_cfc_validator(cfc_validator_range_float64,
                                      CFC_SIGNAL_TYPE_FLOAT32, cfc_val, cfc_val,
                                      user_data, out_is_valid);
  }

  rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(&cfc_val, 0, sizeof(cfc_val));
  if (vtype == CFC_SIGNAL_TYPE_STRING) {
    cfc_val.str_val = (char *)value.ptr_val;
  } else if (vtype == CFC_SIGNAL_TYPE_INT32) {
    cfc_val.i32_val = (int32_t)value.int_val;
  } else {
    cfc_val.f32_val = value.float_val;
  }
  return ui_invoke_cfc_validator(cfc_validator_range_float64, cfc_ctrl, cfc_val,
                                 user_data, out_is_valid);
}

#ifndef CFC_NO_ROOM
ui_error_t ui_validator_orm_column(struct ui_form_control *control,
                                   union ui_signal_payload value,
                                   void *user_data, ui_bool_t *out_is_valid) {
  cfc_form_control_t *cfc_ctrl = NULL;
  cfc_signal_type_e vtype = CFC_SIGNAL_TYPE_POINTER;
  cfc_signal_payload_u cfc_val;
  ui_error_t rc;

  if (!control || !user_data || !out_is_valid) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_validator_unwrap_ctrl(control, &cfc_ctrl, &vtype);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(&cfc_val, 0, sizeof(cfc_val));
  if (vtype == CFC_SIGNAL_TYPE_STRING) {
    cfc_val.str_val = (char *)value.ptr_val;
  } else if (vtype == CFC_SIGNAL_TYPE_INT32) {
    cfc_val.i32_val = (int32_t)value.int_val;
  } else if (vtype == CFC_SIGNAL_TYPE_FLOAT32) {
    cfc_val.f32_val = value.float_val;
  } else if (vtype == CFC_SIGNAL_TYPE_BOOL) {
    cfc_val.bool_val = (value.bool_val != UI_FALSE) ? CFC_TRUE : CFC_FALSE;
  } else {
    cfc_val.ptr_val = value.ptr_val;
  }
  return ui_invoke_cfc_validator(cfc_validator_orm_column, cfc_ctrl, cfc_val,
                                 user_data, out_is_valid);
}
#endif
