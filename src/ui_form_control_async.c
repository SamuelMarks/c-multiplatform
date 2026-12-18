/**
 * @file ui_form_control_async.c
 * @brief Thread-pool/reactor ticketed asynchronous validation and keystroke
 * debounce bridge for `ui_form_control_t`.
 */

/* clang-format off */
#include "ui_form_control_internal.h"
/* clang-format on */

/**
 * @brief Atomically stores `val` into a non-NULL `target`.
 * @param[in,out] target Non-NULL atomic variable.
 * @param[in] val Value to store.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_atomic_store_destroy(ui_atomic_t *target, long val) {
  return ui_atomic_store(target, val);
}

/**
 * @brief Atomically loads `*out_val` from a non-NULL `target`.
 * @param[in] target Non-NULL atomic variable.
 * @param[out] out_val Non-NULL output value pointer.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_atomic_load_destroy(ui_atomic_t *target, long *out_val) {
  return ui_atomic_load(target, out_val);
}

/**
 * @brief Atomically adds `delta` to a non-NULL `target`.
 * @param[in,out] target Non-NULL atomic variable.
 * @param[in] delta Signed increment.
 * @param[out] out_prev Non-NULL output receiving previous value.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_fc_atomic_add_destroy(ui_atomic_t *target, long delta,
                                    long *out_prev) {
  return ui_atomic_add(target, delta, out_prev);
}

/**
 * @brief Acquires `mtx` for async lifetime synchronization during task or
 * teardown execution.
 * @param[in,out] mtx Non-NULL mutex handle.
 * @return UI_ERROR_NONE on success, or mapped synchronization error.
 */
ui_error_t ui_fc_mutex_lock_destroy(cfc_mutex_t *mtx) {
  return ui_error_map_cfc(cfc_mutex_lock(mtx));
}

/**
 * @brief Releases `mtx` for async lifetime synchronization during task or
 * teardown execution.
 * @param[in,out] mtx Non-NULL mutex handle.
 * @return UI_ERROR_NONE on success, or mapped synchronization error.
 */
ui_error_t ui_fc_mutex_unlock_destroy(cfc_mutex_t *mtx) {
  return ui_error_map_cfc(cfc_mutex_unlock(mtx));
}

/**
 * @brief Releases one reference on `shared`, freeing it when the count reaches
 * zero.
 * @param[in,out] shared Non-NULL shared async lifetime state.
 * @return UI_ERROR_NONE.
 */
ui_error_t
ui_fc_async_shared_release_destroy(struct ui_fc_async_shared *shared) {
  long prev = 0;
  ui_error_t rc;

  rc = ui_fc_atomic_add_destroy(&shared->ref_count, -1L, &prev);
  if (prev <= 1L) {
    rc = ui_error_coalesce_cfc_destroy(rc, cfc_mutex_destroy(&shared->mutex));
    C_MULTIPLATFORM_FREE(shared);
  }
  return rc;
}

/**
 * @brief Installs the async validator bridge onto a validated non-NULL
 * `cfc_form_control_t *`.
 * @param[in,out] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[in] fn Async validator callback.
 * @param[in] userdata Opaque callback context.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_fc_set_async_val_destroy(cfc_form_control_t *cfc_ctrl,
                                              cfc_async_validator_fn fn,
                                              void *userdata) {
  return ui_error_map_cfc(
      cfc_form_control_set_async_validator(cfc_ctrl, fn, userdata));
}

/**
 * @brief Delivers a ticketed async validation outcome to a live
 * `cfc_form_control_t`.
 * @param[in,out] cfc_ctrl Non-NULL backing `cfc_form_control_t *`.
 * @param[in] ticket_id Monotonic validation ticket ID.
 * @param[in] is_valid Computed validation result.
 * @return UI_ERROR_NONE on success, or mapped error code.
 */
