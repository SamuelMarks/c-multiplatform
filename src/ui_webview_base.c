/**
 * @file ui_webview_base.c
 * @brief Implementation of the webview base component.
 */

/* clang-format off */
#include "ui_webview_base.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_webview_mock_fail = 0;

/**
 * @brief mock_webview_dom_node_set_tag_name.
 * @param node Parameter node.
 * @param tag Parameter tag.
 * @return Return value.
 */
static ui_error_t mock_webview_dom_node_set_tag_name(struct ui_dom_node *node,
                                                     const char *tag) {
  if (g_webview_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_set_tag_name(node, tag);
}
#undef ui_dom_node_set_tag_name
/** @cond */
#define ui_dom_node_set_tag_name mock_webview_dom_node_set_tag_name
/** @endcond */

/**
 * @brief mock_webview_dom_node_set_attribute.
 * @param node Parameter node.
 * @param key Parameter key.
 * @param val Parameter val.
 * @return Return value.
 */
static ui_error_t mock_webview_dom_node_set_attribute(struct ui_dom_node *node,
                                                      const char *key,
                                                      const char *val) {
  if (g_webview_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_set_attribute(node, key, val);
}
#undef ui_dom_node_set_attribute
/** @cond */
#define ui_dom_node_set_attribute mock_webview_dom_node_set_attribute
/** @endcond */

/**
 * @brief mock_webview_component_destroy.
 * @param comp Parameter comp.
 * @return Return value.
 */
static ui_error_t mock_webview_component_destroy(struct ui_component *comp) {
  if (g_webview_mock_fail == 3) {
    (ui_component_destroy)(comp);
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_destroy)(comp);
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_webview_component_destroy
/** @endcond */
#endif

/**
 * @struct ui_webview_base
 * @brief Concrete structure for webview component holding signals and state.
 */
struct ui_webview_base {
  struct ui_component *component;       /**< component */
  struct ui_signal *url_signal;         /**< url_signal */
  ui_webview_ipc_callback ipc_callback; /**< ipc_callback */
  void *ipc_user_data;                  /**< ipc_user_data */
  char *current_url;                    /**< current_url */
  char *current_html;                   /**< current_html */
};

/** @brief ui_webview_base_create function. */
ui_error_t ui_webview_base_create(struct ui_webview_base **out_webview) {
  struct ui_webview_base *webview;
  struct ui_dom_node *root_node = NULL;
  ui_error_t rc;

  if (!out_webview) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  webview = (struct ui_webview_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_webview_base));
  if (!webview) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(webview, 0, sizeof(struct ui_webview_base));

  rc = ui_component_create(&webview->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(root_node, "iframe");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "role", "application");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  webview->component->shadow_root = root_node;
  root_node = NULL;

  *out_webview = webview;
  return UI_ERROR_NONE;

cleanup:
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (webview->component) {
    rc =
        ui_error_coalesce_destroy(rc, ui_component_destroy(webview->component));
  }
  C_MULTIPLATFORM_FREE(webview);
  return rc;
}

/** @brief ui_webview_base_destroy function. */
ui_error_t ui_webview_base_destroy(struct ui_webview_base *webview) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!webview) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  webview->url_signal = NULL;
  webview->ipc_callback = NULL;
  webview->ipc_user_data = NULL;
  if (webview->component) {
    rc =
        ui_error_coalesce_destroy(rc, ui_component_destroy(webview->component));
  }
  if (webview->current_url) {
    C_MULTIPLATFORM_FREE(webview->current_url);
  }
  if (webview->current_html) {
    C_MULTIPLATFORM_FREE(webview->current_html);
  }
  C_MULTIPLATFORM_FREE(webview);
  return rc;
}

/** @brief ui_webview_base_get_component function. */
ui_error_t ui_webview_base_get_component(struct ui_webview_base *webview,
                                         struct ui_component **out_component) {
  if (!webview || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = webview->component;
  return UI_ERROR_NONE;
}

/**
 * @brief duplicate_string.
 * @param str Parameter str.
 * @param out_copy Parameter out_copy.
 * @return Return value.
 */
static ui_error_t duplicate_string(const char *str, char **out_copy) {
  size_t len;
  char *dup;
  *out_copy = NULL;
  len = strlen(str);
  dup = (char *)C_MULTIPLATFORM_MALLOC(len + 1);
  if (!dup)
    return UI_ERROR_OUT_OF_MEMORY;
  memcpy(dup, str, len);
  dup[len] = '\0';
  *out_copy = dup;
  return UI_ERROR_NONE;
}

/** @brief ui_webview_base_set_url function. */
ui_error_t ui_webview_base_set_url(struct ui_webview_base *webview,
                                   const char *url) {
  char *tmp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!webview) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (url) {
    rc = duplicate_string(url, &tmp);
    if (rc != UI_ERROR_NONE)
      return rc;
    rc = ui_dom_node_set_attribute(webview->component->shadow_root, "src", url);
    if (rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(tmp);
      return rc;
    }
  } else {
    rc = ui_dom_node_remove_attribute(webview->component->shadow_root, "src");
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  if (webview->current_url) {
    C_MULTIPLATFORM_FREE(webview->current_url);
  }
  webview->current_url = tmp;
  return UI_ERROR_NONE;
}

/** @brief ui_webview_base_set_html function. */
ui_error_t ui_webview_base_set_html(struct ui_webview_base *webview,
                                    const char *html) {
  char *tmp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!webview) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (html) {
    rc = duplicate_string(html, &tmp);
    if (rc != UI_ERROR_NONE)
      return rc;
  }
  if (webview->current_html) {
    C_MULTIPLATFORM_FREE(webview->current_html);
  }
  webview->current_html = tmp;
  return UI_ERROR_NONE;
}

/** @brief ui_webview_base_bind_url function. */
ui_error_t ui_webview_base_bind_url(struct ui_webview_base *webview,
                                    struct ui_signal *signal) {
  if (!webview) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  webview->url_signal = signal;
  return UI_ERROR_NONE;
}

/** @brief ui_webview_base_evaluate_js function. */
ui_error_t ui_webview_base_evaluate_js(struct ui_webview_base *webview,
                                       const char *script) {
  if (!webview || !script) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  /* In the CDK unstyled base, this is a no-op or simulated bridge. */
  return UI_ERROR_NONE;
}

/** @brief ui_webview_base_set_ipc_callback function. */
ui_error_t ui_webview_base_set_ipc_callback(struct ui_webview_base *webview,
                                            ui_webview_ipc_callback callback,
                                            void *user_data) {
  if (!webview) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  webview->ipc_callback = callback;
  webview->ipc_user_data = user_data;
  return UI_ERROR_NONE;
}

/** @brief ui_webview_base_dispatch_ipc_message function. */
ui_error_t ui_webview_base_dispatch_ipc_message(struct ui_webview_base *webview,
                                                const char *message) {
  if (!webview || !message) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (webview->ipc_callback) {
    return webview->ipc_callback(webview, message, webview->ipc_user_data);
  }
  return UI_ERROR_NONE;
}
