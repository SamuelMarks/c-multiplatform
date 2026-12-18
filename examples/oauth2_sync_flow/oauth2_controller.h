/**
 * @file oauth2_controller.h
 * @brief Route registration, hit-test click dispatch, demo sequencer, and
 * layout rendering controller for the OAuth2 sync flow example.
 */

#ifndef OAUTH2_CONTROLLER_H
#define OAUTH2_CONTROLLER_H

/* clang-format off */
#include <stddef.h>
#include "ui_error.h"
#include "app_state.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Forward declaration of DOM node. */
struct ui_dom_node;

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

/**
 * @struct oauth2_render_context
 * @brief Context passed to window resize callback for live re-rendering.
 */
struct oauth2_render_context {
  float *window_width;                  /**< Pointer to window width */
  float *window_height;                 /**< Pointer to window height */
  int *needs_layout;                    /**< Pointer to needs_layout flag */
  struct ui_dom_node *root;             /**< Root DOM node */
  struct ui_css_stylesheet *stylesheet; /**< Active stylesheet */
  struct ui_layout_node **layout_tree;  /**< Pointer to layout tree pointer */
  struct ui_renderer_backend *renderer; /**< Active renderer backend */
  struct ui_window_backend *backend;    /**< Active window backend */
  struct ui_window *window;             /**< Active window */
};

/**
 * @brief Constructs CSS string from part array.
 * @param buffer Output character buffer.
 * @param buffer_size Size of output buffer.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t oauth2_ctrl_build_app_css(char *buffer, size_t buffer_size);

/**
 * @brief Registers application navigation endpoints on the router.
 * @param router Pointer to router instance.
 * @param state Pointer to application state coordinator.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t oauth2_ctrl_setup_routes(struct ui_router *router,
                                    struct app_state *state);

/**
 * @brief Cleanup wrapper detaching all child DOM nodes from `parent`.
 * @param parent Container node to clear.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t oauth2_ctrl_clear_dom_children_destroy(struct ui_dom_node *parent);

/**
 * @brief Mounts the active view from the router into the outlet container.
 * @param router Active router instance.
 * @param outlet Target outlet DOM node.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t oauth2_ctrl_mount_active_route_view(struct ui_router *router,
                                               struct ui_dom_node *outlet);

/**
 * @brief Traverses layout tree to render colored boxes and borders for UI
 * components.
 * @param renderer Rendering backend.
 * @param node Layout node to draw.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t oauth2_ctrl_draw_layout_node(struct ui_renderer_backend *renderer,
                                        struct ui_layout_node *node);

/**
 * @brief Conditionally saves a screenshot to disk if UI_SCREENSHOT_PATH is set.
 * @param renderer Pointer to renderer backend.
 * @param width Window width.
 * @param height Window height.
 * @return UI_ERROR_NONE on success or if unconfigured, or an error code on
 * failure.
 */
ui_error_t
oauth2_ctrl_maybe_save_screenshot(struct ui_renderer_backend *renderer,
                                  int width, int height);

/**
 * @brief Handles user click events on interactive UI controls.
 * @param state Pointer to application state.
 * @param router Router instance.
 * @param outlet Outlet container node.
 * @param layout_root Layout root node.
 * @param x Mouse X coordinate.
 * @param y Mouse Y coordinate.
 * @param out_needs_layout Pointer to receive flag if layout must be updated.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t oauth2_ctrl_handle_click(struct app_state *state,
                                    struct ui_router *router,
                                    struct ui_dom_node *outlet,
                                    struct ui_layout_node *layout_root, float x,
                                    float y, int *out_needs_layout);

/**
 * @brief Advances automated non-CI demo interactions at scripted frame counts.
 * @param state Pointer to application state.
 * @param router Router instance.
 * @param router_outlet Outlet container node.
 * @param demo_frame Current demo frame index.
 * @param out_needs_layout Pointer to receive flag if layout must be updated.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t oauth2_ctrl_step_demo(struct app_state *state,
                                 struct ui_router *router,
                                 struct ui_dom_node *router_outlet,
                                 int demo_frame, int *out_needs_layout);

/**
 * @brief Window resize callback for live re-rendering during window drag.
 * @param user_data Pointer to oauth2_render_context.
 * @param width New window width.
 * @param height New window height.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t oauth2_on_resize_callback(void *user_data, int width, int height);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* OAUTH2_CONTROLLER_H */