static ui_error_t ui_fc_finish_ticket_destroy(cfc_form_control_t *cfc_ctrl,
                                              uint64_t ticket_id,
                                              ui_bool_t is_valid) {
  return ui_error_map_cfc(cfc_form_control_complete_async_validation(
      cfc_ctrl, ticket_id, (is_valid != UI_FALSE) ? CFC_TRUE : CFC_FALSE,
      (is_valid != UI_FALSE) ? NULL : "Async validation failed"));
}

/**
 * @brief Completes a ticketed async validation batch on the UI thread /
 * reactor, safely ignoring completion if `control` has already been destroyed.
 *
 * @param[in,out] user_data Pointer to `struct ui_fc_async_batch_task`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t ui_fc_async_complete_cb(void *user_data) {
  struct ui_fc_async_batch_task *task =
      (struct ui_fc_async_batch_task *)user_data;
  long is_alive = 0;
  ui_error_t rc = UI_ERROR_NONE;

  rc = ui_error_coalesce_destroy(rc,
                                 ui_fc_mutex_lock_destroy(task->shared->mutex));
  rc = ui_error_coalesce_destroy(
      rc, ui_fc_atomic_load_destroy(&task->shared->alive, &is_alive));
  if (is_alive != 0) {
    rc = ui_error_coalesce_destroy(
        rc, ui_fc_finish_ticket_destroy(task->shared->control->cfc_ctrl,
                                        task->ticket_id, task->is_valid));
  }
  rc = ui_error_coalesce_destroy(
      rc, ui_fc_mutex_unlock_destroy(task->shared->mutex));

  C_MULTIPLATFORM_FREE(task->validators);
  rc = ui_error_coalesce_destroy(
      rc, ui_fc_async_shared_release_destroy(task->shared));
  C_MULTIPLATFORM_FREE(task);
  return rc;
}

/**
 * @brief Background `ui_thread_pool` worker executing registered
 * `ui_async_validator_fn`s and scheduling completion back onto `task->reactor`
 * (or completing inline when `reactor == NULL`).
 *
 * @param[in,out] user_data Pointer to `struct ui_fc_async_batch_task`.
 * @return UI_ERROR_NONE on success, or percolated error.
 */
static ui_error_t ui_fc_async_worker(void *user_data) {
  struct ui_fc_async_batch_task *task =
      (struct ui_fc_async_batch_task *)user_data;
  size_t i;
  ui_bool_t all_valid = UI_TRUE;
  long is_alive = 0;
  ui_error_t rc = UI_ERROR_NONE;

  rc = ui_error_coalesce_destroy(rc,
                                 ui_fc_mutex_lock_destroy(task->shared->mutex));
  rc = ui_error_coalesce_destroy(
      rc, ui_fc_atomic_load_destroy(&task->shared->alive, &is_alive));
  if (is_alive != 0) {
    for (i = 0; i < task->count && all_valid != UI_FALSE; ++i) {
      ui_bool_t one_ok = UI_FALSE;
      ui_error_t v_rc;
      /** @cond */
#define UI_FC_CALL_ASYNC_VAL(e, c, v, o) (e).fn((c), (v), (e).user_data, (o))
      /** @endcond */
      v_rc = UI_FC_CALL_ASYNC_VAL(task->validators[i], task->shared->control,
                                  task->value, &one_ok);
      if (v_rc != UI_ERROR_NONE || one_ok == UI_FALSE) {
        all_valid = UI_FALSE;
      }
    }
  }
  rc = ui_error_coalesce_destroy(
      rc, ui_fc_mutex_unlock_destroy(task->shared->mutex));

  task->is_valid = all_valid;
  if (task->reactor != NULL) {
    ui_error_t sched_rc =
        ui_reactor_schedule(task->reactor, ui_fc_async_complete_cb, task);
    if (sched_rc != UI_ERROR_NONE) {
      struct ui_fc_async_shared *sh = task->shared;
      C_MULTIPLATFORM_FREE(task->validators);
      C_MULTIPLATFORM_FREE(task);
      return ui_error_coalesce_destroy(sched_rc,
                                       ui_fc_async_shared_release_destroy(sh));
    }
    return rc;
  }

  return ui_error_coalesce_destroy(rc, ui_fc_async_complete_cb(task));
}

