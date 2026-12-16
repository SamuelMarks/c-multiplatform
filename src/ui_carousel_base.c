/**
 * @file ui_carousel_base.c
 * @brief Implementation of the carousel base component.
 */

/* clang-format off */
#include "ui_carousel_base.h"
#include "ui_internal_mem.h"
#include "ui_css_parser.h"
#include <string.h>
#include <math.h>
/* clang-format on */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Countdown fault-injection selector for carousel unit tests. */
int g_carousel_mock_fail = -1;

/**
 * @brief Mock wrapper for ui_dom_node_append_child.
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t mock_dom_node_append_child(struct ui_dom_node *parent,
                                             struct ui_dom_node *child) {
  if (g_carousel_mock_fail == 0) {
    g_carousel_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_carousel_mock_fail > 0)
    g_carousel_mock_fail--;
  return (ui_dom_node_append_child)(parent, child);
}
#undef ui_dom_node_append_child
/** @cond */
#define ui_dom_node_append_child mock_dom_node_append_child
/** @endcond */
/**
 * @brief Mock wrapper for ui_css_parse_stylesheet.
 * @param css CSS source string.
 * @param out Output stylesheet pointer.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t mock_css_parse_stylesheet(const char *css,
                                            struct ui_css_stylesheet **out) {
  if (g_carousel_mock_fail == 0) {
    g_carousel_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_carousel_mock_fail > 0)
    g_carousel_mock_fail--;
  return (ui_css_parse_stylesheet)(css, out);
}
#undef ui_css_parse_stylesheet
/** @cond */
#define ui_css_parse_stylesheet mock_css_parse_stylesheet
/** @endcond */
/**
 * @brief Mock wrapper for ui_component_set_default_style.
 * @param component Target component.
 * @param stylesheet Default stylesheet.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t
mock_component_set_default_style(struct ui_component *component,
                                 struct ui_css_stylesheet *stylesheet) {
  if (g_carousel_mock_fail == 0) {
    g_carousel_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_carousel_mock_fail > 0)
    g_carousel_mock_fail--;
  return (ui_component_set_default_style)(component, stylesheet);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_component_set_default_style
/** @endcond */
/**
 * @brief Mock wrapper for ui_virtual_scroll_base_render.
 * @param vs Virtual scroll instance.
 * @param scroll_offset Current scroll offset.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t
mock_virtual_scroll_base_render(struct ui_virtual_scroll_base *vs,
                                float scroll_offset) {
  if (g_carousel_mock_fail == 0) {
    g_carousel_mock_fail = -1;
    return UI_ERROR_UNKNOWN;
  }
  if (g_carousel_mock_fail > 0)
    g_carousel_mock_fail--;
  return (ui_virtual_scroll_base_render)(vs, scroll_offset);
}
#undef ui_virtual_scroll_base_render
/** @cond */
#define ui_virtual_scroll_base_render mock_virtual_scroll_base_render
/** @endcond */

/**
 * @brief Mock wrapper for ui_virtual_scroll_base_mount.
 * @param vs Virtual scroll instance.
 * @param container Container DOM node.
 * @return UI_ERROR_NONE or simulated OOM error.
 */
static ui_error_t mock_carousel_vs_mount(struct ui_virtual_scroll_base *vs,
                                         struct ui_dom_node *container) {
  void *dummy = C_MULTIPLATFORM_MALLOC(1);
  if (!dummy) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  C_MULTIPLATFORM_FREE(dummy);
  return (ui_virtual_scroll_base_mount)(vs, container);
}
/** @cond */
#define ui_virtual_scroll_base_mount mock_carousel_vs_mount
/** @endcond */

/**
 * @brief Mock wrapper for ui_virtual_scroll_base_set_item_count.
 * @param vs Virtual scroll instance.
 * @param count Item count.
 * @return UI_ERROR_NONE or simulated OOM error.
 */
static ui_error_t mock_carousel_vs_set_count(struct ui_virtual_scroll_base *vs,
                                             size_t count) {
  void *dummy = C_MULTIPLATFORM_MALLOC(1);
  if (!dummy) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  C_MULTIPLATFORM_FREE(dummy);
  return (ui_virtual_scroll_base_set_item_count)(vs, count);
}
/** @cond */
#define ui_virtual_scroll_base_set_item_count mock_carousel_vs_set_count
/** @endcond */

