/**
 * @file ui_camera_base.c
 * @brief Implementation of the camera base component.
 */

/* clang-format off */
#include "ui_camera_base.h"
#include "ui_internal_mem.h"
#include <string.h>

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
void EMSCRIPTEN_KEEPALIVE ui_camera_base_mock_permission_response_js(struct ui_camera_base *camera, int granted);
#endif
/* clang-format on */

/**
 * @struct ui_camera_base
 * @struct ui_camera_base
 * @brief Internal representation of a camera base component.
 */
struct ui_camera_base {
  struct ui_component *component;          /**< component */
  enum ui_camera_state state;              /**< state */
  ui_camera_frame_callback frame_callback; /**< frame_callback */
  void *frame_user_data;                   /**< frame_user_data */
};

#ifdef UI_TEST_MOCK_ALLOC
int g_camera_mock_fail = 0;
/**
 * @brief Mock wrapper for ui_dom_node_set_attribute.
 * @param node Target DOM node.
 * @param k Attribute key.
 * @param v Attribute value.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t mock_dom_node_set_attribute(struct ui_dom_node *node,
                                              const char *k, const char *v) {
  if (g_camera_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_set_attribute)(node, k, v);
}
#undef ui_dom_node_set_attribute
/** @cond */
#define ui_dom_node_set_attribute mock_dom_node_set_attribute
/** @endcond */
#endif

/**
 * @brief Stops an active camera stream during teardown.
 * @param camera Camera instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t camera_stop_stream_destroy(struct ui_camera_base *camera) {
  return ui_camera_base_stop_stream(camera);
}

/** @brief ui_camera_base_create function. */
ui_error_t ui_camera_base_create(struct ui_camera_base **out_camera) {
  struct ui_camera_base *camera = NULL;
  struct ui_dom_node *root_node = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  camera = (struct ui_camera_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_camera_base));
  if (!camera) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(camera, 0, sizeof(struct ui_camera_base));

  camera->state = UI_CAMERA_STATE_UNINITIALIZED;

  rc = ui_component_create(&camera->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* Represent the camera unstyled boundary as a video tag internally */
  rc = ui_dom_node_set_tag_name(root_node, "video");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_dom_node_set_attribute(root_node, "autoplay", "true");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  camera->component->shadow_root = root_node;
  root_node = NULL;

  *out_camera = camera;
  return UI_ERROR_NONE;

cleanup:
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (camera->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(camera->component));
  }
  C_MULTIPLATFORM_FREE(camera);
  return rc;
}

/** @brief ui_camera_base_destroy function. */
ui_error_t ui_camera_base_destroy(struct ui_camera_base *camera) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (camera->state == UI_CAMERA_STATE_STREAMING) {
    rc = ui_error_coalesce_destroy(rc, camera_stop_stream_destroy(camera));
  }
  if (camera->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(camera->component));
  }
  C_MULTIPLATFORM_FREE(camera);
  return rc;
}

/** @brief ui_camera_base_get_component function. */
ui_error_t ui_camera_base_get_component(struct ui_camera_base *camera,
                                        struct ui_component **out_component) {
  if (!camera || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = camera->component;
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_request_permission function. */
ui_error_t ui_camera_base_request_permission(struct ui_camera_base *camera) {
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (camera->state != UI_CAMERA_STATE_UNINITIALIZED &&
      camera->state != UI_CAMERA_STATE_PERMISSION_DENIED) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  camera->state = UI_CAMERA_STATE_REQUESTING_PERMISSION;
  /* In real implementation, trigger AVFoundation/V4L2 async prompt here */
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_start_stream function. */
ui_error_t ui_camera_base_start_stream(struct ui_camera_base *camera) {
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (camera->state != UI_CAMERA_STATE_READY &&
      camera->state != UI_CAMERA_STATE_STREAMING) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  camera->state = UI_CAMERA_STATE_STREAMING;
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_stop_stream function. */
ui_error_t ui_camera_base_stop_stream(struct ui_camera_base *camera) {
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#ifdef UI_TEST_MOCK_ALLOC
  if (g_camera_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
#endif
  if (camera->state == UI_CAMERA_STATE_STREAMING) {
    camera->state = UI_CAMERA_STATE_READY;
  }
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_get_state function. */
ui_error_t ui_camera_base_get_state(struct ui_camera_base *camera,
                                    enum ui_camera_state *out_state) {
  if (!camera || !out_state) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_state = camera->state;
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_set_frame_callback function. */
ui_error_t ui_camera_base_set_frame_callback(struct ui_camera_base *camera,
                                             ui_camera_frame_callback callback,
                                             void *user_data) {
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  camera->frame_callback = callback;
  camera->frame_user_data = user_data;
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_mock_frame function. */
ui_error_t ui_camera_base_mock_frame(struct ui_camera_base *camera) {
  static const char mock_data[4] = {0, 0, 0, 0};
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (camera->state != UI_CAMERA_STATE_STREAMING) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (camera->frame_callback) {
    ui_error_t rc = camera->frame_callback(camera, mock_data, sizeof(mock_data),
                                           1, 1, camera->frame_user_data);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }
  return UI_ERROR_NONE;
}

/** @brief ui_camera_base_mock_permission_response function. */
ui_error_t
ui_camera_base_mock_permission_response(struct ui_camera_base *camera,
                                        int granted) {
  if (!camera) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (camera->state != UI_CAMERA_STATE_REQUESTING_PERMISSION) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (granted) {
    camera->state = UI_CAMERA_STATE_READY;
  } else {
    camera->state = UI_CAMERA_STATE_PERMISSION_DENIED;
  }
  return UI_ERROR_NONE;
}
