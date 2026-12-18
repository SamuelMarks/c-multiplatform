/**
 * @file auth_controller.h
 * @brief Route registration, toolbar/form wiring, event routing, and rendering
 * controller for the auth_flow example.
 */
#ifndef AUTH_FLOW_CONTROLLER_H
#define AUTH_FLOW_CONTROLLER_H

/* clang-format off */
#include "ui_error.h"
#include "auth_app_state.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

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

/** @brief Forward declaration of UI input event. */
struct ui_event;

/**
 * @struct app_context
 * @brief Context structure passed to the rendering and event loops.
 */
struct app_context {
  struct app_state state;               /**< Application state */
  struct ui_css_stylesheet *stylesheet; /**< Parsed stylesheet */
  struct ui_layout_node *layout_tree;   /**< Layout tree */
  float window_width;                   /**< Window width */
  float window_height;                  /**< Window height */
  int needs_layout;                     /**< Layout recalculation flag */
};

/**
 * @struct render_context
 * @brief Context structure for pushing a frame to the rendering backend.
 */
struct render_context {
  struct app_context *app_ctx;              /**< Application context */
  struct ui_renderer_backend *renderer;     /**< Renderer backend */
  struct ui_window_backend *window_backend; /**< Window backend */
  struct ui_window *window;                 /**< Window handle */
  struct ui_engine *engine;                 /**< Core UI engine */
};

/**
 * @brief Initializes core services, routes, toolbar DOM, and initial route.
 * @param app_ctx Application context to initialize.
 * @param out_actions_container Output receiving toolbar actions container node.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
ui_error_t
auth_controller_init_routes_and_dom(struct app_context *app_ctx,
                                    struct ui_dom_node **out_actions_container);

/**
 * @brief Iterates the application tree passing events to active UI components.
 * @param ctx The application context.
 * @param event The generic input event from the OS window.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t auth_controller_route_event(struct app_context *ctx,
                                       struct ui_event *event);

/**
 * @brief Primary rendering pipeline function called per frame.
 * @param rctx The renderer context enclosing state and handles.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t auth_controller_do_render(struct render_context *rctx);

/**
 * @brief OS Window callback notifying the engine of a viewport dimension
 * change.
 * @param user_data Renderer context.
 * @param width New pixel width.
 * @param height New pixel height.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t auth_controller_on_resize(void *user_data, int width, int height);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* AUTH_FLOW_CONTROLLER_H */