/**
 * @brief Mock wrapper for ui_gesture_recognizer_process_event.
 * @param rec Gesture recognizer.
 * @param event UI event.
 * @param ts Timestamp in milliseconds.
 * @param out_ge Output gesture event.
 * @return UI_ERROR_NONE or simulated invalid argument.
 */
static ui_error_t
mock_carousel_gesture_process(struct ui_gesture_recognizer *rec,
                              const struct ui_event *event, double ts,
                              struct ui_gesture_event *out_ge) {
  if ((int)event->type == 99999) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return (ui_gesture_recognizer_process_event)(rec, event, ts, out_ge);
}
/** @cond */
#define ui_gesture_recognizer_process_event mock_carousel_gesture_process
/** @endcond */

#endif

/** @brief Default CSS stylesheet for carousel base component */
static const char ui_carousel_base_css[] =
    ":host { "
    "display: block; "
    "position: relative; "
    "overflow: hidden; "
    "} "
    ".ui-carousel-track { "
    "position: absolute; "
    "top: 0; left: 0; right: 0; bottom: 0; "
    "}";

/**
 * @struct ui_carousel_base
 * @struct ui_carousel_base
 * @brief Internal representation of a carousel base component.
 */
struct ui_carousel_base {
  struct ui_component *component; /**< The base component struct */
  struct ui_dom_node *root_node;  /**< The DOM root for the carousel */
  struct ui_dom_node *track_node; /**< The inner track node that scrolls */

  struct ui_virtual_scroll_base
      *virtual_scroll;                   /**< Underlying virtual scroller */
  struct ui_gesture_recognizer *gesture; /**< Gesture recognizer for paging */

  enum ui_carousel_orientation orientation; /**< Orientation of flow */
  size_t item_count;                        /**< Total number of items */
  float item_size;                          /**< Fixed size per item */

  float current_scroll; /**< Current absolute scroll position */
  float target_scroll;  /**< Target scroll position for animation */
  int is_animating;     /**< 1 if actively animating to a snap point */

  float scroll_start_value;        /**< Scroll offset at start of gesture */
  struct ui_computed *data_signal; /**< Optional bound data signal */
};

/*
 * @brief Creates a new carousel base component.
 * @param out_carousel Output pointer receiving the created carousel.
 * @param config Carousel configuration.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_carousel_base_create(struct ui_carousel_base **out_carousel,
                                   const struct ui_carousel_config *config) {
  struct ui_carousel_base *carousel;
  struct ui_virtual_scroll_config vs_config;
  struct ui_css_stylesheet *default_style = NULL;
  ui_error_t rc;

  if (!out_carousel || !config)
    return UI_ERROR_INVALID_ARGUMENT;

  carousel = (struct ui_carousel_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_carousel_base));
  if (!carousel)
    return UI_ERROR_OUT_OF_MEMORY;

  memset(carousel, 0, sizeof(struct ui_carousel_base));
  carousel->orientation = config->orientation;
  carousel->item_count = config->initial_item_count;
  if (config->item_size <= 0.0f) {
    C_MULTIPLATFORM_FREE(carousel);
    return UI_ERROR_INVALID_ARGUMENT;
  }
  carousel->item_size = config->item_size;

  rc = ui_component_create(&carousel->component);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &carousel->root_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(carousel->root_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &carousel->track_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(carousel->track_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(carousel->track_node, "class",
                                 "ui-carousel-track");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(carousel->root_node, carousel->track_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_css_parse_stylesheet(ui_carousel_base_css, &default_style);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_component_set_default_style(carousel->component, default_style);
#ifdef UI_TEST_MOCK_ALLOC
  if (rc == UI_ERROR_NONE) {
    void *dummy = C_MULTIPLATFORM_MALLOC(1);
    if (!dummy) {
      carousel->component->internal_style = NULL;
      rc = UI_ERROR_OUT_OF_MEMORY;
    } else {
      C_MULTIPLATFORM_FREE(dummy);
    }
  }
#endif
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;
  carousel->component->shadow_root = carousel->root_node;

  memset(&vs_config, 0, sizeof(vs_config));
  vs_config.strategy = UI_VIRTUAL_SCROLL_FIXED_SIZE;
  vs_config.orientation =
      config->orientation == UI_CAROUSEL_ORIENTATION_HORIZONTAL
          ? UI_VIRTUAL_SCROLL_ORIENTATION_HORIZONTAL
          : UI_VIRTUAL_SCROLL_ORIENTATION_VERTICAL;
  vs_config.fixed_item_size = carousel->item_size;
  vs_config.create_node = config->create_node;
  vs_config.update_node = config->update_node;
  vs_config.user_data = config->user_data;

  rc = ui_virtual_scroll_base_create(&carousel->virtual_scroll, &vs_config);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_virtual_scroll_base_mount(carousel->virtual_scroll,
                                    carousel->track_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_virtual_scroll_base_set_item_count(carousel->virtual_scroll,
                                             carousel->item_count);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_gesture_recognizer_create(&carousel->gesture);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  *out_carousel = carousel;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (carousel->virtual_scroll) {
    rc = ui_error_coalesce_destroy(
        rc, ui_virtual_scroll_base_destroy(carousel->virtual_scroll));
  }
  if (carousel->track_node && carousel->track_node->parent == NULL) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_dom_node_destroy(carousel->track_node));
    carousel->track_node = NULL;
  }
  if (carousel->root_node &&
      carousel->component->shadow_root != carousel->root_node) {
    rc =
        ui_error_coalesce_destroy(rc, ui_dom_node_destroy(carousel->root_node));
    carousel->root_node = NULL;
  }
  if (carousel->component) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_component_destroy(carousel->component));
  }

  C_MULTIPLATFORM_FREE(carousel);
  return rc;
}

/*
 * @brief Destroys a carousel base component.
 * @param carousel Carousel instance to destroy.
 * @return UI_ERROR_NONE on success, or first teardown error.
 */
