/**
 * @file ui_node_graph_base.c
 * @brief Implementation of the UI node graph component.
 * @details Supports visual programming layouts and flow charts.
 */
/* clang-format off */
#include "ui_node_graph_base.h"
#include "ui_arena.h"
#include "ui_error.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for signal destruction in node graph tests.
 */
int g_node_graph_signal_destroy_mock_fail = 0;
/** @brief Fault-injection flag for matrix initialization in node graph tests.
 */
int g_node_graph_matrix_init_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_dom_matrix_init_identity supporting fault
 * injection.
 * @param matrix Target matrix.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_node_graph_matrix_init(struct ui_dom_matrix *matrix) {
  if (g_node_graph_matrix_init_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_matrix_init_identity)(matrix);
}
#undef ui_dom_matrix_init_identity
/** @cond */
#define ui_dom_matrix_init_identity mock_node_graph_matrix_init
/** @endcond */

/**
 * @brief Mock wrapper for ui_signal_destroy supporting fault injection.
 * @param signal Signal to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_node_graph_signal_destroy(ui_signal_t *signal) {
  ui_error_t rc = (ui_signal_destroy)(signal);
  if (g_node_graph_signal_destroy_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_node_graph_signal_destroy_mock_fail == 2) {
    g_node_graph_signal_destroy_mock_fail = 1;
    return rc;
  }
  return rc;
}
#undef ui_signal_destroy
/** @cond */
#define ui_signal_destroy mock_node_graph_signal_destroy
/** @endcond */
#endif

/** @def UI_NODE_GRAPH_MAX_CONNECTIONS
 * @brief Maximum allowed number of connections in the graph.
 */
#define UI_NODE_GRAPH_MAX_CONNECTIONS 256

/**
 * @struct ui_node_graph_base
 * @brief Core state and camera context for a node graph widget.
 */
struct ui_node_graph_base {
  struct ui_arena *arena; /**< Memory arena for the graph */
  struct ui_node_graph_camera_config
      camera_config; /**< Camera config settings */

  float zoom;                         /**< Current zoom level */
  float pan_x;                        /**< Current pan X translation */
  float pan_y;                        /**< Current pan Y translation */
  struct ui_dom_matrix camera_matrix; /**< Resulting 2D transformation matrix */

  struct ui_node_graph_connection
      connections[UI_NODE_GRAPH_MAX_CONNECTIONS]; /**< Active connections list
                                                   */
  int num_connections;                            /**< Total connection count */

  struct ui_dom_rect current_marquee; /**< Current drag marquee rect */
  ui_bool_t has_marquee;              /**< Indicates if marquee is active */

  ui_signal_t *camera_signal;   /**< Signal for camera updates */
  ui_signal_t *topology_signal; /**< Signal for topology updates */
};

/**
 * @brief Equality check for pointer payloads.
 * @param[in] a First payload.
 * @param[in] b Second payload.
 * @param[out] out_equal True if equal.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t pointer_equality(union ui_signal_payload a,
                                   union ui_signal_payload b,
                                   ui_bool_t *out_equal) {
  *out_equal = (a.ptr_val == b.ptr_val) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Equality check that always returns false (for triggering signals
 * unconditionally).
 * @param[in] a First payload.
 * @param[in] b Second payload.
 * @param[out] out_equal Always set to UI_FALSE.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t void_equality(union ui_signal_payload a,
                                union ui_signal_payload b,
                                ui_bool_t *out_equal) {
  *out_equal = (ui_bool_t)((size_t)a.ptr_val ^ (size_t)b.ptr_val);
  *out_equal = UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief Updates the internal camera matrix based on pan and zoom and triggers
 * its signal.
 * @param[in,out] graph The node graph widget.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t update_camera_matrix(struct ui_node_graph_base *graph) {
  union ui_signal_payload payload;
  ui_error_t rc;

  /* Construct simple 2D transform matrix (scale + translate) */
  rc = ui_dom_matrix_init_identity(&graph->camera_matrix);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  graph->camera_matrix.m11 = graph->zoom;
  graph->camera_matrix.m22 = graph->zoom;
  graph->camera_matrix.m41 = graph->pan_x;
  graph->camera_matrix.m42 = graph->pan_y;

  payload.ptr_val = &graph->camera_matrix;
  return ui_signal_set(graph->camera_signal, payload);
}

