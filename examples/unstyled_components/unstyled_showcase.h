/**
 * @file unstyled_showcase.h
 * @brief Component showcase state, DOM construction, and frame rendering for
 * the unstyled components example.
 */
#ifndef UNSTYLED_SHOWCASE_H
#define UNSTYLED_SHOWCASE_H

/* clang-format off */
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Forward declaration of DOM node. */
struct ui_dom_node;

/** @brief Forward declaration of base button widget. */
struct ui_button_base;

/** @brief Forward declaration of parsed CSS stylesheet. */
struct ui_css_stylesheet;

/** @brief Forward declaration of computed layout node. */
struct ui_layout_node;

/** @brief Forward declaration of renderer backend. */
struct ui_renderer_backend;

/** @brief Forward declaration of window backend. */
struct ui_window_backend;

/** @brief Forward declaration of native window handle. */
struct ui_window;

/** @brief Forward declaration of core UI engine. */
struct ui_engine;

/**
 * @struct app_state
 * @brief State elements of the unstyled component application.
 */
struct app_state {
  struct ui_dom_node *root;         /**< Root DOM node */
  struct ui_dom_node *toolbar;      /**< Toolbar container node */
  struct ui_dom_node *status_text;  /**< Status text node */
  struct ui_button_base *btn_theme; /**< Theme switch button */
  struct ui_button_base *btn_lang;  /**< Language switch button */
  int is_dark;                      /**< Theme dark mode flag */
  int lang_idx;                     /**< Selected language index */
};

/**
 * @struct app_context
 * @brief Application aggregate context.
 */
struct app_context {
  struct app_state state;               /**< Application state */
  struct ui_css_stylesheet *stylesheet; /**< Parsed stylesheet */
  struct ui_layout_node *layout_tree;   /**< Computed layout tree */
  float window_width;                   /**< Window width */
  float window_height;                  /**< Window height */
  int needs_layout;                     /**< Needs layout recalculation flag */
};

/**
 * @struct render_context
 * @brief Aggregated context for rendering pipeline.
 */
struct render_context {
  struct app_context *app_ctx;              /**< Application context */
  struct ui_renderer_backend *renderer;     /**< Renderer backend */
  struct ui_window_backend *window_backend; /**< Window backend */
  struct ui_window *window;                 /**< Native window handle */
  struct ui_engine *engine;                 /**< Core UI engine */
};

/**
 * @brief Updates the DOM nodes and attributes to reflect state changes.
 * @param ctx Pointer to application context.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t unstyled_showcase_update_ui(struct app_context *ctx);

/**
 * @brief Builds the toolbar showcase DOM, buttons, and stylesheet.
 * @param app_ctx Pointer to application context.
 * @param out_host_theme Output receiving theme button host DOM node.
 * @param out_host_lang Output receiving language button host DOM node.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t unstyled_showcase_build_dom(struct app_context *app_ctx,
                                       struct ui_dom_node **out_host_theme,
                                       struct ui_dom_node **out_host_lang);

/**
 * @brief Solves layout and renders the current frame.
 * @param rctx Pointer to render context.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t unstyled_showcase_do_render(struct render_context *rctx);

/**
 * @brief Window resize event callback.
 * @param user_data Pointer to render context.
 * @param width New window width.
 * @param height New window height.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t unstyled_showcase_on_resize(void *user_data, int width, int height);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UNSTYLED_SHOWCASE_H */
