/**
 * @file ui_component_registry_builtins.c
 * @brief Built-in widget and layout primitive vtable adapters for the UI
 * component registry.
 */

/* clang-format off */
#include "ui_component_registry_internal.h"
#include "ui_internal_mem.h"
#include "ui_coercion_utils.h"
#include "ui_component.h"
#include "ui_button_base.h"
#include "ui_input_base.h"
#include "ui_card_base.h"
#include "ui_checkbox_base.h"
#include "ui_label_base.h"
#include "ui_slider_base.h"
#include <string.h>
#include <stdlib.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_component_registry_mock_fail = 0;

static ui_error_t mock_button_get_component(struct ui_button_base *btn,
                                            struct ui_component **out_comp) {
  if (g_component_registry_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_button_base_get_component)(btn, out_comp);
}
#undef ui_button_base_get_component
/** @cond */
#define ui_button_base_get_component mock_button_get_component
/** @endcond */

static ui_error_t mock_input_get_component(struct ui_input_base *inp,
                                           struct ui_component **out_comp) {
  if (g_component_registry_mock_fail == 2) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_input_base_get_component)(inp, out_comp);
}
#undef ui_input_base_get_component
/** @cond */
#define ui_input_base_get_component mock_input_get_component
/** @endcond */

static ui_error_t mock_card_get_component(struct ui_card_base *card,
                                          struct ui_component **out_comp) {
  if (g_component_registry_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_card_base_get_component)(card, out_comp);
}
#undef ui_card_base_get_component
/** @cond */
#define ui_card_base_get_component mock_card_get_component
/** @endcond */

static ui_error_t mock_checkbox_get_component(struct ui_checkbox_base *chk,
                                              struct ui_component **out_comp) {
  if (g_component_registry_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_checkbox_base_get_component)(chk, out_comp);
}
#undef ui_checkbox_base_get_component
/** @cond */
#define ui_checkbox_base_get_component mock_checkbox_get_component
/** @endcond */

static ui_error_t mock_label_get_component(struct ui_label_base *lbl,
                                           struct ui_component **out_comp) {
  if (g_component_registry_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_label_base_get_component)(lbl, out_comp);
}
#undef ui_label_base_get_component
/** @cond */
#define ui_label_base_get_component mock_label_get_component
/** @endcond */

static ui_error_t mock_slider_get_component(struct ui_slider_base *sld,
                                            struct ui_component **out_comp) {
  if (g_component_registry_mock_fail == 6) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_slider_base_get_component)(sld, out_comp);
}
#undef ui_slider_base_get_component
/** @cond */
#define ui_slider_base_get_component mock_slider_get_component
/** @endcond */

/**
 * @brief Mock wrapper for ui_button_base_set_on_click.
 * @param btn Button instance.
 * @param cb Click callback.
 * @param user_data User context.
 * @return UI_ERROR_NONE on success, or injected error.
 */
static ui_error_t
mock_button_set_on_click(struct ui_button_base *btn,
                         ui_error_t (*cb)(struct ui_button_base *, void *),
                         void *user_data) {
  if (g_component_registry_mock_fail == 7) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_button_base_set_on_click)(btn, cb, user_data);
}
#undef ui_button_base_set_on_click
/** @cond */
#define ui_button_base_set_on_click mock_button_set_on_click
/** @endcond */

/**
 * @brief Mock wrapper for ui_slider_base_destroy.
 * @param sld Slider instance to destroy.
 * @return UI_ERROR_NONE on success, or injected error after teardown.
 */
static ui_error_t mock_slider_destroy(struct ui_slider_base *sld) {
  if (g_component_registry_mock_fail == 8) {
    return ui_error_coalesce_destroy(UI_ERROR_UNKNOWN,
                                     (ui_slider_base_destroy)(sld));
  }
  return (ui_slider_base_destroy)(sld);
}
#undef ui_slider_base_destroy
/** @cond */
#define ui_slider_base_destroy mock_slider_destroy
/** @endcond */
#endif

