/**
 * @file ui_chart_base.c
 * @brief Implementation of the chart base component.
 */

/* clang-format off */
#include "ui_chart_base.h"
#include "ui_internal_mem.h"
#include "ui_arena.h"
#include "ui_error.h"
#include <stddef.h>
#include <math.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_chart_mock_fail = -1;
int g_chart_signal_destroy_mock_fail = 0;

/**
 * @brief mock_chart_signal_destroy.
 * @param signal Parameter signal.
 * @return Return value.
 */
static ui_error_t mock_chart_signal_destroy(ui_signal_t *signal) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_chart_signal_destroy_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_signal_destroy)(signal));
}
#undef ui_signal_destroy
/** @cond */
#define ui_signal_destroy mock_chart_signal_destroy
/** @endcond */

/**
 * @brief Mock wrapper for ui_arena_alloc.
 * @param arena Arena handle.
 * @param size Allocation size.
 * @param align Alignment.
 * @param out_ptr Output pointer.
 * @return UI_ERROR_NONE or simulated OOM.
 */
static ui_error_t mock_chart_arena_alloc(struct ui_arena *arena, size_t size,
                                         size_t align, void **out_ptr) {
  void *dummy = C_MULTIPLATFORM_MALLOC(1);
  if (!dummy) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  C_MULTIPLATFORM_FREE(dummy);
  return (ui_arena_alloc)(arena, size, align, out_ptr);
}
/** @cond */
#define ui_arena_alloc mock_chart_arena_alloc
/** @endcond */

/**
 * @brief Mock wrapper for ui_signal_create.
 * @param arena Arena handle.
 * @param initial Initial payload.
 * @param type Payload type.
 * @param eq Equality function.
 * @param dtor Destructor function.
 * @param mode Threading mode.
 * @param out_sig Output signal pointer.
 * @return UI_ERROR_NONE or simulated OOM.
 */
static ui_error_t mock_chart_signal_create(
    struct ui_arena *arena, union ui_signal_payload initial,
    enum ui_signal_type type, ui_equality_fn eq, ui_destructor_fn dtor,
    enum ui_signal_mode mode, ui_signal_t **out_sig) {
  void *dummy = C_MULTIPLATFORM_MALLOC(1);
  if (!dummy) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  C_MULTIPLATFORM_FREE(dummy);
  return (ui_signal_create)(arena, initial, type, eq, dtor, mode, out_sig);
}
/** @cond */
#define ui_signal_create mock_chart_signal_create
/** @endcond */
#endif

/**
 * @struct ui_chart_base
 * @brief Internal representation of a chart base component.
 */
struct ui_chart_base {
  struct ui_arena *arena; /**< Arena for internal allocations */
  enum ui_chart_coordinate_system coord_system; /**< Cartesian or Polar */

  struct ui_chart_scale_config x_scale; /**< Primary X (or Angle) scale */
  struct ui_chart_scale_config y_scale; /**< Primary Y (or Radius) scale */

  struct ui_dom_rect draw_bounds; /**< Physical area for drawing data */

  ui_signal_t *topology_signal; /**< Signal fired when scales/bounds change */
};

/**
 * @brief void_equality.
 * @param a Parameter a.
 * @param b Parameter b.
 * @param out_equal Parameter out_equal.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t void_equality(union ui_signal_payload a,
                                union ui_signal_payload b,
                                ui_bool_t *out_equal) {
  *out_equal = (ui_bool_t)((size_t)a.ptr_val ^ (size_t)b.ptr_val);
  *out_equal = UI_FALSE; /* Always trigger */
  return UI_ERROR_NONE;
}

/*
 * @brief ui_chart_base_create.
 * @param arena Parameter arena.
 * @param coord_system Parameter coord_system.
 * @param out_chart Parameter out_chart.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_chart_base_create(struct ui_arena *arena,
                                enum ui_chart_coordinate_system coord_system,
                                struct ui_chart_base **out_chart) {
  ui_error_t rc = UI_ERROR_NONE;
  void *ptr = NULL;
  struct ui_chart_base *chart = NULL;
  union ui_signal_payload initial_payload;

  if (!arena || !out_chart) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_chart_base), 8, &ptr);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  chart = (struct ui_chart_base *)ptr;
  memset(chart, 0, sizeof(*chart));
  chart->arena = arena;
  chart->coord_system = coord_system;

  /* Default bounds and scales */
  chart->draw_bounds.x = 0;
  chart->draw_bounds.y = 0;
  chart->draw_bounds.width = 100;
  chart->draw_bounds.height = 100;

  chart->x_scale.type = UI_CHART_SCALE_LINEAR;
  chart->x_scale.domain_min = 0.0;
  chart->x_scale.domain_max = 1.0;
  chart->x_scale.range_min = 0.0;
  chart->x_scale.range_max = 100.0;

  chart->y_scale.type = UI_CHART_SCALE_LINEAR;
  chart->y_scale.domain_min = 0.0;
  chart->y_scale.domain_max = 1.0;
  chart->y_scale.range_min = 100.0; /* Inverted for Y-down coords usually */
  chart->y_scale.range_max = 0.0;

  memset(&initial_payload, 0, sizeof(initial_payload));
  initial_payload.ptr_val = NULL;
  rc = ui_signal_create(arena, initial_payload, UI_SIGNAL_TYPE_POINTER,
                        void_equality, NULL, UI_SIGNAL_MODE_SINGLE_THREADED,
                        &chart->topology_signal);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  *out_chart = chart;
  return UI_ERROR_NONE;
}

