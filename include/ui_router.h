/**
 * @file ui_router.h
 * @brief Screen navigation router, deep-link matcher, route guards, reactive
 * route signals, and HTML5 History bridge backed by c-frontend-core
 * (cfc/router.h).
 */

#ifndef UI_ROUTER_H
#define UI_ROUTER_H

/* clang-format off */
#include <stddef.h>
#include "cfc/router.h"
#include "ui_component.h"
#include "ui_error.h"
#include "ui_signal.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Opaque handle representing a navigation router. */
struct ui_router;

/** @brief Opaque handle representing an incoming route request. */
struct ui_route_request;

/** @brief Forward declaration of unified UI event structure. */
struct ui_event;

/**
 * @enum ui_route_guard_action
 * @brief Route guard decision enumerator.
 */
enum ui_route_guard_action {
  UI_ROUTE_GUARD_ALLOW = 0,   /**< Allow the navigation transition. */
  UI_ROUTE_GUARD_BLOCK = 1,   /**< Block transition (UI_ERROR_GUARD_BLOCKED). */
  UI_ROUTE_GUARD_REDIRECT = 2 /**< Redirect transition to redirect_buf. */
};

/**
 * @brief Callback function to instantiate a screen component for a matched
 * route.
 *
 * @param req The route request containing path, params, queries, fragment, and
 * state.
 * @param user_data User data provided during route registration.
 * @param out_screen Output pointer for the created screen component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_route_factory_t)(const struct ui_route_request *req,
                                         void *user_data,
                                         struct ui_component **out_screen);

/**
 * @brief Route guard callback evaluating whether a navigation transition may
 * proceed.
 *
 * @param from_path Current active normalized path ("" if stack is empty).
 * @param to_path Candidate target normalized path.
 * @param user_data Opaque user pointer registered with the guard.
 * @param out_action Output guard decision.
 * @param redirect_buf Writable redirect URI buffer when redirecting.
 * @param redirect_buf_cap Capacity in bytes of redirect_buf.
 * @return UI_ERROR_NONE on success, or an error code aborting navigation.
 */
typedef ui_error_t (*ui_route_guard_fn)(const char *from_path,
                                        const char *to_path, void *user_data,
                                        enum ui_route_guard_action *out_action,
                                        char *redirect_buf,
                                        size_t redirect_buf_cap);