/* --- ui_button_base wrapper --- */
/**
 * @brief Instantiates a default ui_button_base component.
 * @param out_instance Receives allocated button pointer.
 * @param out_dom_node Receives button shadow root DOM node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_button_factory(void **out_instance,
                                     struct ui_dom_node **out_dom_node) {
  struct ui_button_base *btn = NULL;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  rc = ui_button_base_create(&btn);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_button_base_get_component(btn, &comp);
  if (rc != UI_ERROR_NONE) {
    ui_button_base_destroy(btn);
    return rc;
  }

  *out_instance = btn;
  *out_dom_node = comp->shadow_root;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets a property on a ui_button_base component.
 * @param instance Button instance pointer.
 * @param key Property name.
 * @param value Stringified property value.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_button_set_prop(void *instance, const char *key,
                                      const char *value) {
  struct ui_button_base *btn = (struct ui_button_base *)instance;
  if (!btn || !key || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(key, "text") == 0) {
    return ui_button_base_set_text(btn, value);
  }
  if (strcmp(key, "disabled") == 0) {
    int bval = 0;
    ui_error_t rc = ui_coerce_string_to_bool(value, &bval);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return ui_button_base_set_disabled(btn, bval);
  }

  return UI_ERROR_NONE;
}

/**
 * @struct btn_event_adapter
 * @brief Adapter node binding a generic vtable event callback to
 * ui_button_base.
 */
struct btn_event_adapter {
  /** @brief Target callback */
  ui_error_t (*callback)(void *user_data);
  /** @brief Target user data */
  void *user_data;
  /** @brief Triggering button */
  struct ui_button_base *btn;
  /** @brief Next adapter in tracking list */
  struct btn_event_adapter *next;
};

/** @brief Tracking list of active button click event adapters. */
static struct btn_event_adapter *g_btn_event_adapters = NULL;

ui_error_t ui_component_registry_clear_btn_adapters_destroy(void) {
  struct btn_event_adapter *curr = g_btn_event_adapters;

  while (curr) {
    struct btn_event_adapter *next = curr->next;
    C_MULTIPLATFORM_FREE(curr);
    curr = next;
  }
  g_btn_event_adapters = NULL;
  return UI_ERROR_NONE;
}

/**
 * @brief Forwards ui_button_base click callbacks to the registered event
 * adapter.
 * @param btn Triggering button instance.
 * @param user_data Pointer to btn_event_adapter.
 * @return Result of target callback.
 */
static ui_error_t on_button_click_adapter(struct ui_button_base *btn,
                                          void *user_data) {
  struct btn_event_adapter *ad = (struct btn_event_adapter *)user_data;
  ad->btn = btn;
  return ad->callback(ad->user_data);
}

