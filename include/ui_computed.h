/**
 * @file ui_computed.h
 * @brief Reactive computed derived signals backed by c-frontend-core
 * (cfc/signals.h) with glitch-free topological diamond DAG propagation and
 * cycle detection.
 */

#ifndef UI_COMPUTED_H
#define UI_COMPUTED_H

/* clang-format off */
#include "cfc/signals.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_arena.h"
#include "ui_signal.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle to a computed signal.
 */
typedef struct ui_computed ui_computed_t;

/**
 * @brief Function pointer for computing a new value based on dependencies.
 *
 * @param user_data Opaque user pointer supplied at creation.
 * @param out_value Output pointer receiving the derived payload value.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_compute_fn)(void *user_data,
                                    union ui_signal_payload *out_value);

/**
 * @brief Creates a new computed derived signal backed by cfc_computed_t.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param compute_fn Non-NULL derivation callback.
 * @param user_data User data passed to compute_fn.
 * @param type The type of the signal payload.
 * @param mode The signal synchronization mode.
 * @param out_computed Pointer to store the created computed signal.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE on cycle, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_computed_create(struct ui_arena *arena, ui_compute_fn compute_fn,
                   void *user_data, enum ui_signal_type type,
                   enum ui_signal_mode mode, ui_computed_t **out_computed);

/**
 * @brief Gets the current value of the computed signal and tracks dependency
 * edges.
 *
 * @param computed The computed signal.
 * @param out_value Pointer to store the current derived value.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE on self-referential cycle,
 * or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_computed_get(ui_computed_t *computed, union ui_signal_payload *out_value);

/**
 * @brief Reads the cached value of the computed signal without registering a
 * dependency edge.
 *
 * @param computed The computed signal.
 * @param out_value Pointer to store the current derived value.
 * @return UI_ERROR_NONE on success, UI_ERROR_CYCLE if currently evaluating, or
 * error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_computed_peek(ui_computed_t *computed, union ui_signal_payload *out_value);

/**
 * @brief Retrieves the underlying cfc_computed_t handle owned by a
 * ui_computed_t.
 *
 * @param computed Non-NULL UI computed signal handle.
 * @param out_cfc_computed Non-NULL output pointer receiving cfc_computed_t.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT on NULL args.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_computed_get_cfc(ui_computed_t *computed, cfc_computed_t **out_cfc_computed);

/**
 * @brief Destroys the computed signal.
 *
 * @param computed The computed signal to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_computed_destroy(ui_computed_t *computed);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_COMPUTED_H */