/*
 * @brief ui_chart_base_destroy.
 * @param chart Parameter chart.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_chart_base_destroy(struct ui_chart_base *chart) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!chart)
    return UI_ERROR_INVALID_ARGUMENT;
  if (chart->topology_signal) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_signal_destroy(chart->topology_signal));
    chart->topology_signal = NULL;
  }
  return rc;
}

/*
 * @brief ui_chart_base_set_x_scale.
 * @param chart Parameter chart.
 * @param config Parameter config.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_chart_base_set_x_scale(struct ui_chart_base *chart,
                          const struct ui_chart_scale_config *config) {
  union ui_signal_payload payload;
  if (!chart || !config)
    return UI_ERROR_INVALID_ARGUMENT;

  chart->x_scale = *config;

  payload.ptr_val = NULL;
  return ui_signal_set(chart->topology_signal, payload);
}

/*
 * @brief ui_chart_base_set_y_scale.
 * @param chart Parameter chart.
 * @param config Parameter config.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_chart_base_set_y_scale(struct ui_chart_base *chart,
                          const struct ui_chart_scale_config *config) {
  union ui_signal_payload payload;
  if (!chart || !config)
    return UI_ERROR_INVALID_ARGUMENT;

  chart->y_scale = *config;

  payload.ptr_val = NULL;
  return ui_signal_set(chart->topology_signal, payload);
}

/*
 * @brief ui_chart_base_set_draw_bounds.
 * @param chart Parameter chart.
 * @param bounds Parameter bounds.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_chart_base_set_draw_bounds(struct ui_chart_base *chart,
                                         const struct ui_dom_rect *bounds) {
  union ui_signal_payload payload;
  if (!chart || !bounds)
    return UI_ERROR_INVALID_ARGUMENT;

  chart->draw_bounds = *bounds;

  payload.ptr_val = NULL;
  return ui_signal_set(chart->topology_signal, payload);
}

/**
 * @brief scale_value.
 * @param val Parameter val.
 * @param scale Parameter scale.
 * @param out_val Parameter out_val.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t scale_value(double val,
                              const struct ui_chart_scale_config *scale,
                              double *out_val) {
  double domain_span = scale->domain_max - scale->domain_min;
  double range_span = scale->range_max - scale->range_min;
  double normalized = 0.0;

#ifdef UI_TEST_MOCK_ALLOC
  if (g_chart_mock_fail == 0) {
    g_chart_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_chart_mock_fail > 0)
    g_chart_mock_fail--;
#endif

  if (domain_span == 0.0) {
    *out_val = scale->range_min; /* Avoid div/0 */
    return UI_ERROR_NONE;
  }

  if (scale->type == UI_CHART_SCALE_LOGARITHMIC) {
    /* Basic log mapping. Guard against <= 0 domains in real implementation */
    double log_min = log(scale->domain_min > 0 ? scale->domain_min : 1e-10);
    double log_max = log(scale->domain_max > 0 ? scale->domain_max : 1e-10);
    double log_val = log(val > 0 ? val : 1e-10);
    normalized = (log_val - log_min) / (log_max - log_min);
  } else {
    /* Linear and Time (unix epoch seconds) map the same mathematically */
    normalized = (val - scale->domain_min) / domain_span;
  }

  *out_val = scale->range_min + (normalized * range_span);
  return UI_ERROR_NONE;
}