/**
 * @brief Attaches an event handler to a ui_button_base instance.
 * @param instance Button instance pointer.
 * @param event_name Event name (e.g. "on_click").
 * @param callback Event handler function.
 * @param user_data Opaque user context.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_button_event(void *instance, const char *event_name,
                                   ui_error_t (*callback)(void *user_data),
                                   void *user_data) {
  struct ui_button_base *btn = (struct ui_button_base *)instance;
  struct btn_event_adapter *ad = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!btn || !event_name || !callback) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(event_name, "on_click") == 0) {
    ad = (struct btn_event_adapter *)C_MULTIPLATFORM_MALLOC(
        sizeof(struct btn_event_adapter));
    if (!ad) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    ad->callback = callback;
    ad->user_data = user_data;
    ad->btn = btn;
    ad->next = NULL;

    rc = ui_button_base_set_on_click(btn, on_button_click_adapter, ad);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }

    ad->next = g_btn_event_adapters;
    g_btn_event_adapters = ad;
    ad = NULL;
  }

cleanup:
  if (ad) {
    C_MULTIPLATFORM_FREE(ad);
  }
  return rc;
}

/**
 * @brief Destroys a ui_button_base instance and cleans up its event adapters.
 * @param instance Button instance pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_button_destroy(void *instance) {
  struct ui_button_base *btn = (struct ui_button_base *)instance;
  struct btn_event_adapter *curr = g_btn_event_adapters;
  struct btn_event_adapter *prev = NULL;

  while (curr) {
    struct btn_event_adapter *next = curr->next;
    if (curr->btn == btn) {
      if (prev) {
        prev->next = next;
      } else {
        g_btn_event_adapters = next;
      }
      C_MULTIPLATFORM_FREE(curr);
    } else {
      prev = curr;
    }
    curr = next;
  }

  return ui_button_base_destroy(btn);
}

/* --- ui_input_base wrapper --- */
/**
 * @brief Instantiates a default ui_input_base component.
 * @param out_instance Receives allocated input pointer.
 * @param out_dom_node Receives input shadow root DOM node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_input_factory(void **out_instance,
                                    struct ui_dom_node **out_dom_node) {
  struct ui_input_base *inp = NULL;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  rc = ui_input_base_create(&inp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_input_base_get_component(inp, &comp);
  if (rc != UI_ERROR_NONE) {
    ui_input_base_destroy(inp);
    return rc;
  }

  *out_instance = inp;
  *out_dom_node = comp->shadow_root;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the ControlValueAccessor for a ui_input_base instance.
 * @param instance Input instance pointer.
 * @param out_cva Receives populated CVA vtable.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_input_get_cva(void *instance,
                                    struct ui_control_value_accessor *out_cva) {
  return ui_input_base_get_cva((struct ui_input_base *)instance, out_cva);
}

/**
 * @brief Sets a property on a ui_input_base component.
 * @param instance Input instance pointer.
 * @param key Property name.
 * @param value Stringified property value.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_input_set_prop(void *instance, const char *key,
                                     const char *value) {
  struct ui_input_base *inp = (struct ui_input_base *)instance;
  if (!inp || !key || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(key, "placeholder") == 0) {
    return ui_input_base_set_placeholder(inp, value);
  }
  if (strcmp(key, "type") == 0) {
    return ui_input_base_set_type(inp, value);
  }
  if (strcmp(key, "disabled") == 0) {
    int bval = 0;
    ui_error_t rc = ui_coerce_string_to_bool(value, &bval);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return ui_input_base_set_disabled(inp, bval);
  }
  if (strcmp(key, "text") == 0 || strcmp(key, "value") == 0) {
    return ui_input_base_set_text(inp, value);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a ui_input_base instance.
 * @param instance Input instance pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_input_destroy(void *instance) {
  return ui_input_base_destroy((struct ui_input_base *)instance);
}

/* --- ui_card_base wrapper --- */
/**
 * @brief Instantiates a default ui_card_base component.
 * @param out_instance Receives allocated card pointer.
 * @param out_dom_node Receives card shadow root DOM node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_card_factory(void **out_instance,
                                   struct ui_dom_node **out_dom_node) {
  struct ui_card_base *card = NULL;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  rc = ui_card_base_create(&card);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_card_base_get_component(card, &comp);
  if (rc != UI_ERROR_NONE) {
    ui_card_base_destroy(card);
    return rc;
  }

  *out_instance = card;
  *out_dom_node = comp->shadow_root;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets a property on a ui_card_base component.
 * @param instance Card instance pointer.
 * @param key Property name.
 * @param value Stringified property value.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_card_set_prop(void *instance, const char *key,
                                    const char *value) {
  struct ui_card_base *card = (struct ui_card_base *)instance;
  if (!card || !key || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(key, "title") == 0) {
    return ui_card_base_set_title(card, value);
  }
  if (strcmp(key, "subtitle") == 0) {
    return ui_card_base_set_subtitle(card, value);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Appends a child DOM node to a ui_card_base shadow root.
 * @param instance Card instance pointer.
 * @param child_node Child DOM node to append.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_card_append(void *instance,
                                  struct ui_dom_node *child_node) {
  struct ui_card_base *card = (struct ui_card_base *)instance;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  if (!card || !child_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_card_base_get_component(card, &comp);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_dom_node_append_child(comp->shadow_root, child_node);
}

/**
 * @brief Destroys a ui_card_base instance.
 * @param instance Card instance pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_card_destroy(void *instance) {
  return ui_card_base_destroy((struct ui_card_base *)instance);
}

/* --- ui_checkbox_base wrapper --- */
/**
 * @brief Instantiates a default ui_checkbox_base component.
 * @param out_instance Receives allocated checkbox pointer.
 * @param out_dom_node Receives checkbox shadow root DOM node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_checkbox_factory(void **out_instance,
                                       struct ui_dom_node **out_dom_node) {
  struct ui_checkbox_base *chk = NULL;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  rc = ui_checkbox_base_create(&chk);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_checkbox_base_get_component(chk, &comp);
  if (rc != UI_ERROR_NONE) {
    ui_checkbox_base_destroy(chk);
    return rc;
  }

  *out_instance = chk;
  *out_dom_node = comp->shadow_root;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the ControlValueAccessor for a ui_checkbox_base instance.
 * @param instance Checkbox instance pointer.
 * @param out_cva Receives populated CVA vtable.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t
def_checkbox_get_cva(void *instance,
                     struct ui_control_value_accessor *out_cva) {
  return ui_checkbox_base_get_cva((struct ui_checkbox_base *)instance, out_cva);
}

/**
 * @brief Sets a property on a ui_checkbox_base component.
 * @param instance Checkbox instance pointer.
 * @param key Property name.
 * @param value Stringified property value.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_checkbox_set_prop(void *instance, const char *key,
                                        const char *value) {
  struct ui_checkbox_base *chk = (struct ui_checkbox_base *)instance;
  if (!chk || !key || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(key, "label") == 0) {
    return ui_checkbox_base_set_label(chk, value);
  }
  if (strcmp(key, "checked") == 0) {
    int bval = 0;
    ui_error_t rc = ui_coerce_string_to_bool(value, &bval);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    return ui_checkbox_base_set_checked(chk, bval);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a ui_checkbox_base instance.
 * @param instance Checkbox instance pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_checkbox_destroy(void *instance) {
  return ui_checkbox_base_destroy((struct ui_checkbox_base *)instance);
}

/* --- ui_label_base wrapper --- */
/**
 * @brief Instantiates a default ui_label_base component.
 * @param out_instance Receives allocated label pointer.
 * @param out_dom_node Receives label shadow root DOM node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_label_factory(void **out_instance,
                                    struct ui_dom_node **out_dom_node) {
  struct ui_label_base *lbl = NULL;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  rc = ui_label_base_create(&lbl);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_label_base_get_component(lbl, &comp);
  if (rc != UI_ERROR_NONE) {
    ui_label_base_destroy(lbl);
    return rc;
  }

  *out_instance = lbl;
  *out_dom_node = comp->shadow_root;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets a property on a ui_label_base component.
 * @param instance Label instance pointer.
 * @param key Property name.
 * @param value Stringified property value.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_label_set_prop(void *instance, const char *key,
                                     const char *value) {
  struct ui_label_base *lbl = (struct ui_label_base *)instance;
  if (!lbl || !key || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (strcmp(key, "text") == 0) {
    return ui_label_base_set_text(lbl, value);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a ui_label_base instance.
 * @param instance Label instance pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_label_destroy(void *instance) {
  return ui_label_base_destroy((struct ui_label_base *)instance);
}

/* --- ui_slider_base wrapper --- */
/**
 * @brief Instantiates a default ui_slider_base component.
 * @param out_instance Receives allocated slider pointer.
 * @param out_dom_node Receives slider shadow root DOM node.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_slider_factory(void **out_instance,
                                     struct ui_dom_node **out_dom_node) {
  struct ui_slider_base *sld = NULL;
  struct ui_control_value_accessor cva;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  rc = ui_slider_base_create(&sld, &cva);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_slider_base_get_component(sld, &comp);
  if (rc != UI_ERROR_NONE) {
    ui_slider_base_destroy(sld);
    return rc;
  }

  *out_instance = sld;
  *out_dom_node = comp->shadow_root;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the ControlValueAccessor for a ui_slider_base instance.
 * @param instance Slider instance pointer.
 * @param out_cva Receives populated CVA vtable.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t
def_slider_get_cva(void *instance, struct ui_control_value_accessor *out_cva) {
  struct ui_slider_base *sld = (struct ui_slider_base *)instance;
  struct ui_control_value_accessor cva;
  struct ui_slider_base *dummy = NULL;
  ui_error_t rc;

  /* Retrieve CVA via slider create/getter */
  if (!sld || !out_cva) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rc = ui_slider_base_create(&dummy, &cva);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = ui_slider_base_destroy(dummy);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_cva = cva;
  out_cva->component = sld;
  return UI_ERROR_NONE;
}