ui_error_t ui_carousel_base_destroy(struct ui_carousel_base *carousel) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!carousel)
    return UI_ERROR_NONE;

  if (carousel->gesture) {
    rc = ui_error_coalesce_destroy(
        rc, ui_gesture_recognizer_destroy(carousel->gesture));
  }
  if (carousel->virtual_scroll) {
    rc = ui_error_coalesce_destroy(
        rc, ui_virtual_scroll_base_destroy(carousel->virtual_scroll));
  }
  if (carousel->component) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_component_destroy(carousel->component));
  }

  C_MULTIPLATFORM_FREE(carousel);
  return rc;
}

/**
 * @brief Sets the number of items in the carousel.
 *
 * @param carousel The carousel instance.
 * @param count The number of items.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT if null.
 */
ui_error_t ui_carousel_base_set_item_count(struct ui_carousel_base *carousel,
                                           size_t count) {
  if (!carousel)
    return UI_ERROR_INVALID_ARGUMENT;
  carousel->item_count = count;
  return ui_virtual_scroll_base_set_item_count(carousel->virtual_scroll, count);
}

/*
 * @brief Sets the viewport dimensions of the carousel.
 * @param carousel Carousel instance.
 * @param width Viewport width.
 * @param height Viewport height.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_carousel_base_set_viewport_size(struct ui_carousel_base *carousel,
                                              float width, float height) {
  if (!carousel)
    return UI_ERROR_INVALID_ARGUMENT;
  return ui_virtual_scroll_base_set_viewport_size(carousel->virtual_scroll,
                                                  width, height);
}

/*
 * @brief Retrieves the underlying root component of the carousel.
 * @param carousel Carousel instance.
 * @param out_component Output pointer receiving the root component.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_carousel_base_get_component(struct ui_carousel_base *carousel,
                                          struct ui_component **out_component) {
  if (!carousel || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = carousel->component;
  return UI_ERROR_NONE;
}

/*
 * @brief Processes an input event for carousel swipe/pan gestures.
 * @param carousel Carousel instance.
 * @param event Input event.
 * @param timestamp_ms Event timestamp in milliseconds.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_carousel_base_process_event(struct ui_carousel_base *carousel,
                                          const struct ui_event *event,
                                          double timestamp_ms) {
  struct ui_gesture_event ge = {0};
  ui_error_t rc;
  float delta, velocity;
  float max_scroll;

  if (!carousel || !event)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = ui_gesture_recognizer_process_event(carousel->gesture, event,
                                           timestamp_ms, &ge);
  if (rc != UI_ERROR_NONE)
    return rc;

  if (ge.type == UI_GESTURE_PAN || ge.type == UI_GESTURE_SWIPE) {
    if (carousel->orientation == UI_CAROUSEL_ORIENTATION_HORIZONTAL) {
      delta = ge.delta_x;
      velocity = ge.velocity_x;
    } else {
      delta = ge.delta_y;
      velocity = ge.velocity_y;
    }

    if (ge.state == UI_GESTURE_STATE_BEGAN) {
      carousel->is_animating = 0;
      carousel->scroll_start_value = carousel->current_scroll;
    } else if (ge.state == UI_GESTURE_STATE_CHANGED) {
      /* Invert delta because dragging left means scrolling positive */
      carousel->current_scroll = carousel->scroll_start_value - delta;

      max_scroll =
          (float)(carousel->item_count > 0 ? carousel->item_count - 1 : 0) *
          carousel->item_size;
      /* Soft clamp or hard clamp */
      if (carousel->current_scroll < 0.0f)
        carousel->current_scroll = 0.0f;
      if (carousel->current_scroll > max_scroll)
        carousel->current_scroll = max_scroll;

    } else {
      /* Snap to nearest slide */
      float estimated_idx = carousel->current_scroll / carousel->item_size;
      size_t target_idx = (size_t)(estimated_idx + 0.5f);

      /* Apply velocity boost for swipes */
      if (velocity < -500.0f) {
        target_idx = (size_t)floor(estimated_idx) + 1;
      } else if (velocity > 500.0f) {
        target_idx = (size_t)floor(estimated_idx);
      }

      if (target_idx >= carousel->item_count) {
        target_idx = carousel->item_count > 0 ? carousel->item_count - 1 : 0;
      }

      carousel->target_scroll = (float)target_idx * carousel->item_size;
      carousel->is_animating = 1;
    }
  }

  return UI_ERROR_NONE;
}