/**
 * @brief Creates a new node graph widget.
 * @param[in,out] arena Memory arena.
 * @param[in] camera_config Initial configuration for the camera.
 * @param[out] out_graph Pointer to store the created graph widget.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_node_graph_base_create(
    struct ui_arena *arena,
    const struct ui_node_graph_camera_config *camera_config,
    struct ui_node_graph_base **out_graph) {
  ui_error_t rc = UI_ERROR_NONE;
  void *ptr = NULL;
  struct ui_node_graph_base *graph = NULL;
  union ui_signal_payload initial_payload;

  if (!arena || !camera_config || !out_graph) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_node_graph_base), 8, &ptr);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  memset(ptr, 0, sizeof(struct ui_node_graph_base));

  graph = (struct ui_node_graph_base *)ptr;
  graph->arena = arena;
  graph->camera_config = *camera_config;
  graph->zoom = 1.0f;
  graph->pan_x = 0.0f;
  graph->pan_y = 0.0f;
  graph->num_connections = 0;
  graph->has_marquee = UI_FALSE;
  graph->camera_signal = NULL;
  graph->topology_signal = NULL;

  rc = ui_dom_matrix_init_identity(&graph->camera_matrix);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  memset(&initial_payload, 0, sizeof(initial_payload));
  initial_payload.ptr_val = &graph->camera_matrix;
  rc = ui_signal_create(arena, initial_payload, UI_SIGNAL_TYPE_POINTER,
                        pointer_equality, NULL, UI_SIGNAL_MODE_SINGLE_THREADED,
                        &graph->camera_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  initial_payload.ptr_val = NULL;
  rc = ui_signal_create(arena, initial_payload, UI_SIGNAL_TYPE_POINTER,
                        void_equality, NULL, UI_SIGNAL_MODE_SINGLE_THREADED,
                        &graph->topology_signal);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_graph = graph;
  graph = NULL;

cleanup:
  if (graph) {
    rc = ui_error_coalesce_destroy(rc, ui_node_graph_base_destroy(graph));
  }
  return rc;
}

/**
 * @brief Destroys a node graph widget.
 * @param[in,out] graph The node graph widget to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_node_graph_base_destroy(struct ui_node_graph_base *graph) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!graph) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (graph->camera_signal) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(graph->camera_signal));
    graph->camera_signal = NULL;
  }
  if (graph->topology_signal) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_signal_destroy(graph->topology_signal));
    graph->topology_signal = NULL;
  }
  return rc;
}

/**
 * @brief Pans the camera view.
 * @param[in,out] graph The node graph widget.
 * @param[in] delta_x X pan delta.
 * @param[in] delta_y Y pan delta.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_node_graph_base_pan(struct ui_node_graph_base *graph,
                                  float delta_x, float delta_y) {
  if (!graph)
    return UI_ERROR_INVALID_ARGUMENT;

  graph->pan_x += delta_x;
  graph->pan_y += delta_y;

  /* Apply bounding box constraints if specified */
  if (graph->camera_config.bounds.width > 0 &&
      graph->camera_config.bounds.height > 0) {
    if (graph->pan_x < (float)graph->camera_config.bounds.left)
      graph->pan_x = (float)graph->camera_config.bounds.left;
    if (graph->pan_y < (float)graph->camera_config.bounds.top)
      graph->pan_y = (float)graph->camera_config.bounds.top;
    if (graph->pan_x > (float)graph->camera_config.bounds.right)
      graph->pan_x = (float)graph->camera_config.bounds.right;
    if (graph->pan_y > (float)graph->camera_config.bounds.bottom)
      graph->pan_y = (float)graph->camera_config.bounds.bottom;
  }

  return update_camera_matrix(graph);
}

