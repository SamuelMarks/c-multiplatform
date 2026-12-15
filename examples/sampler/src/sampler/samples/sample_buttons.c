/**
 * @file sample_buttons.c
 * @brief Implementations of interactive button samples.
 */

/* clang-format off */
#include "sampler/sampler_samples.h"
#include "material3/md3_button.h"
#include "ui_dom_node.h"
#include "ui_button_base.h"
#include <stddef.h>
/* clang-format on */

/**
 * @brief Maps a UI engine error code to a sampler error code.
 *
 * @param u_rc UI engine error code.
 * @param fallback Fallback sampler error code.
 * @return Mapped sampler error code.
 */
static sampler_error_t sampler_from_ui_error(ui_error_t u_rc,
                                             sampler_error_t fallback) {
  if (u_rc == UI_ERROR_NONE) {
    return SAMPLER_SUCCESS;
  }
  return (u_rc == UI_ERROR_OUT_OF_MEMORY) ? SAMPLER_ERROR_OUT_OF_MEMORY
                                          : fallback;
}

/**
 * @brief Creates a Material 3 button and appends its root node to a container.
 *
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @param variant Material 3 button variant.
 * @param label Button label text.
 * @param icon Optional leading icon name.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t create_and_append_button(struct ui_engine *engine,
                                                struct ui_dom_node *container,
                                                enum md3_button_variant variant,
                                                const char *label,
                                                const char *icon) {
  struct md3_button *btn = NULL;
  struct ui_button_base *base = NULL;
  struct ui_component *comp = NULL;
  struct ui_dom_node *root = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  rc = sampler_from_ui_error(md3_button_create(engine, variant, &btn),
                             SAMPLER_ERROR_OUT_OF_MEMORY);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  rc = sampler_from_ui_error(md3_button_set_text(btn, label),
                             SAMPLER_ERROR_STYLE_PROP_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  if (icon != NULL) {
    rc = sampler_from_ui_error(md3_button_set_icon(btn, icon),
                               SAMPLER_ERROR_STYLE_PROP_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
  }

  rc = sampler_from_ui_error(md3_button_get_base(btn, &base),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  if (base != NULL) {
    rc = sampler_from_ui_error(ui_button_base_get_component(base, &comp),
                               SAMPLER_ERROR_DOM_ATTACH_FAILED);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    if (comp != NULL) {
      root = comp->shadow_root;
    }
  }

  if (root == NULL) {
    rc = SAMPLER_ERROR_DOM_ATTACH_FAILED;
    goto cleanup;
  }

  rc = sampler_from_ui_error(ui_dom_node_append_child(container, root),
                             SAMPLER_ERROR_DOM_ATTACH_FAILED);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }
  comp->shadow_root = NULL;

cleanup:
  if (btn != NULL) {
    rc = sampler_error_coalesce_ui_destroy(rc, md3_button_destroy(btn),
                                           SAMPLER_ERROR_DOM_ATTACH_FAILED);
  }
  return rc;
}

/**
 * @brief Renders the Filled Button sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_filled_button(struct ui_engine *engine,
                                     struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_FILLED,
                                  "Filled", NULL);
}

/**
 * @brief Renders the Elevated Button sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_elevated_button(struct ui_engine *engine,
                                       struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_ELEVATED,
                                  "Elevated", NULL);
}

/**
 * @brief Renders the Filled Tonal Button sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_filled_tonal_button(struct ui_engine *engine,
                                           struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_FILLED_TONAL,
                                  "Tonal", NULL);
}

/**
 * @brief Renders the Outlined Button sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_outlined_button(struct ui_engine *engine,
                                       struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_OUTLINED,
                                  "Outlined", NULL);
}

/**
 * @brief Renders the Text Button sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_text_button(struct ui_engine *engine,
                                   struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_TEXT, "Text",
                                  NULL);
}

/**
 * @brief Renders the Button with Icon sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_button_with_icon(struct ui_engine *engine,
                                        struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_FILLED,
                                  "Icon Button", "add");
}

/**
 * @brief Renders the Animated Shape Button sample.
 * @param engine UI engine instance.
 * @param container Parent DOM container node.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t sample_button_animated_shape(struct ui_engine *engine,
                                             struct ui_dom_node *container) {
  return create_and_append_button(engine, container, MD3_BUTTON_FILLED,
                                  "Animated Shape", NULL);
}