/**
 * @brief `cfc_async_validator_fn` dispatching all registered
 * `ui_async_validator_fn`s onto `control->thread_pool` under `ticket_id`.
 * @param[in,out] cfc_ctrl Underlying `cfc_form_control_t *`.
 * @param[in] value Candidate `cfc_signal_payload_u`.
 * @param[in] ticket_id Monotonic validation ticket ID.
 * @param[in,out] userdata Pointer to owning `ui_form_control_t`.
 * @return `CFC_OK` on success, or mapped error.
 */
static CFC_NO_DISCARD cfc_error_e
ui_fc_cfc_async_bridge(cfc_form_control_t *cfc_ctrl, cfc_signal_payload_u value,
                       uint64_t ticket_id, void *userdata) {
  ui_form_control_t *control = (ui_form_control_t *)userdata;
  struct ui_fc_async_batch_task *task = NULL;
  ui_async_validator_t *snap = NULL;
  long prev_ref = 0;
  ui_error_t rc = UI_ERROR_NONE;

  task = (struct ui_fc_async_batch_task *)C_MULTIPLATFORM_MALLOC(sizeof(*task));
  if (!task) {
    return cfc_form_control_complete_async_validation(
        cfc_ctrl, ticket_id, CFC_FALSE, "Out of memory");
  }
  snap = (ui_async_validator_t *)C_MULTIPLATFORM_MALLOC(
      control->async_validators_count * sizeof(ui_async_validator_t));
  if (!snap) {
    C_MULTIPLATFORM_FREE(task);
    return cfc_form_control_complete_async_validation(
        cfc_ctrl, ticket_id, CFC_FALSE, "Out of memory");
  }
  memcpy(snap, control->async_validators,
         control->async_validators_count * sizeof(ui_async_validator_t));

  ui_fc_atomic_add_destroy(&control->async_shared->ref_count, 1L, &prev_ref);

  memset(task, 0, sizeof(*task));
  task->shared = control->async_shared;
  task->ticket_id = ticket_id;
  ui_fc_payload_from_cfc_destroy(control->value_type, control->is_string_type,
                                 value, &task->value);
  task->validators = snap;
  task->count = control->async_validators_count;
  task->reactor = control->reactor;
  task->is_valid = UI_FALSE;

  rc = ui_thread_pool_schedule(control->thread_pool, ui_fc_async_worker, task);
  if (rc != UI_ERROR_NONE) {
    ui_fc_async_shared_release_destroy(control->async_shared);
    C_MULTIPLATFORM_FREE(snap);
    C_MULTIPLATFORM_FREE(task);
    return ui_error_to_cfc(rc);
  }
  return CFC_OK;
}