/**
 * @brief Gets a percent-decoded path parameter (e.g. from "/settings/:id") by
 * name.
 *
 * @param req The route request.
 * @param param_name The name of the parameter (e.g. "id").
 * @param out_param Pointer to receive the parameter value, or NULL if not
 * found.
 * @return UI_ERROR_NONE on success (setting *out_param = NULL if absent), or
 * UI_ERROR_INVALID_ARGUMENT if any argument is NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_route_request_get_param(const struct ui_route_request *req,
                           const char *param_name, const char **out_param);

/**
 * @brief Gets a percent-decoded query string parameter (e.g. from "?tab=2") by
 * name.
 *
 * @param req The route request.
 * @param query_name The name of the query parameter (e.g. "tab").
 * @param out_query Pointer to receive the query value, or NULL if not found.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if not present, or
 * UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_route_request_get_query(const struct ui_route_request *req,
                           const char *query_name, const char **out_query);

/**
 * @brief Gets the normalized path string that was requested (excluding query
 * and fragment).
 *
 * @param req The route request.
 * @param out_path Pointer to receive the path string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_route_request_get_path(
    const struct ui_route_request *req, const char **out_path);

/**
 * @brief Gets the percent-decoded URL fragment (without '#') from a route
 * request.
 *
 * @param req The route request.
 * @param out_fragment Pointer to receive the fragment string ("" if none).
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_route_request_get_fragment(
    const struct ui_route_request *req, const char **out_fragment);

/**
 * @brief Gets the custom state pointer passed during navigation.
 *
 * @param req The route request.
 * @param out_state Pointer to receive the state, or NULL if none.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_route_request_get_state(
    const struct ui_route_request *req, void **out_state);

/**
 * @brief Creates a new screen manager (router) navigation stack.
 *
 * @param out_router Pointer to receive the allocated router.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_create(struct ui_router **out_router);

/**
 * @brief Destroys a router and all screens in its stack.
 *
 * @param router The router to destroy (NULL is a safe no-op).
 * @return UI_ERROR_NONE on success, or percolated component destroy error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_destroy(struct ui_router *router);

/**
 * @brief Registers a route pattern mapping to a screen factory.
 *
 * @param router The router instance.
 * @param pattern The route pattern (e.g., "/settings/profile/:id" or wildcard).
 * @param factory The factory function to build the screen.
 * @param user_data Opaque data passed to the factory.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_add_route(struct ui_router *router, const char *pattern,
                    ui_route_factory_t factory, void *user_data);

/**
 * @brief Registers a can-activate route guard evaluated before entering target
 * routes.
 *
 * @param router The router instance.
 * @param guard_fn Non-NULL guard callback.
 * @param user_data Opaque data passed to guard_fn.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_router_add_can_activate_guard(
    struct ui_router *router, ui_route_guard_fn guard_fn, void *user_data);

/**
 * @brief Registers a can-deactivate route guard evaluated before leaving the
 * active route.
 *
 * @param router The router instance.
 * @param guard_fn Non-NULL guard callback.
 * @param user_data Opaque data passed to guard_fn.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_router_add_can_deactivate_guard(
    struct ui_router *router, ui_route_guard_fn guard_fn, void *user_data);

/**
 * @brief Navigates to a specific URL by matching it against registered routes
 * and pushing the resulting screen.
 *
 * @param router The router instance.
 * @param path The URL path to navigate to (e.g., "/settings/profile/123").
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if no matching route is
 * found, UI_ERROR_GUARD_BLOCKED if blocked, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_navigate(struct ui_router *router, const char *path);

/**
 * @brief Navigates to a specific URL with an optional state payload.
 *
 * @param router The router instance.
 * @param path The URL path to navigate to.
 * @param state Opaque user state (e.g. form group pointer).
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if no matching route is
 * found, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_router_navigate_with_state(
    struct ui_router *router, const char *path, void *state);

/**
 * @brief Pushes a prebuilt screen component onto the navigation stack.
 *
 * @param router The router.
 * @param screen The non-NULL screen component to push.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_push(struct ui_router *router, struct ui_component *screen);

/**
 * @brief Pops the top screen from the navigation stack.
 *
 * @param router The router.
 * @return UI_ERROR_NONE on success, UI_ERROR_QUEUE_EMPTY if the stack is empty.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_pop(struct ui_router *router);

/**
 * @brief Navigates one step backward in retained history (requires depth >= 2).
 *
 * @param router The router.
 * @return UI_ERROR_NONE on success, UI_ERROR_QUEUE_EMPTY if no previous entry.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_back(struct ui_router *router);

/**
 * @brief Navigates one step forward in retained forward history.
 *
 * @param router The router.
 * @return UI_ERROR_NONE on success, UI_ERROR_QUEUE_EMPTY if no forward entry.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_forward(struct ui_router *router);

/**
 * @brief Replaces the current top screen with a new screen component.
 *
 * @param router The router.
 * @param screen The new non-NULL screen component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_replace(struct ui_router *router, struct ui_component *screen);

/**
 * @brief Gets the current top screen from the navigation stack.
 *
 * @param router The router.
 * @param out_current Pointer to receive the current screen component, or NULL
 * if the stack is empty.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if empty.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_router_get_current(
    struct ui_router *router, struct ui_component **out_current);

/**
 * @brief Gets the current active normalized path from the navigation stack.
 *
 * @param router The router.
 * @param out_path Pointer to receive the current normalized path, or NULL if
 * empty.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND if empty.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_router_get_current_path(
    const struct ui_router *router, const char **out_path);

/**
 * @brief Gets the active back-stack depth (0 when empty).
 *
 * @param router The router.
 * @param out_depth Pointer to receive the active stack depth.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_get_stack_depth(const struct ui_router *router, size_t *out_depth);

/**
 * @brief Processes an OS event, automatically dispatching deep-link URIs.
 *
 * @param router The router instance.
 * @param event The event to process.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_process_event(struct ui_router *router, const struct ui_event *event);

/**
 * @brief Installs OS-level integration for the router (e.g., HTML5 History API
 * for Emscripten).
 *
 * @param router The router instance.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_router_install_os_hooks(struct ui_router *router);

/**
 * @brief Retrieves the underlying cfc_router_t handle for direct interop (e.g.
 * binding predictive-back gestures or observing reactive route signals).
 *
 * @param router Non-NULL router instance.
 * @param out_cfc_router Non-NULL output pointer receiving borrowed handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_router_get_cfc(
    const struct ui_router *router, cfc_router_t **out_cfc_router);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_ROUTER_H */
