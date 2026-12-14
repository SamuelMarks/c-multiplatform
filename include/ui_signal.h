/**
 * @file ui_signal.h
 * @brief Reactive signal API backed by c-frontend-core (cfc/signals.h).
 *
 * @defgroup Signal Signal
 * @brief Reactive state management through glitch-free DAG signals.
 * @{
 */

#ifndef UI_SIGNAL_H
#define UI_SIGNAL_H

/* clang-format off */
#include "cfc/signals.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_arena.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @enum ui_signal_mode
 * @brief Execution modalities for signals.
 */
enum ui_signal_mode {
  /** @brief Signal operations are isolated to a single thread. */
  UI_SIGNAL_MODE_SINGLE_THREADED = 0,
  /** @brief Signal operations are thread-safe across multiple threads. */
  UI_SIGNAL_MODE_MULTI_THREADED = 1
};

/**
 * @enum ui_signal_type
 * @brief Types of values a signal can hold.
 */
enum ui_signal_type {
  /** @brief The payload holds a raw pointer. */
  UI_SIGNAL_TYPE_POINTER = 0,
  /** @brief The payload holds a signed 32-bit integer. */
  UI_SIGNAL_TYPE_INT32 = 1,
  /** @brief The payload holds a 32-bit float. */
  UI_SIGNAL_TYPE_FLOAT32 = 2,
  /** @brief The payload holds a boolean. */
  UI_SIGNAL_TYPE_BOOL = 3
};

/**
 * @union ui_signal_payload
 * @brief Tagged union payload avoiding MSVC 2005 alignment quirks.
 */
union ui_signal_payload {
  /** @brief Pointer value representation. */
  void *ptr_val;
  /** @brief Integer value representation. */
  ui_int32 int_val;
  /** @brief Floating-point value representation. */
  float float_val;
  /** @brief Boolean value representation. */
  ui_bool_t bool_val;
};

/**
 * @brief Opaque structure for a signal.
 */
struct ui_signal;

/**
 * @brief Opaque handle to a signal.
 */
typedef struct ui_signal ui_signal_t;

/**
 * @brief Function pointer for equality check.
 * Must set *out_equal to UI_TRUE or UI_FALSE.
 *
 * @param a First payload to compare.
 * @param b Second payload to compare.
 * @param out_equal Pointer to receive the comparison result.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_equality_fn)(union ui_signal_payload a,
                                     union ui_signal_payload b,
                                     ui_bool_t *out_equal);

/**
 * @brief Function pointer for destructor.
 *
 * @param payload The payload to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_destructor_fn)(union ui_signal_payload payload);

/**
 * @brief Function pointer for update.
 *
 * @param current_value The existing payload value.
 * @param out_value Pointer to receive the newly computed value.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_update_fn)(union ui_signal_payload current_value,
                                   union ui_signal_payload *out_value);

/**
 * @brief Creates a new signal backed by cfc_signal_t.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param initial_value The initial value of the signal.
 * @param type The type of the signal payload.
 * @param equality_fn Optional custom equality function.
 * @param destructor_fn Optional custom destructor function.
 * @param mode The signal synchronization mode.
 * @param out_signal Pointer to store the created signal.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_create(struct ui_arena *arena, union ui_signal_payload initial_value,
                 enum ui_signal_type type, ui_equality_fn equality_fn,
                 ui_destructor_fn destructor_fn, enum ui_signal_mode mode,
                 ui_signal_t **out_signal);

/**
 * @brief Gets the current value of the signal and tracks reactive dependencies.
 *
 * @param signal The signal.
 * @param out_value Pointer to store the current value.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_get(ui_signal_t *signal, union ui_signal_payload *out_value);

/**
 * @brief Reads the current value of the signal without registering a reactive
 * dependency edge.
 *
 * @param signal The signal.
 * @param out_value Pointer to store the current value.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_peek(ui_signal_t *signal, union ui_signal_payload *out_value);

/**
 * @brief Sets the value of the signal, propagating updates through the DAG.
 *
 * @param signal The signal.
 * @param new_value The new value to set.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE on cycle, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_set(ui_signal_t *signal, union ui_signal_payload new_value);

/**
 * @brief Updates the value of the signal using a functional update callback.
 *
 * @param signal The signal.
 * @param update_fn The update function.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_update(ui_signal_t *signal, ui_update_fn update_fn);

/**
 * @brief Destroys the signal and runs any configured destructor callback.
 *
 * @param signal The signal to destroy.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_signal_destroy(ui_signal_t *signal);

/**
 * @brief Begins a coalesced reactive mutation batch transaction.
 *
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_signal_batch_begin(void);

/**
 * @brief Ends a coalesced reactive mutation batch, flushing dirty propagation
 * in glitch-free topological order when nesting reaches zero.
 *
 * @return UI_ERROR_NONE on success, UI_ERROR_EMPTY_STACK if no batch is active,
 * or percolated propagation/cycle error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_signal_batch_end(void);

/**
 * @brief Enters an untracked read scope suppressing dependency registration.
 *
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_signal_untracked_begin(void);

/**
 * @brief Exits an untracked read scope previously opened by
 * ui_signal_untracked_begin.
 *
 * @return UI_ERROR_NONE on success, or UI_ERROR_EMPTY_STACK if not untracked.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_signal_untracked_end(void);

/**
 * @brief Retrieves the underlying cfc_signal_t handle owned by a ui_signal_t.
 *
 * @param signal Non-NULL UI signal handle.
 * @param out_cfc_signal Non-NULL output pointer receiving the cfc_signal_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_get_cfc(ui_signal_t *signal, cfc_signal_t **out_cfc_signal);

/**
 * @brief Wraps an existing borrowed cfc_signal_t (such as one owned by
 * cfc_predictive_back_t, cfc_preferences_t, cfc_form_control_t, or cfc_i18n_t)
 * as a non-owning ui_signal_t view.
 *
 * @param arena Optional arena for wrapper storage (NULL uses heap).
 * @param cfc_sig Non-NULL borrowed cfc_signal_t handle.
 * @param type UI payload type tag corresponding to cfc_sig.
 * @param out_signal Non-NULL output pointer receiving the wrapper ui_signal_t.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_wrap_borrowed_cfc(struct ui_arena *arena, cfc_signal_t *cfc_sig,
                            enum ui_signal_type type, ui_signal_t **out_signal);

/**
 * @brief Obtains the shared cfc_signal_graph_t backing UI reactive primitives.
 *
 * @param out_graph Non-NULL output pointer receiving the graph handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_signal_get_default_graph(cfc_signal_graph_t **out_graph);

/**
 * @brief Shuts down and frees the shared default cfc_signal_graph_t when no
 * live signals, computed nodes, or effects remain.
 *
 * @return UI_ERROR_NONE on success, or UI_ERROR_CONFLICT if live nodes exist.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_signal_shutdown_default_graph(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_SIGNAL_H */

/** @} */