/**
 * @brief Registers an asynchronous validator on `control`.
 * @param[in,out] control Target form control.
 * @param[in] validator Async validator callback.
 * @param[in] user_data Opaque user context.
 * @param[in,out] thread_pool Worker thread pool.
 * @param[in,out] reactor Optional target UI reactor.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_add_async_validator(
    ui_form_control_t *control, ui_async_validator_fn validator,
    void *user_data, struct ui_thread_pool *thread_pool,
    struct ui_reactor *reactor) {
  ui_async_validator_t *new_arr = NULL;
  size_t new_cap = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!control || !control->cfc_ctrl || !validator || !thread_pool) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (control->async_shared == NULL) {
    cfc_error_e mtx_rc;
    struct ui_fc_async_shared *sh =
        (struct ui_fc_async_shared *)C_MULTIPLATFORM_MALLOC(sizeof(*sh));
    if (!sh) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    memset(sh, 0, sizeof(*sh));
    mtx_rc = cfc_mutex_create(CFC_SYNC_MULTI_THREADED, &g_ui_cfc_allocator,
                              &sh->mutex);
    if (mtx_rc != CFC_OK) {
      C_MULTIPLATFORM_FREE(sh);
      return ui_error_map_cfc(mtx_rc);
    }
    ui_fc_atomic_store_destroy(&sh->ref_count, 1);
    ui_fc_atomic_store_destroy(&sh->alive, 1);
    sh->control = control;
    control->async_shared = sh;
  }

  if (control->async_validators_count >= control->async_validators_cap) {
    size_t i;
    new_cap = (control->async_validators_cap == 0)
                  ? 4
                  : control->async_validators_cap * 2;
    rc = ui_arena_alloc(control->arena, new_cap * sizeof(ui_async_validator_t),
                        8, (void **)&new_arr);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    for (i = 0; i < control->async_validators_count; ++i) {
      new_arr[i] = control->async_validators[i];
    }
    control->async_validators = new_arr;
    control->async_validators_cap = new_cap;
  }

  control->thread_pool = thread_pool;
  control->reactor = reactor;
  control->async_validators[control->async_validators_count].fn = validator;
  control->async_validators[control->async_validators_count].user_data =
      user_data;
  control->async_validators_count += 1;

  ui_fc_set_async_val_destroy(control->cfc_ctrl, ui_fc_cfc_async_bridge,
                              control);
  return ui_error_map_cfc(cfc_form_control_validate(control->cfc_ctrl, NULL));
}

/**
 * @brief Installs a low-level ticketed `cfc_async_validator_fn` on `control`.
 * @param[in,out] control Target form control.
 * @param[in] async_validator_fn Ticketed async validator callback.
 * @param[in] userdata Opaque user context.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_set_ticketed_async_validator(
    ui_form_control_t *control, cfc_async_validator_fn async_validator_fn,
    void *userdata) {
  return ui_error_map_cfc(cfc_form_control_set_async_validator(
      control ? control->cfc_ctrl : NULL, async_validator_fn, userdata));
}

/**
 * @brief Completes a ticketed asynchronous validation request on `control`.
 * @param[in,out] control Target form control.
 * @param[in] ticket_id Monotonic validation ticket ID.
 * @param[in] is_valid Validation result (`UI_TRUE` if valid).
 * @param[in] error_msg Optional error message when invalid.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_complete_async_validation(ui_form_control_t *control,
                                                     ui_uint64 ticket_id,
                                                     ui_bool_t is_valid,
                                                     const char *error_msg) {
  return ui_error_map_cfc(cfc_form_control_complete_async_validation(
      control ? control->cfc_ctrl : NULL, (uint64_t)ticket_id,
      (is_valid != UI_FALSE) ? CFC_TRUE : CFC_FALSE, error_msg));
}

/**
 * @brief Sets the keystroke validation debounce duration in milliseconds.
 * @param[in,out] control Target form control.
 * @param[in] debounce_ms Debounce duration in milliseconds.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_set_debounce_ms(ui_form_control_t *control,
                                           ui_uint32 debounce_ms) {
  return ui_error_map_cfc(cfc_form_control_set_debounce_ms(
      control ? control->cfc_ctrl : NULL, (uint32_t)debounce_ms));
}

/**
 * @brief Queries the keystroke validation debounce duration in milliseconds.
 * @param[in] control Target form control.
 * @param[out] out_debounce_ms Receives configured debounce duration.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_get_debounce_ms(const ui_form_control_t *control,
                                           ui_uint32 *out_debounce_ms) {
  uint32_t ms = 0;
  cfc_error_e cfc_rc;

  if (!out_debounce_ms) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  cfc_rc =
      cfc_form_control_get_debounce_ms(control ? control->cfc_ctrl : NULL, &ms);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }
  *out_debounce_ms = (ui_uint32)ms;
  return UI_ERROR_NONE;
}

/**
 * @brief Advances the debounce timer on `control` by `elapsed_ms`.
 * @param[in,out] control Target form control.
 * @param[in] elapsed_ms Elapsed milliseconds.
 * @return `UI_ERROR_NONE` on success, or error code.
 */
ui_error_t ui_form_control_tick(ui_form_control_t *control,
                                ui_uint32 elapsed_ms) {
  return ui_error_map_cfc(cfc_form_control_tick(
      control ? control->cfc_ctrl : NULL, (uint32_t)elapsed_ms));
}