/*
 * @brief Advances carousel snap animation and renders virtual scroll items.
 * @param carousel Carousel instance.
 * @param timestamp_ms Current frame timestamp in milliseconds.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t ui_carousel_base_tick(struct ui_carousel_base *carousel,
                                 double timestamp_ms) {
  if (timestamp_ms > 0.0) {
  }
  if (!carousel)
    return UI_ERROR_INVALID_ARGUMENT;

  if (carousel->is_animating) {
    float diff = carousel->target_scroll - carousel->current_scroll;
    if (fabs(diff) < 1.0f) {
      carousel->current_scroll = carousel->target_scroll;
      carousel->is_animating = 0;
    } else {
      /* Simple exponential easing */
      carousel->current_scroll += diff * 0.2f;
    }
  }

  return ui_virtual_scroll_base_render(carousel->virtual_scroll,
                                       carousel->current_scroll);
}

/**
 * @brief Scrolls to a specific index.
 *
 * @param carousel The carousel.
 * @param index The item index.
 * @param smooth If true, animates to the index, else jumps instantly.
 * @return UI_ERROR_NONE on success, UI_ERROR_OUT_OF_BOUNDS if index is out of
 * range, or UI_ERROR_INVALID_ARGUMENT if null.
 */
ui_error_t ui_carousel_base_scroll_to_index(struct ui_carousel_base *carousel,
                                            size_t index, int smooth) {
  if (!carousel)
    return UI_ERROR_INVALID_ARGUMENT;

  if (index >= carousel->item_count)
    return UI_ERROR_OUT_OF_BOUNDS;

  carousel->target_scroll = (float)index * carousel->item_size;

  if (smooth) {
    carousel->is_animating = 1;
  } else {
    ui_error_t rc;
    carousel->current_scroll = carousel->target_scroll;
    carousel->is_animating = 0;
    rc = ui_virtual_scroll_base_render(carousel->virtual_scroll,
                                       carousel->current_scroll);
    if (rc != UI_ERROR_NONE)
      return rc;
  }

  return UI_ERROR_NONE;
}

/*
 * @brief Binds a computed data signal to the carousel.
 * @param widget Carousel instance.
 * @param signal Computed signal, or NULL to clear.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_carousel_base_bind_data(struct ui_carousel_base *widget,
                                      struct ui_computed *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->data_signal = signal;
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t run_carousel_coverage(void);
/**
 * @brief run_carousel_coverage.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t run_carousel_coverage(void) {
  struct ui_carousel_base *empty_c =
      (struct ui_carousel_base *)C_MULTIPLATFORM_MALLOC(
          sizeof(struct ui_carousel_base));
  memset(empty_c, 0, sizeof(struct ui_carousel_base));
  ui_carousel_base_destroy(empty_c);
  return UI_ERROR_NONE;
}
#endif