/**
 * @brief Destroys a ui_slider_base instance.
 * @param instance Slider instance pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_slider_destroy(void *instance) {
  return ui_slider_base_destroy((struct ui_slider_base *)instance);
}

/* --- Layout Primitives: row, column, grid, container --- */
/**
 * @brief Instantiates a styled layout DOM element container.
 * @param style_str CSS inline style string.
 * @param out_instance Receives allocated DOM node pointer.
 * @param out_dom_node Receives allocated DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t
def_layout_factory_internal(const char *style_str, void **out_instance,
                            struct ui_dom_node **out_dom_node) {
  struct ui_dom_node *node = NULL;
  ui_error_t rc;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_dom_node_set_tag_name(node, "div");
  if (rc != UI_ERROR_NONE) {
    ui_dom_node_destroy(node);
    return rc;
  }

  rc = ui_dom_node_set_attribute(node, "style", style_str);
  if (rc != UI_ERROR_NONE) {
    ui_dom_node_destroy(node);
    return rc;
  }

  *out_instance = node;
  *out_dom_node = node;
  return UI_ERROR_NONE;
}

/**
 * @brief Instantiates a flex-row layout container.
 * @param out_instance Receives allocated DOM node pointer.
 * @param out_dom_node Receives allocated DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_row_factory(void **out_instance,
                                  struct ui_dom_node **out_dom_node) {
  return def_layout_factory_internal("display: flex; flex-direction: row;",
                                     out_instance, out_dom_node);
}

/**
 * @brief Instantiates a flex-column layout container.
 * @param out_instance Receives allocated DOM node pointer.
 * @param out_dom_node Receives allocated DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_col_factory(void **out_instance,
                                  struct ui_dom_node **out_dom_node) {
  return def_layout_factory_internal("display: flex; flex-direction: column;",
                                     out_instance, out_dom_node);
}

/**
 * @brief Instantiates a CSS grid layout container.
 * @param out_instance Receives allocated DOM node pointer.
 * @param out_dom_node Receives allocated DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_grid_factory(void **out_instance,
                                   struct ui_dom_node **out_dom_node) {
  return def_layout_factory_internal("display: grid;", out_instance,
                                     out_dom_node);
}

/**
 * @brief Instantiates a block layout container.
 * @param out_instance Receives allocated DOM node pointer.
 * @param out_dom_node Receives allocated DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_container_factory(void **out_instance,
                                        struct ui_dom_node **out_dom_node) {
  return def_layout_factory_internal("display: block;", out_instance,
                                     out_dom_node);
}

/**
 * @brief Sets an attribute property on a layout DOM element.
 * @param instance DOM node pointer.
 * @param key Attribute key.
 * @param value Attribute value.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_dom_set_prop(void *instance, const char *key,
                                   const char *value) {
  struct ui_dom_node *node = (struct ui_dom_node *)instance;
  if (!node || !key || !value) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dom_node_set_attribute(node, key, value);
}

/**
 * @brief Appends a child DOM node to a layout DOM element.
 * @param instance Parent DOM node pointer.
 * @param child_node Child DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_dom_append(void *instance,
                                 struct ui_dom_node *child_node) {
  struct ui_dom_node *parent = (struct ui_dom_node *)instance;
  if (!parent || !child_node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dom_node_append_child(parent, child_node);
}

/**
 * @brief Destroys a layout DOM element.
 * @param instance DOM node pointer.
 * @return UI_ERROR_NONE on success, or error code.
 */
