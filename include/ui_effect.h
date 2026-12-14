/**
 * @file ui_effect.h
 * @brief Reactive side-effect management backed by c-frontend-core
 * (cfc/signals.h).
 */

#ifndef UI_EFFECT_H
#define UI_EFFECT_H

/* clang-format off */
#include "cfc/signals.h"
#include "ui_types.h"
#include "ui_error.h"
#include "ui_arena.h"
#include "ui_reactor.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Opaque handle to a reactive side-effect.
 */
typedef struct ui_effect ui_effect_t;

/**
 * @brief Function pointer for a reactive side effect.
 *
 * @param user_data Opaque user context supplied at creation.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_effect_fn)(void *user_data);

/**
 * @brief Optional cleanup disposer callback run before each effect re-execution
 * and on effect destruction.
 *
 * @param user_data Opaque user context supplied at creation.
 * @return UI_ERROR_NONE on success, or an error code.
 */
typedef ui_error_t (*ui_effect_cleanup_fn)(void *user_data);

/**
 * @brief Creates a new reactive side-effect backed by cfc_effect_t.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param effect_fn Non-NULL side-effect function.
 * @param user_data User data passed to effect_fn.
 * @param target_reactor Optional target reactor for marshaled execution (NULL
 * executes inline).
 * @param out_effect Pointer to store the created effect.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_effect_create(
    struct ui_arena *arena, ui_effect_fn effect_fn, void *user_data,
    struct ui_reactor *target_reactor, ui_effect_t **out_effect);

/**
 * @brief Creates a new reactive side-effect with an optional cleanup disposer
 * callback.
 *
 * @param arena Optional arena to allocate from (NULL uses default allocator).
 * @param effect_fn Non-NULL side-effect function.
 * @param cleanup_fn Optional cleanup callback run before re-execution and on
 * destroy (may be NULL).
 * @param user_data User data passed to effect_fn and cleanup_fn.
 * @param target_reactor Optional target reactor for marshaled execution.
 * @param out_effect Pointer to store the created effect.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_effect_create_with_cleanup(
    struct ui_arena *arena, ui_effect_fn effect_fn,
    ui_effect_cleanup_fn cleanup_fn, void *user_data,
    struct ui_reactor *target_reactor, ui_effect_t **out_effect);

/**
 * @brief Destroys the reactive side-effect and invokes any active cleanup
 * callback.
 *
 * @param effect The effect to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_effect_destroy(ui_effect_t *effect);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_EFFECT_H */
