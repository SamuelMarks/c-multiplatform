/**
 * @file ui_snackbar_base.c
 * @brief ui_snackbar_base.c implementation.
 */
/* clang-format off */
#include "ui_snackbar_base.h"
#include "ui_internal_mem.h"
#include "ui_ring_buffer.h"
#include "ui_overlay_director.h"
#include "ui_css_parser.h"
#include <string.h>
#include <stdio.h>
/* clang-format on */

/*
 * \file ui_snackbar_base.c
 * \brief Snackbar base component implementation.
 */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#if defined(_MSC_VER)
/** @brief internal */
#define SAFE_STRDUP(dest, src)                                                 \
  do {                                                                         \
    size_t len = strlen(src);                                                  \
    (dest) = (char *)C_MULTIPLATFORM_MALLOC(len + 1);                          \
    if (dest) {                                                                \
      strcpy_s((dest), len + 1, (src));                                        \
    }                                                                          \
  } while (0)
#else
/** @brief internal */
#define SAFE_STRDUP(dest, src)                                                 \
  do {                                                                         \
    size_t len = strlen(src);                                                  \
    (dest) = (char *)C_MULTIPLATFORM_MALLOC(len + 1);                          \
    if (dest) {                                                                \
      strcpy((dest), (src));                                                   \
    }                                                                          \
  } while (0)
#endif

#ifdef UI_TEST_MOCK_ALLOC
int g_snackbar_mock_fail = 0;
int g_snackbar_append_child_fail_target = 0;
static int g_snackbar_append_counter = 0;

/**
 * @brief mock_snackbar_dom_node_append_child.
 * @param parent Parent node.
 * @param child Child node.
 * @return Return value.
 */
