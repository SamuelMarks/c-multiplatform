/**
 * @file ui_signal_internal.h
 * @brief Internal shared helpers bridging ui_signal, ui_computed, and ui_effect
 * payloads and callback errors onto c-frontend-core (cfc/signals.h).
 */

#ifndef UI_SIGNAL_INTERNAL_H
#define UI_SIGNAL_INTERNAL_H

/* clang-format off */
#include <string.h>
#include "../include/ui_signal.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Records the first user callback ui_error_t encountered during a cfc
 * reactive operation and returns its mapped cfc_error_e.
 *
 * @param err Non-zero UI callback error code.
 * @return Corresponding cfc_error_e enumerator.
 */
cfc_error_e ui_reactive_record_cb_error(ui_error_t err);

/**
 * @brief Returns the captured exact user callback ui_error_t if set, or maps
 * cfc_err via ui_error_map_cfc, resetting thread-local state to UI_ERROR_NONE.
 *
 * @param cfc_err Error status returned by cfc.
 * @return Exact ui_error_t status.
 */
ui_error_t ui_reactive_consume_cfc_error(cfc_error_e cfc_err);

/**
 * @brief Maps enum ui_signal_type to cfc_signal_type_e.
 *
 * @param type UI signal type tag.
 * @return Corresponding cfc_signal_type_e enumerator.
 */
cfc_signal_type_e ui_signal_type_to_cfc(enum ui_signal_type type);

/**
 * @brief Converts a union ui_signal_payload into a cfc_signal_payload_u.
 *
 * @param ui_type UI signal type tag.
 * @param ui_src Source UI payload.
 * @param cfc_dst_ptr Non-NULL destination cfc payload pointer.
 */
#define UI_SIGNAL_PAYLOAD_TO_CFC(ui_type, ui_src, cfc_dst_ptr)                 \
  do {                                                                         \
    memset((cfc_dst_ptr), 0, sizeof(*(cfc_dst_ptr)));                          \
    switch (ui_type) {                                                         \
    case UI_SIGNAL_TYPE_INT32:                                                 \
      (cfc_dst_ptr)->i32_val = (int32_t)(ui_src).int_val;                      \
      break;                                                                   \
    case UI_SIGNAL_TYPE_FLOAT32:                                               \
      (cfc_dst_ptr)->f32_val = (ui_src).float_val;                             \
      break;                                                                   \
    case UI_SIGNAL_TYPE_BOOL:                                                  \
      (cfc_dst_ptr)->bool_val =                                                \
          ((ui_src).bool_val != UI_FALSE) ? CFC_TRUE : CFC_FALSE;              \
      break;                                                                   \
    case UI_SIGNAL_TYPE_POINTER:                                               \
    default:                                                                   \
      (cfc_dst_ptr)->ptr_val = (ui_src).ptr_val;                               \
      break;                                                                   \
    }                                                                          \
  } while (0)

/**
 * @brief Converts a cfc_signal_payload_u back into a union ui_signal_payload.
 *
 * @param ui_type UI signal type tag.
 * @param cfc_src Source cfc payload.
 * @param ui_dst_ptr Non-NULL destination UI payload pointer.
 */
#define UI_SIGNAL_PAYLOAD_FROM_CFC(ui_type, cfc_src, ui_dst_ptr)               \
  do {                                                                         \
    memset((ui_dst_ptr), 0, sizeof(*(ui_dst_ptr)));                            \
    switch (ui_type) {                                                         \
    case UI_SIGNAL_TYPE_INT32:                                                 \
      (ui_dst_ptr)->int_val = (ui_int32)(cfc_src).i32_val;                     \
      break;                                                                   \
    case UI_SIGNAL_TYPE_FLOAT32:                                               \
      (ui_dst_ptr)->float_val = (cfc_src).f32_val;                             \
      break;                                                                   \
    case UI_SIGNAL_TYPE_BOOL:                                                  \
      (ui_dst_ptr)->bool_val =                                                 \
          ((cfc_src).bool_val != CFC_FALSE) ? UI_TRUE : UI_FALSE;              \
      break;                                                                   \
    case UI_SIGNAL_TYPE_POINTER:                                               \
    default:                                                                   \
      (ui_dst_ptr)->ptr_val = (cfc_src).ptr_val;                               \
      break;                                                                   \
    }                                                                          \
  } while (0)

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_SIGNAL_INTERNAL_H */
