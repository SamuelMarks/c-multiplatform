/**
 * @file ui_meter_base.c
 * @brief Base meter component implementation.
 */
/* clang-format off */
#include "ui_meter_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for meter unit tests. */
int g_meter_mock_fail = 0;
/** @brief 1-based attribute call index to fail during meter tests. */
int g_meter_attr_fail_idx = 0;
/** @brief Running attribute call counter for fault injection. */
static int g_meter_attr_counter = 0;

/**
 * @brief Mock wrapper for ui_dom_node_set_tag_name supporting fault injection.
 *
 * @param node DOM node.
 * @param tag Tag name string.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_meter_dom_node_set_tag_name(struct ui_dom_node *node,
                                                   const char *tag) {
  if (g_meter_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_set_tag_name)(node, tag);
}
#undef ui_dom_node_set_tag_name
/** @cond */
#define ui_dom_node_set_tag_name mock_meter_dom_node_set_tag_name
/** @endcond */

/**
 * @brief Mock wrapper for ui_dom_node_set_attribute supporting fault injection.
 *
 * @param node DOM node.
 * @param k Attribute key.
 * @param v Attribute value.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_meter_dom_node_set_attribute(struct ui_dom_node *node,
                                                    const char *k,
                                                    const char *v) {
  if (g_meter_attr_fail_idx > 0) {
    g_meter_attr_counter++;
    if (g_meter_attr_counter == g_meter_attr_fail_idx) {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_dom_node_set_attribute)(node, k, v);
}
#undef ui_dom_node_set_attribute
/** @cond */
#define ui_dom_node_set_attribute mock_meter_dom_node_set_attribute
/** @endcond */
#endif

/**
 * @brief Destroys a base meter component.
 *
 * @param meter The meter component to destroy.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_meter_base_destroy(struct ui_meter_base *meter) {
  if (!meter) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  meter->value_signal = NULL;
  return ui_component_destroy(&meter->base);
}

/**
 * @brief Creates a new base meter component.
 *
 * @param out_meter Pointer to output the initialized meter.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_meter_base_create(struct ui_meter_base **out_meter) {
  struct ui_meter_base *meter = NULL;
  struct ui_component *base_comp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_meter) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#ifdef UI_TEST_MOCK_ALLOC
  g_meter_attr_counter = 0;
#endif

  rc = ui_component_create(&base_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  meter = (struct ui_meter_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_meter_base));
  if (!meter) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  memset(meter, 0, sizeof(*meter));

  meter->base = *base_comp;
  C_MULTIPLATFORM_FREE(base_comp);
  base_comp = NULL;

  meter->value = 0.0f;
  meter->min_val = 0.0f;
  meter->max_val = 1.0f;
  meter->low_val = 0.0f;
  meter->high_val = 1.0f;
  meter->optimum_val = 0.5f;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &meter->base.shadow_root);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(meter->base.shadow_root, "ui-meter");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(meter->base.shadow_root, "role", "meter");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_attribute(meter->base.shadow_root, "aria-valuemin", "0");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_attribute(meter->base.shadow_root, "aria-valuemax", "1");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_attribute(meter->base.shadow_root, "aria-valuenow", "0");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_meter = meter;
  meter = NULL;

cleanup:
  if (base_comp) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(base_comp));
  }
  if (meter) {
    rc = ui_error_coalesce_destroy(rc, ui_meter_base_destroy(meter));
  }
  return rc;
}

/**
 * @brief Synchronizes meter attributes onto its shadow root DOM node.
 *
 * @param meter Meter component.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t update_meter_attributes(struct ui_meter_base *meter) {
  char buf[32];
  ui_error_t err = UI_ERROR_NONE;

#ifdef UI_TEST_MOCK_ALLOC
  g_meter_attr_counter = 0;
#endif

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%f", meter->value);
#else
  sprintf(buf, "%f", meter->value);
#endif
  err =
      ui_dom_node_set_attribute(meter->base.shadow_root, "aria-valuenow", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(meter->base.shadow_root, "value", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%f", meter->min_val);
#else
  sprintf(buf, "%f", meter->min_val);
#endif
  err =
      ui_dom_node_set_attribute(meter->base.shadow_root, "aria-valuemin", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(meter->base.shadow_root, "min", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%f", meter->max_val);
#else
  sprintf(buf, "%f", meter->max_val);
#endif
  err =
      ui_dom_node_set_attribute(meter->base.shadow_root, "aria-valuemax", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(meter->base.shadow_root, "max", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%f", meter->low_val);
#else
  sprintf(buf, "%f", meter->low_val);
#endif
  err = ui_dom_node_set_attribute(meter->base.shadow_root, "low", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%f", meter->high_val);
#else
  sprintf(buf, "%f", meter->high_val);
#endif
  err = ui_dom_node_set_attribute(meter->base.shadow_root, "high", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }

#if defined(_MSC_VER)
  sprintf_s(buf, sizeof(buf), "%f", meter->optimum_val);
#else
  sprintf(buf, "%f", meter->optimum_val);
#endif
  err = ui_dom_node_set_attribute(meter->base.shadow_root, "optimum", buf);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the current value of the meter.
 *
 * @param meter The meter component.
 * @param value The value.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_meter_base_set_value(struct ui_meter_base *meter, float value) {
  if (!meter) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  meter->value = value;
  return update_meter_attributes(meter);
}

/**
 * @brief Sets the minimum and maximum boundaries of the meter.
 *
 * @param meter The meter component.
 * @param min_val The minimum value.
 * @param max_val The maximum value.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_meter_base_set_bounds(struct ui_meter_base *meter, float min_val,
                                    float max_val) {
  if (!meter) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  meter->min_val = min_val;
  meter->max_val = max_val;
  return update_meter_attributes(meter);
}

/**
 * @brief Sets the gauge thresholds for low, high, and optimum ranges.
 *
 * @param meter The meter component.
 * @param low_val The low threshold.
 * @param high_val The high threshold.
 * @param optimum_val The optimum value.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_meter_base_set_thresholds(struct ui_meter_base *meter,
                                        float low_val, float high_val,
                                        float optimum_val) {
  if (!meter) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  meter->low_val = low_val;
  meter->high_val = high_val;
  meter->optimum_val = optimum_val;
  return update_meter_attributes(meter);
}

/**
 * @brief Binds the value property.
 *
 * @param widget The widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_meter_base_bind_value(struct ui_meter_base *widget,
                                    struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->value_signal = signal;
  return UI_ERROR_NONE;
}