/**
 * @brief Zooms the camera view, optionally towards a specific focal point.
 * @param[in,out] graph The node graph widget.
 * @param[in] zoom The new zoom level.
 * @param[in] focal_point Optional focal point for the zoom operation.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_node_graph_base_zoom(struct ui_node_graph_base *graph, float zoom,
                                   const struct ui_dom_point *focal_point) {
  float old_zoom;
  float scale_factor;

  if (!graph)
    return UI_ERROR_INVALID_ARGUMENT;

  old_zoom = graph->zoom;

  /* Clamp */
  if (zoom < graph->camera_config.min_zoom)
    zoom = graph->camera_config.min_zoom;
  if (zoom > graph->camera_config.max_zoom)
    zoom = graph->camera_config.max_zoom;

  graph->zoom = zoom;

  if (focal_point && old_zoom != 0.0f) {
    /* Offset pan to zoom towards focal point */
    scale_factor = zoom / old_zoom;
    graph->pan_x = (float)(focal_point->x -
                           (focal_point->x - graph->pan_x) * scale_factor);
    graph->pan_y = (float)(focal_point->y -
                           (focal_point->y - graph->pan_y) * scale_factor);
  }

  return update_camera_matrix(graph);
}

/**
 * @brief Gets the signal for camera transformation updates.
 * @param[in,out] graph The node graph widget.
 * @param[out] out_signal Pointer to store the camera signal.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_node_graph_base_get_camera_signal(struct ui_node_graph_base *graph,
                                     ui_signal_t **out_signal) {
  if (!graph || !out_signal)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_signal = graph->camera_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief Converts screen coordinates to graph coordinates.
 * @param[in] graph The node graph widget.
 * @param[in] screen_point The point in screen space.
 * @param[out] out_graph_point The corresponding point in graph space.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_node_graph_base_screen_to_graph(const struct ui_node_graph_base *graph,
                                   const struct ui_dom_point *screen_point,
                                   struct ui_dom_point *out_graph_point) {
  if (!graph || !screen_point || !out_graph_point)
    return UI_ERROR_INVALID_ARGUMENT;

  if (graph->zoom == 0.0f)
    return UI_ERROR_UNKNOWN;

  /* Inverse translation then inverse scale */
  out_graph_point->x = (screen_point->x - graph->pan_x) / graph->zoom;
  out_graph_point->y = (screen_point->y - graph->pan_y) / graph->zoom;
  out_graph_point->z = screen_point->z;
  out_graph_point->w = screen_point->w;

  return UI_ERROR_NONE;
}

/**
 * @brief Adds a new connection to the node graph.
 * @param[in,out] graph The node graph widget.
 * @param[in] connection The connection structure to add.
 * @return UI_ERROR_NONE on success, or an error if connection limit reached.
 */
ui_error_t ui_node_graph_base_add_connection(
    struct ui_node_graph_base *graph,
    const struct ui_node_graph_connection *connection) {
  union ui_signal_payload payload;

  if (!graph || !connection)
    return UI_ERROR_INVALID_ARGUMENT;

  if (graph->num_connections >= UI_NODE_GRAPH_MAX_CONNECTIONS) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  graph->connections[graph->num_connections++] = *connection;

  payload.ptr_val = NULL;
  return ui_signal_set(graph->topology_signal, payload);
}

/**
 * @brief Sets or updates the active marquee selection rectangle.
 * @param[in,out] graph The node graph widget.
 * @param[in] selection_rect The bounding box for the selection marquee.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_node_graph_base_set_marquee_selection(
    struct ui_node_graph_base *graph,
    const struct ui_dom_rect *selection_rect) {
  union ui_signal_payload payload;

  if (!graph)
    return UI_ERROR_INVALID_ARGUMENT;

  if (selection_rect) {
    graph->current_marquee = *selection_rect;
    graph->has_marquee = UI_TRUE;
  } else {
    graph->has_marquee = UI_FALSE;
  }

  payload.ptr_val = NULL;
  return ui_signal_set(graph->topology_signal, payload);
}

/**
 * @brief Gets the signal emitted when node connections or selections change.
 * @param[in,out] graph The node graph widget.
 * @param[out] out_signal Pointer to store the topology signal.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_node_graph_base_get_topology_signal(struct ui_node_graph_base *graph,
                                       ui_signal_t **out_signal) {
  if (!graph || !out_signal)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_signal = graph->topology_signal;
  return UI_ERROR_NONE;
}
