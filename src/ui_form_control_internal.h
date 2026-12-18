/**
 * @file ui_form_control_internal.h
 * @brief Internal shared structures and lifetime/payload bridge declarations
 * for `ui_form_control`, `ui_cva_bridge`, and `ui_form_control_async`.
 */

#ifndef UI_FORM_CONTROL_INTERNAL_H
#define UI_FORM_CONTROL_INTERNAL_H

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "cfc/sync.h"
#include "../include/ui_atomic.h"
#include "../include/ui_form_control.h"
#include "ui_form_node_internal.h"
#include "ui_internal_mem.h"
#include "ui_signal_internal.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @struct ui_fc_sync_validator_adapter
 * @brief Arena-allocated adapter bridging a `ui_validator_fn` onto
 * `cfc_validator_fn`.
 */
struct ui_fc_sync_validator_adapter {
  ui_form_control_t *control; /**< Owning UI form control */
  ui_validator_fn fn;         /**< User synchronous validator callback */
  void *user_data;            /**< User synchronous validator context */
};

/**
 * @struct ui_fc_async_shared
 * @brief Reference-counted lifetime guard shared between a `ui_form_control_t`
 * and any in-flight background `ui_thread_pool` / `ui_reactor` async tasks.
 */
struct ui_fc_async_shared {
  ui_atomic_t ref_count;      /**< Atomic reference count */
  ui_atomic_t alive;          /**< Non-zero while `control` is alive */
  cfc_mutex_t *mutex;         /**< Mutex serializing `alive` and `control` */
  ui_form_control_t *control; /**< Guarded form control pointer */
};

/**
 * @struct ui_fc_async_batch_task
 * @brief Heap task executing registered `ui_async_validator_fn`s on a
 * `ui_thread_pool` and delivering their ticketed outcome to `cfc_form_control`.
 */
struct ui_fc_async_batch_task {
  struct ui_fc_async_shared *shared; /**< Shared control lifetime guard */
  uint64_t ticket_id;                /**< Monotonic `cfc` validation ticket */
  union ui_signal_payload value;     /**< Candidate payload snapshot */
  ui_async_validator_t *validators;  /**< Heap copy of validator entries */
  size_t count;                      /**< Number of validators in snapshot */
  struct ui_reactor *reactor;        /**< Optional target completion reactor */
  ui_bool_t is_valid;                /**< Computed validation outcome */
};

/**
 * @struct ui_form_control
 * @brief Individual UI form control backed by `cfc_form_control_t`.
 *
 * Note: `arena` MUST remain the first field for `test_ui_runtime_builder`.
 */
struct ui_form_control {
  struct ui_arena *arena;         /**< Arena owning this struct */
  cfc_form_control_t *cfc_ctrl;   /**< Backing `cfc_form_control_t` */
  enum ui_signal_type value_type; /**< UI payload type discriminator */
  ui_bool_t is_string_type;       /**< Non-zero for `CFC_SIGNAL_TYPE_STRING` */
  ui_equality_fn equality_fn;     /**< Optional custom equality comparator */
  ui_destructor_fn destructor_fn; /**< Optional custom payload destructor */

  ui_signal_t *value_signal;   /**< Borrowed wrapper over `cfc` value signal */
  ui_signal_t *status_signal;  /**< Borrowed wrapper over `cfc` status signal */
  ui_signal_t *touched_signal; /**< Borrowed wrapper over `cfc` touched sig */
  ui_signal_t *dirty_signal;   /**< Borrowed wrapper over `cfc` dirty signal */
  ui_signal_t *errors_signal;  /**< Owned POINTER signal (`NULL` when valid) */
  cfc_effect_t *err_sync_eff; /**< Effect syncing `cfc` error -> `errors_sig` */

  struct ui_cfc_cva_bridge cva_bridge; /**< Active `cfc_cva_t` bridge storage */