/**
 * @brief unscale_value.
 * @param pixel Parameter pixel.
 * @param scale Parameter scale.
 * @param out_val Parameter out_val.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t unscale_value(double pixel,
                                const struct ui_chart_scale_config *scale,
                                double *out_val) {
  double domain_span = scale->domain_max - scale->domain_min;
  double range_span = scale->range_max - scale->range_min;
  double normalized = 0.0;

#ifdef UI_TEST_MOCK_ALLOC
  if (g_chart_mock_fail == 0) {
    g_chart_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_chart_mock_fail > 0)
    g_chart_mock_fail--;
#endif

  if (range_span == 0.0) {
    *out_val = scale->domain_min;
    return UI_ERROR_NONE;
  }

  normalized = (pixel - scale->range_min) / range_span;

  if (scale->type == UI_CHART_SCALE_LOGARITHMIC) {
    double log_min = log(scale->domain_min > 0 ? scale->domain_min : 1e-10);
    double log_max = log(scale->domain_max > 0 ? scale->domain_max : 1e-10);
    double log_val = log_min + (normalized * (log_max - log_min));
    *out_val = exp(log_val);
  } else {
    *out_val = scale->domain_min + (normalized * domain_span);
  }
  return UI_ERROR_NONE;
}

/*
 * @brief ui_chart_base_data_to_pixel.
 * @param chart Parameter chart.
 * @param data_x Parameter data_x.
 * @param data_y Parameter data_y.
 * @param out_pixel_point Parameter out_pixel_point.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_chart_base_data_to_pixel(const struct ui_chart_base *chart,
                                       double data_x, double data_y,
                                       struct ui_dom_point *out_pixel_point) {
  if (!chart || !out_pixel_point)
    return UI_ERROR_INVALID_ARGUMENT;

  if (chart->coord_system == UI_CHART_COORDINATE_CARTESIAN) {
    ui_error_t rc;
    out_pixel_point->x = 0.0f;
    rc = scale_value(data_x, &chart->x_scale, &out_pixel_point->x);
    if (rc != UI_ERROR_NONE)
      return rc;
    out_pixel_point->x += chart->draw_bounds.x;
    out_pixel_point->y = 0.0f;
    rc = scale_value(data_y, &chart->y_scale, &out_pixel_point->y);
    if (rc != UI_ERROR_NONE)
      return rc;
    out_pixel_point->y += chart->draw_bounds.y;
  } else if (chart->coord_system == UI_CHART_COORDINATE_POLAR) {
    /* data_x is angle (radians), data_y is radius */
    double cx = chart->draw_bounds.x + chart->draw_bounds.width / 2.0;
    double cy = chart->draw_bounds.y + chart->draw_bounds.height / 2.0;
    double radius = 0.0;
    double angle = 0.0;
    ui_error_t rc;
    rc = scale_value(data_y, &chart->y_scale, &radius);
    if (rc != UI_ERROR_NONE)
      return rc;
    /* In polar, x_scale could map abstract angle (e.g. 0-100%) to 0-2PI */
    rc = scale_value(data_x, &chart->x_scale, &angle);
    if (rc != UI_ERROR_NONE)
      return rc;

    out_pixel_point->x = cx + (radius * cos(angle));
    out_pixel_point->y = cy + (radius * sin(angle));
  }

  out_pixel_point->z = 0.0;
  out_pixel_point->w = 1.0;

  return UI_ERROR_NONE;
}

/*
 * @brief ui_chart_base_pixel_to_data.
 * @param chart Parameter chart.
 * @param pixel_x Parameter pixel_x.
 * @param pixel_y Parameter pixel_y.
 * @param out_data_x Parameter out_data_x.
 * @param out_data_y Parameter out_data_y.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_chart_base_pixel_to_data(const struct ui_chart_base *chart,
                                       double pixel_x, double pixel_y,
                                       double *out_data_x, double *out_data_y) {

  if (!chart || !out_data_x || !out_data_y)
    return UI_ERROR_INVALID_ARGUMENT;

  /* Bounds check */
  if (pixel_x < chart->draw_bounds.x ||
      pixel_x > chart->draw_bounds.x + chart->draw_bounds.width ||
      pixel_y < chart->draw_bounds.y ||
      pixel_y > chart->draw_bounds.y + chart->draw_bounds.height) {
    return UI_ERROR_OUT_OF_BOUNDS;
  }

  if (chart->coord_system == UI_CHART_COORDINATE_CARTESIAN) {
    double rel_x = pixel_x - chart->draw_bounds.x;
    double rel_y = pixel_y - chart->draw_bounds.y;
    ui_error_t rc;
    rc = unscale_value(rel_x, &chart->x_scale, out_data_x);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = unscale_value(rel_y, &chart->y_scale, out_data_y);
    if (rc != UI_ERROR_NONE)
      return rc;
  } else if (chart->coord_system == UI_CHART_COORDINATE_POLAR) {
    double cx = chart->draw_bounds.x + chart->draw_bounds.width / 2.0;
    double cy = chart->draw_bounds.y + chart->draw_bounds.height / 2.0;
    double dx = pixel_x - cx;
    double dy = pixel_y - cy;
    ui_error_t rc;

    double radius = sqrt((dx * dx) + (dy * dy));
    double angle = atan2(dy, dx);
    if (angle < 0)
      angle += 2.0 * 3.14159265358979323846; /* Normalize to 0-2PI */

    rc = unscale_value(radius, &chart->y_scale, out_data_y);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = unscale_value(angle, &chart->x_scale, out_data_x);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  return UI_ERROR_NONE;
}

/*
 * @brief ui_chart_base_get_topology_signal.
 * @param chart Parameter chart.
 * @param out_signal Parameter out_signal.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_chart_base_get_topology_signal(struct ui_chart_base *chart,
                                             ui_signal_t **out_signal) {
  if (!chart || !out_signal)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_signal = chart->topology_signal;
  return UI_ERROR_NONE;
}