static ui_error_t def_dom_destroy(void *instance) {
  return ui_dom_node_destroy((struct ui_dom_node *)instance);
}

ui_error_t ui_component_registry_register_defaults(
    struct ui_component_registry *registry) {
  ui_error_t rc;
  struct ui_component_vtable vt;

  if (!registry) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* ui_button_base */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_button_factory;
  vt.set_prop = def_button_set_prop;
  vt.attach_event = def_button_event;
  vt.destroy = def_button_destroy;
  rc = ui_component_registry_register(registry, "ui_button_base", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* ui_input_base */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_input_factory;
  vt.get_cva = def_input_get_cva;
  vt.set_prop = def_input_set_prop;
  vt.destroy = def_input_destroy;
  rc = ui_component_registry_register(registry, "ui_input_base", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* ui_card_base */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_card_factory;
  vt.set_prop = def_card_set_prop;
  vt.append_child = def_card_append;
  vt.destroy = def_card_destroy;
  rc = ui_component_registry_register(registry, "ui_card_base", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* ui_checkbox_base */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_checkbox_factory;
  vt.get_cva = def_checkbox_get_cva;
  vt.set_prop = def_checkbox_set_prop;
  vt.destroy = def_checkbox_destroy;
  rc = ui_component_registry_register(registry, "ui_checkbox_base", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* ui_label_base */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_label_factory;
  vt.set_prop = def_label_set_prop;
  vt.destroy = def_label_destroy;
  rc = ui_component_registry_register(registry, "ui_label_base", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* ui_slider_base */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_slider_factory;
  vt.get_cva = def_slider_get_cva;
  vt.destroy = def_slider_destroy;
  rc = ui_component_registry_register(registry, "ui_slider_base", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Layout: row */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_row_factory;
  vt.set_prop = def_dom_set_prop;
  vt.append_child = def_dom_append;
  vt.destroy = def_dom_destroy;
  rc = ui_component_registry_register(registry, "row", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Layout: column */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_col_factory;
  vt.set_prop = def_dom_set_prop;
  vt.append_child = def_dom_append;
  vt.destroy = def_dom_destroy;
  rc = ui_component_registry_register(registry, "column", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Layout: grid */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_grid_factory;
  vt.set_prop = def_dom_set_prop;
  vt.append_child = def_dom_append;
  vt.destroy = def_dom_destroy;
  rc = ui_component_registry_register(registry, "grid", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  /* Layout: container */
  memset(&vt, 0, sizeof(vt));
  vt.factory = def_container_factory;
  vt.set_prop = def_dom_set_prop;
  vt.append_child = def_dom_append;
  vt.destroy = def_dom_destroy;
  rc = ui_component_registry_register(registry, "container", &vt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return UI_ERROR_NONE;
}
