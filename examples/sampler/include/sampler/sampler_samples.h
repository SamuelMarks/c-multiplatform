/**
 * @file sampler_samples.h
 * @brief Declarations for interactive Compose Material Catalog samples.
 */

#ifndef SAMPLER_SAMPLES_H
#define SAMPLER_SAMPLES_H

/* clang-format off */
#include "sampler/sampler_models.h"
#include "ui_dom_node.h"
#include "ui_engine.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Mounts the Material 3 filled button interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t sample_filled_button(struct ui_engine *engine,
                                            struct ui_dom_node *container);

/**
 * @brief Mounts the Material 3 elevated button interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t sample_elevated_button(struct ui_engine *engine,
                                              struct ui_dom_node *container);

/**
 * @brief Mounts the Material 3 filled tonal button interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t
sample_filled_tonal_button(struct ui_engine *engine,
                           struct ui_dom_node *container);

/**
 * @brief Mounts the Material 3 outlined button interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t sample_outlined_button(struct ui_engine *engine,
                                              struct ui_dom_node *container);

/**
 * @brief Mounts the Material 3 text button interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t sample_text_button(struct ui_engine *engine,
                                          struct ui_dom_node *container);

/**
 * @brief Mounts the Material 3 button-with-icon interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t sample_button_with_icon(struct ui_engine *engine,
                                               struct ui_dom_node *container);

/**
 * @brief Mounts the Material 3 animated-shape button interactive sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t
sample_button_animated_shape(struct ui_engine *engine,
                             struct ui_dom_node *container);

/**
 * @brief Mounts the placeholder stub interactive sample container.
 * @param engine UI engine instance.
 * @param container Parent DOM container receiving the sample view.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
extern sampler_error_t sample_stub_create(struct ui_engine *engine,
                                          struct ui_dom_node *container);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SAMPLER_SAMPLES_H */