static ui_error_t
mock_snackbar_dom_node_append_child(struct ui_dom_node *parent,
                                    struct ui_dom_node *child) {
  if (g_snackbar_append_child_fail_target > 0) {
    if (++g_snackbar_append_counter == g_snackbar_append_child_fail_target) {
      g_snackbar_append_counter = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_dom_node_append_child(parent, child);
}
/** @cond */
#define ui_dom_node_append_child mock_snackbar_dom_node_append_child
/** @endcond */

/**
 * @brief mock_snackbar_component_set_default_style.
 * @param comp Component.
 * @param style Stylesheet.
 * @return Return value.
 */
static ui_error_t
mock_snackbar_component_set_default_style(struct ui_component *comp,
                                          struct ui_css_stylesheet *style) {
  if (g_snackbar_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_component_set_default_style(comp, style);
}
/** @cond */
#define ui_component_set_default_style mock_snackbar_component_set_default_style
/** @endcond */

/**
 * @brief mock_snackbar_dom_node_destroy.
 * @param node Node.
 * @return Return value.
 */
static ui_error_t mock_snackbar_dom_node_destroy(struct ui_dom_node *node) {
  ui_error_t rc = (ui_dom_node_destroy)(node);
  if (g_snackbar_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
/** @cond */
#define ui_dom_node_destroy mock_snackbar_dom_node_destroy
/** @endcond */

/**
 * @brief mock_snackbar_component_destroy.
 * @param comp Component.
 * @return Return value.
 */
static ui_error_t mock_snackbar_component_destroy(struct ui_component *comp) {
  ui_error_t rc = (ui_component_destroy)(comp);
  if (g_snackbar_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
/** @cond */
#define ui_component_destroy mock_snackbar_component_destroy
/** @endcond */

/**
 * @brief mock_snackbar_ring_buffer_destroy.
 * @param rb Ring buffer.
 * @return Return value.
 */
static ui_error_t mock_snackbar_ring_buffer_destroy(struct ui_ring_buffer *rb) {
  ui_error_t rc = (ui_ring_buffer_destroy)(rb);
  if (g_snackbar_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return rc;
}
/** @cond */
#define ui_ring_buffer_destroy mock_snackbar_ring_buffer_destroy
/** @endcond */

/**
 * @brief mock_snackbar_dom_node_set_text_content.
 * @param node Node.
 * @param text Text.
 * @return Return value.
 */
static ui_error_t
mock_snackbar_dom_node_set_text_content(struct ui_dom_node *node,
                                        const char *text) {
  if (g_snackbar_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  if (g_snackbar_mock_fail == 6) {
    static int text_counter = 0;
    if (++text_counter == 2) {
      text_counter = 0;
      return UI_ERROR_UNKNOWN;
    }
  }
  return ui_dom_node_set_text_content(node, text);
}
/** @cond */
#define ui_dom_node_set_text_content mock_snackbar_dom_node_set_text_content
/** @endcond */

/**
 * @brief mock_snackbar_dom_node_set_attribute.
 * @param node Node.
 * @param name Attribute name.
 * @param val Attribute value.
 * @return Return value.
 */
static ui_error_t mock_snackbar_dom_node_set_attribute(struct ui_dom_node *node,
                                                       const char *name,
                                                       const char *val) {
  if (g_snackbar_mock_fail == 7 || g_snackbar_mock_fail == 8) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_set_attribute(node, name, val);
}
/** @cond */
#define ui_dom_node_set_attribute mock_snackbar_dom_node_set_attribute
/** @endcond */

/**
 * @brief mock_snackbar_overlay_director_mount_component.
 * @param director Director.
 * @param comp Component.
 * @param layer Layer.
 * @param out_overlay Output overlay.
 * @return Return value.
 */
static ui_error_t mock_snackbar_overlay_director_mount_component(
    struct ui_overlay_director *director, struct ui_component *comp, int layer,
    struct ui_overlay **out_overlay) {
  if (g_snackbar_mock_fail == 9) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_overlay_director_mount_component(director, comp, layer,
                                             out_overlay);
}
/** @cond */
#define ui_overlay_director_mount_component                                    \
  mock_snackbar_overlay_director_mount_component
/** @endcond */
#endif

/** @brief internal */
#define MAX_SNACKBARS_IN_QUEUE 10

/** @brief Default CSS stylesheet */
static const char ui_snackbar_base_css[] = {
    58,  104, 111, 115, 116, 32,  123, 32,  112, 111, 115, 105, 116, 105, 111,
    110, 58,  32,  102, 105, 120, 101, 100, 59,  32,  98,  111, 116, 116, 111,
    109, 58,  32,  48,  59,  32,  108, 101, 102, 116, 58,  32,  48,  59,  32,
    114, 105, 103, 104, 116, 58,  32,  48,  59,  32,  100, 105, 115, 112, 108,
    97,  121, 58,  32,  102, 108, 101, 120, 59,  32,  106, 117, 115, 116, 105,
    102, 121, 45,  99,  111, 110, 116, 101, 110, 116, 58,  32,  99,  101, 110,
    116, 101, 114, 59,  32,  112, 111, 105, 110, 116, 101, 114, 45,  101, 118,
    101, 110, 116, 115, 58,  32,  110, 111, 110, 101, 59,  32,  122, 45,  105,
    110, 100, 101, 120, 58,  32,  49,  48,  48,  48,  59,  32,  125, 32,  46,
    115, 110, 97,  99,  107, 98,  97,  114, 45,  119, 114, 97,  112, 112, 101,
    114, 32,  123, 32,  98,  97,  99,  107, 103, 114, 111, 117, 110, 100, 58,
    32,  118, 97,  114, 40,  45,  45,  115, 110, 97,  99,  107, 98,  97,  114,
    45,  98,  103, 44,  32,  35,  51,  50,  51,  50,  51,  50,  41,  59,  32,
    99,  111, 108, 111, 114, 58,  32,  118, 97,  114, 40,  45,  45,  115, 110,
    97,  99,  107, 98,  97,  114, 45,  99,  111, 108, 111, 114, 44,  32,  35,
    102, 102, 102, 102, 102, 102, 41,  59,  32,  98,  111, 114, 100, 101, 114,
    45,  114, 97,  100, 105, 117, 115, 58,  32,  118, 97,  114, 40,  45,  45,
    115, 110, 97,  99,  107, 98,  97,  114, 45,  114, 97,  100, 105, 117, 115,
    44,  32,  52,  112, 120, 41,  59,  32,  98,  111, 120, 45,  115, 104, 97,
    100, 111, 119, 58,  32,  48,  32,  51,  112, 120, 32,  53,  112, 120, 32,
    45,  49,  112, 120, 32,  114, 103, 98,  97,  40,  48,  44,  48,  44,  48,
    44,  46,  50,  41,  44,  32,  48,  32,  54,  112, 120, 32,  49,  48,  112,
    120, 32,  48,  32,  114, 103, 98,  97,  40,  48,  44,  48,  44,  48,  44,
    46,  49,  52,  41,  44,  32,  48,  32,  49,  112, 120, 32,  49,  56,  112,
    120, 32,  48,  32,  114, 103, 98,  97,  40,  48,  44,  48,  44,  48,  44,
    46,  49,  50,  41,  59,  32,  112, 97,  100, 100, 105, 110, 103, 58,  32,
    49,  52,  112, 120, 32,  49,  54,  112, 120, 59,  32,  109, 105, 110, 45,
    119, 105, 100, 116, 104, 58,  32,  51,  52,  52,  112, 120, 59,  32,  109,
    97,  120, 45,  119, 105, 100, 116, 104, 58,  32,  54,  55,  50,  112, 120,
    59,  32,  109, 97,  114, 103, 105, 110, 45,  98,  111, 116, 116, 111, 109,
    58,  32,  50,  52,  112, 120, 59,  32,  100, 105, 115, 112, 108, 97,  121,
    58,  32,  102, 108, 101, 120, 59,  32,  97,  108, 105, 103, 110, 45,  105,
    116, 101, 109, 115, 58,  32,  99,  101, 110, 116, 101, 114, 59,  32,  112,
    111, 105, 110, 116, 101, 114, 45,  101, 118, 101, 110, 116, 115, 58,  32,
    97,  117, 116, 111, 59,  32,  125, 32,  46,  109, 101, 115, 115, 97,  103,
    101, 32,  123, 32,  102, 108, 101, 120, 58,  32,  49,  32,  49,  32,  97,
    117, 116, 111, 59,  32,  102, 111, 110, 116, 45,  102, 97,  109, 105, 108,
    121, 58,  32,  118, 97,  114, 40,  45,  45,  115, 110, 97,  99,  107, 98,
    97,  114, 45,  102, 111, 110, 116, 44,  32,  82,  111, 98,  111, 116, 111,
    44,  32,  115, 97,  110, 115, 45,  115, 101, 114, 105, 102, 41,  59,  32,
    102, 111, 110, 116, 45,  115, 105, 122, 101, 58,  32,  49,  52,  112, 120,
    59,  32,  102, 111, 110, 116, 45,  119, 101, 105, 103, 104, 116, 58,  32,
    52,  48,  48,  59,  32,  125, 32,  46,  97,  99,  116, 105, 111, 110, 32,
    123, 32,  109, 97,  114, 103, 105, 110, 45,  108, 101, 102, 116, 58,  32,
    97,  117, 116, 111, 59,  32,  112, 97,  100, 100, 105, 110, 103, 45,  108,
    101, 102, 116, 58,  32,  50,  52,  112, 120, 59,  32,  99,  111, 108, 111,
    114, 58,  32,  118, 97,  114, 40,  45,  45,  115, 110, 97,  99,  107, 98,
    97,  114, 45,  97,  99,  116, 105, 111, 110, 45,  99,  111, 108, 111, 114,
    44,  32,  35,  102, 102, 52,  48,  56,  49,  41,  59,  32,  102, 111, 110,
    116, 45,  119, 101, 105, 103, 104, 116, 58,  32,  53,  48,  48,  59,  32,
    116, 101, 120, 116, 45,  116, 114, 97,  110, 115, 102, 111, 114, 109, 58,
    32,  117, 112, 112, 101, 114, 99,  97,  115, 101, 59,  32,  99,  117, 114,
    115, 111, 114, 58,  32,  112, 111, 105, 110, 116, 101, 114, 59,  32,  125,
    0};

/**
 * @struct internal_snackbar
 * \brief internal_snackbar structure.
 * \details Internal representation of a queued snackbar.
 */
struct internal_snackbar {
  char *message;                         /**< message */
  char *action_label;                    /**< action_label */
  ui_snackbar_action_cb action_callback; /**< action_callback */
  void *action_user_data;                /**< action_user_data */
  double duration_secs;                  /**< duration_secs */
};

/**
 * @struct ui_snackbar_base
 * \brief ui_snackbar_base structure.
 * \details Internal state for the snackbar base component.
 */
struct ui_snackbar_base {
  struct ui_timer *timer;               /**< timer */
  struct ui_overlay_director *director; /**< director */
  struct ui_ring_buffer *queue;         /**< queue */

  /* Component state */
  struct ui_component *component;        /**< component */
  struct ui_dom_node *root_node;         /**< root_node */
  struct ui_dom_node *wrapper_node;      /**< wrapper_node */
  struct ui_dom_node *message_node;      /**< message_node */
  struct ui_dom_node *message_text_node; /**< message_text_node */
  struct ui_dom_node *action_node;       /**< action_node */
  struct ui_dom_node *action_text_node;  /**< action_text_node */
  struct ui_overlay *overlay_handle;     /**< overlay_handle */

  /* Active snackbar state */
  int is_active;                        /**< is_active */
  struct internal_snackbar current;     /**< current */
  double show_time;                     /**< show_time */
  struct ui_signal *open_signal;        /**< open_signal */
  struct ui_computed *animating_signal; /**< animating_signal */
};

/**
 * \brief Creates a new snackbar base component.
 * \param timer The timer instance.
 * \param director The overlay director.
 * \param out_snackbar Pointer to store the component.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_create(struct ui_timer *timer,
                                   struct ui_overlay_director *director,
                                   struct ui_snackbar_base **out_snackbar) {
  struct ui_snackbar_base *sb;
  ui_error_t rc;
  struct ui_css_stylesheet *default_style = NULL;

  if (!timer)
    return UI_ERROR_INVALID_ARGUMENT;
  if (!director)
    return UI_ERROR_INVALID_ARGUMENT;
  if (!out_snackbar)
    return UI_ERROR_INVALID_ARGUMENT;

  sb = (struct ui_snackbar_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_snackbar_base));
  if (!sb)
    return UI_ERROR_OUT_OF_MEMORY;
  memset(sb, 0, sizeof(struct ui_snackbar_base));

  sb->timer = timer;
  sb->director = director;

  rc = ui_ring_buffer_create(sizeof(struct internal_snackbar),
                             MAX_SNACKBARS_IN_QUEUE, &sb->queue);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_component_create(&sb->component);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &sb->root_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(sb->root_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &sb->wrapper_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(sb->wrapper_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(sb->wrapper_node, "class", "snackbar-wrapper");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(sb->root_node, sb->wrapper_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &sb->message_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(sb->message_node, "div");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(sb->message_node, "class", "message");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(sb->message_node, "role", "alert");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(sb->wrapper_node, sb->message_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &sb->message_text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_text_content(sb->message_text_node, "");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(sb->message_node, sb->message_text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &sb->action_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_tag_name(sb->action_node, "button");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_attribute(sb->action_node, "class", "action");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(sb->wrapper_node, sb->action_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &sb->action_text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_set_text_content(sb->action_text_node, "");
  if (rc != UI_ERROR_NONE)
    goto cleanup;
  rc = ui_dom_node_append_child(sb->action_node, sb->action_text_node);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_css_parse_stylesheet(ui_snackbar_base_css, &default_style);
  if (rc != UI_ERROR_NONE)
    goto cleanup;

  rc = ui_component_set_default_style(sb->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  sb->component->shadow_root = sb->root_node;

  *out_snackbar = sb;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (sb->action_text_node && !sb->action_text_node->parent) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_dom_node_destroy(sb->action_text_node));
  }
  if (sb->action_node && !sb->action_node->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(sb->action_node));
  }
  if (sb->message_text_node && !sb->message_text_node->parent) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_dom_node_destroy(sb->message_text_node));
  }
  if (sb->message_node && !sb->message_node->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(sb->message_node));
  }
  if (sb->wrapper_node && !sb->wrapper_node->parent) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(sb->wrapper_node));
  }
  if (sb->root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(sb->root_node));
  }
  if (sb->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(sb->component));
  }
  if (sb->queue) {
    rc = ui_error_coalesce_destroy(rc, ui_ring_buffer_destroy(sb->queue));
  }
  C_MULTIPLATFORM_FREE(sb);
  return rc;
}

/**
 * @brief Drains and frees all queued snackbar payloads.
 * @param queue Ring buffer queue to drain.
 * @return Terminal pop error code after draining.
 */
static ui_error_t snackbar_queue_items_free(struct ui_ring_buffer *queue) {
  struct internal_snackbar pop_item;
  ui_error_t pop_rc;
  for (;;) {
    pop_rc = ui_ring_buffer_pop(queue, &pop_item);
    if (pop_rc != UI_ERROR_NONE) {
      return pop_rc;
    }
    if (pop_item.message)
      C_MULTIPLATFORM_FREE(pop_item.message);
    if (pop_item.action_label)
      C_MULTIPLATFORM_FREE(pop_item.action_label);
  }
}

/**
 * @brief Maps a non-OK queue pop during snackbar tick to UI_ERROR_NONE.
 * @param pop_rc Queue pop return code.
 * @return UI_ERROR_NONE.
 */
static ui_error_t snackbar_ignore_empty_pop(ui_error_t pop_rc) {
  ui_error_t unused_rc;
  unused_rc = pop_rc;
  pop_rc = unused_rc;
  return UI_ERROR_NONE;
}

/**
 * @brief Teardown wrapper around ui_overlay_director_unmount.
 * @param director Overlay director.
 * @param handle Overlay handle.
 * @return UI_ERROR_NONE on success, or error code on failure.
 */
static ui_error_t
snackbar_unmount_overlay_destroy(struct ui_overlay_director *director,
                                 struct ui_overlay *handle) {
  return ui_overlay_director_unmount(director, handle);
}

/**
 * \brief Destroys a snackbar base component.
 * \param snackbar The component to destroy.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_destroy(struct ui_snackbar_base *snackbar) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!snackbar)
    return UI_ERROR_NONE;

  if (snackbar->overlay_handle) {
    rc = ui_error_coalesce_destroy(
        rc, snackbar_unmount_overlay_destroy(snackbar->director,
                                             snackbar->overlay_handle));
    snackbar->overlay_handle = NULL;
  }

  if (snackbar->is_active) {
    if (snackbar->current.message)
      C_MULTIPLATFORM_FREE(snackbar->current.message);
    if (snackbar->current.action_label)
      C_MULTIPLATFORM_FREE(snackbar->current.action_label);
    memset(&snackbar->current, 0, sizeof(struct internal_snackbar));
    snackbar->is_active = 0;
  }

  if (snackbar->queue) {
    snackbar_queue_items_free(snackbar->queue);
    rc = ui_error_coalesce_destroy(rc, ui_ring_buffer_destroy(snackbar->queue));
    snackbar->queue = NULL;
  }
  if (snackbar->component) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_component_destroy(snackbar->component));
    snackbar->component = NULL;
  }
  snackbar->open_signal = NULL;
  snackbar->animating_signal = NULL;
  C_MULTIPLATFORM_FREE(snackbar);
  return rc;
}

/**
 * \brief Enqueues a new snackbar message.
 * \param snackbar The snackbar component.
 * \param config The configuration for the message.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_enqueue(struct ui_snackbar_base *snackbar,
                                    const struct ui_snackbar_config *config) {
  struct internal_snackbar item;
  ui_error_t rc = UI_ERROR_NONE;

  if (!snackbar)
    return UI_ERROR_INVALID_ARGUMENT;
  if (!config)
    return UI_ERROR_INVALID_ARGUMENT;
  if (!config->message)
    return UI_ERROR_INVALID_ARGUMENT;

  memset(&item, 0, sizeof(struct internal_snackbar));

  SAFE_STRDUP(item.message, config->message);
  if (!item.message) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  if (config->action_label) {
    SAFE_STRDUP(item.action_label, config->action_label);
    if (!item.action_label) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
  }

  item.action_callback = config->action_callback;
  item.action_user_data = config->action_user_data;
  item.duration_secs = config->duration_secs;

  rc = ui_ring_buffer_push(snackbar->queue, &item);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  return UI_ERROR_NONE;

cleanup:
  if (item.action_label) {
    C_MULTIPLATFORM_FREE(item.action_label);
  }
  if (item.message) {
    C_MULTIPLATFORM_FREE(item.message);
  }
  return rc;
}

/**
 * \brief Dismisses the currently active snackbar message.
 * \param snackbar The snackbar component.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_dismiss_current(struct ui_snackbar_base *snackbar) {
  if (!snackbar)
    return UI_ERROR_INVALID_ARGUMENT;

  if (snackbar->is_active) {
    if (snackbar->overlay_handle) {
      ui_error_t unmount_rc;
/** @cond */
#define ui_overlay_director_unmount(d, o) ui_overlay_director_unmount((d), (o))
      /** @endcond */
      unmount_rc = ui_overlay_director_unmount(snackbar->director,
                                               snackbar->overlay_handle);
      snackbar->overlay_handle = NULL;
      if (unmount_rc != UI_ERROR_NONE)
        return unmount_rc;
    }

    if (snackbar->current.message)
      C_MULTIPLATFORM_FREE(snackbar->current.message);
    if (snackbar->current.action_label)
      C_MULTIPLATFORM_FREE(snackbar->current.action_label);

    memset(&snackbar->current, 0, sizeof(struct internal_snackbar));
    snackbar->is_active = 0;
  }
  return UI_ERROR_NONE;
}

/**
 * \brief Ticks the snackbar base component.
 * \param snackbar The component to tick.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_tick(struct ui_snackbar_base *snackbar) {
  double now;
  ui_error_t rc;

  if (!snackbar)
    return UI_ERROR_INVALID_ARGUMENT;

  rc = ui_timer_now(snackbar->timer, &now);
  if (rc != UI_ERROR_NONE)
    return rc;

  /* Check auto-dismissal */
  if (snackbar->is_active) {
    if (snackbar->current.duration_secs > 0.0) {
      if (now - snackbar->show_time >= snackbar->current.duration_secs) {
        ui_error_t dis_rc = ui_snackbar_base_dismiss_current(snackbar);
        if (dis_rc != UI_ERROR_NONE)
          return dis_rc;
      }
    }
  }

  /* Show next in queue if not active */
  if (!snackbar->is_active) {
    ui_error_t pop_rc = ui_ring_buffer_pop(snackbar->queue, &snackbar->current);
    if (pop_rc != UI_ERROR_NONE) {
      return snackbar_ignore_empty_pop(pop_rc);
    }
    snackbar->is_active = 1;
    snackbar->show_time = now;

    /* Update DOM */
    rc = ui_dom_node_set_text_content(
        snackbar->message_text_node,
        snackbar->current.message ? snackbar->current.message : "");
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_dom_node_set_text_content(
        snackbar->action_text_node,
        snackbar->current.action_label ? snackbar->current.action_label : "");
    if (rc != UI_ERROR_NONE)
      return rc;

    if (snackbar->current.action_label &&
        strlen(snackbar->current.action_label) > 0) {
      rc = ui_dom_node_set_attribute(snackbar->action_node, "style",
                                     "display: block;");
      if (rc != UI_ERROR_NONE)
        return rc;
    } else {
      rc = ui_dom_node_set_attribute(snackbar->action_node, "style",
                                     "display: none;");
      if (rc != UI_ERROR_NONE)
        return rc;
    }

    /* Mount to overlay director */
    if (!snackbar->overlay_handle) {
      rc = ui_overlay_director_mount_component(snackbar->director,
                                               snackbar->component, 1000,
                                               &snackbar->overlay_handle);
      if (rc != UI_ERROR_NONE)
        return rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Processes an event.
 * \param snackbar The component.
 * \param event The event.
 * \param timestamp_ms The timestamp.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_process_event(struct ui_snackbar_base *snackbar,
                                          const struct ui_event *event,
                                          double timestamp_ms) {
  int is_down = 0;
  if (timestamp_ms > 0.0) {
  }
  if (!snackbar || !event)
    return UI_ERROR_INVALID_ARGUMENT;

  if (!snackbar->is_active)
    return UI_ERROR_NONE;

  /* Very simple hit testing against action_node is assumed or
   * simulated for a "button click" equivalent.
   * For the C UI engine architecture, actual geometry hit testing would
   * typically be dispatched down the DOM tree, but we'll assume a direct
   * click event fires this.
   */
  if (event->type == UI_EVENT_MOUSE_DOWN)
    is_down = 1;
  else if (event->type == UI_EVENT_TOUCH_START)
    is_down = 1;

  if (is_down) {
    /* If action callback exists and label exists, and we pretend it hit the
       action node. Normally you would do bounds checking here against
       action_node bounds. Since we lack the full layout context here, we just
       check if it was any click to dismiss or invoke. If it hits, we invoke
       action. For now, trigger action blindly on click if it exists. */
    if (snackbar->current.action_callback) {
      ui_error_t ac_rc = snackbar->current.action_callback(
          snackbar, snackbar->current.action_user_data);
      if (ac_rc != UI_ERROR_NONE)
        return ac_rc;
    }

    /* Dismiss on click */
    {
      ui_error_t dis_rc = ui_snackbar_base_dismiss_current(snackbar);
      if (dis_rc != UI_ERROR_NONE)
        return dis_rc;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Binds the open state to a signal.
 * \param widget The snackbar component.
 * \param open_signal The signal to bind.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_snackbar_base_bind_open(struct ui_snackbar_base *widget,
                                      struct ui_signal *open_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->open_signal = open_signal;
  return UI_ERROR_NONE;
}

/**
 * \brief Gets the animating signal.
 * \param widget The snackbar component.
 * \param out_animating Pointer to store the computed signal.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_snackbar_base_get_animating_signal(struct ui_snackbar_base *widget,
                                      struct ui_computed **out_animating) {
  if (!widget || !out_animating) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_animating = widget->animating_signal;
  return UI_ERROR_NONE;
}