  ui_async_validator_t *async_validators;  /**< Arena async validator array */
  size_t async_validators_count;           /**< Registered async count */
  size_t async_validators_cap;             /**< Allocated async capacity */
  struct ui_thread_pool *thread_pool;      /**< Background thread pool */
  struct ui_reactor *reactor;              /**< Optional completion reactor */
  struct ui_fc_async_shared *async_shared; /**< Ref-counted lifetime state */

  ui_form_group_t *parent_group; /**< Optional parent `ui_form_group_t` */
  char *parent_key;              /**< Heap copy of key in `parent_group` */
  ui_form_array_t *parent_array; /**< Optional parent `ui_form_array_t` */

  ui_bool_t destroyed; /**< Non-zero once explicitly or arena-destroyed */
};

/**
 * @brief Converts a `cfc_signal_payload_u` into `union ui_signal_payload`.
 * @param[in] vtype UI payload type discriminator.
 * @param[in] is_str Non-zero when control uses `CFC_SIGNAL_TYPE_STRING`.
 * @param[in] cfc_src Source `cfc_signal_payload_u`.
 * @param[out] out_ui Non-NULL destination UI payload.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_payload_from_cfc_destroy(enum ui_signal_type vtype,
                                          ui_bool_t is_str,
                                          cfc_signal_payload_u cfc_src,
                                          union ui_signal_payload *out_ui);

/**
 * @brief Converts a `union ui_signal_payload` into `cfc_signal_payload_u`.
 * @param[in] vtype UI payload type discriminator.
 * @param[in] is_str Non-zero when control uses `CFC_SIGNAL_TYPE_STRING`.
 * @param[in] ui_src Source UI payload.
 * @param[out] out_cfc Non-NULL destination `cfc_signal_payload_u`.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_payload_to_cfc_destroy(enum ui_signal_type vtype,
                                        ui_bool_t is_str,
                                        union ui_signal_payload ui_src,
                                        cfc_signal_payload_u *out_cfc);

/**
 * @brief Translates a `cfc_error_e` into `ui_error_t`, consuming any recorded
 * user callback error when non-OK.
 * @param[in] cfc_rc Status returned by `cfc_form_control_*`.
 * @return `UI_ERROR_NONE` when `cfc_rc == CFC_OK`, else exact `ui_error_t`.
 */
ui_error_t ui_fc_check_cfc(cfc_error_e cfc_rc);

/**
 * @brief Atomically stores `val` into a non-NULL `target`.
 * @param[in,out] target Non-NULL atomic variable.
 * @param[in] val Value to store.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_atomic_store_destroy(ui_atomic_t *target, long val);

/**
 * @brief Atomically loads `*out_val` from a non-NULL `target`.
 * @param[in] target Non-NULL atomic variable.
 * @param[out] out_val Non-NULL output value pointer.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_atomic_load_destroy(ui_atomic_t *target, long *out_val);

/**
 * @brief Atomically adds `delta` to a non-NULL `target`.
 * @param[in,out] target Non-NULL atomic variable.
 * @param[in] delta Signed increment.
 * @param[out] out_prev Non-NULL output receiving previous value.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_atomic_add_destroy(ui_atomic_t *target, long delta,
                                    long *out_prev);

/**
 * @brief Acquires `mtx` for async lifetime synchronization.
 * @param[in,out] mtx Non-NULL mutex handle.
 * @return UI_ERROR_NONE on success, or mapped synchronization error.
 */
ui_error_t ui_fc_mutex_lock_destroy(cfc_mutex_t *mtx);

/**
 * @brief Releases `mtx` for async lifetime synchronization.
 * @param[in,out] mtx Non-NULL mutex handle.
 * @return UI_ERROR_NONE on success, or mapped synchronization error.
 */
ui_error_t ui_fc_mutex_unlock_destroy(cfc_mutex_t *mtx);

/**
 * @brief Releases one reference on `shared`, freeing it when the count reaches
 * zero.
 * @param[in,out] shared Non-NULL shared async lifetime state.
 * @return UI_ERROR_NONE.
 */
ui_error_t
ui_fc_async_shared_release_destroy(struct ui_fc_async_shared *shared);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_FORM_CONTROL_INTERNAL_H */
