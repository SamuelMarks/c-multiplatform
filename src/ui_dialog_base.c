/**
 * @file ui_dialog_base.c
 * @brief ui_dialog_base.c implementation.
 */
/* clang-format off */
#include "ui_dialog_base.h"
#include "ui_internal_mem.h"
#include "ui_css_parser.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#if defined(_MSC_VER)
/* MSVC Safe CRT */
#endif

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection selector for dialog base unit tests. */
int g_dialog_mock_fail = 0;

/**
 * @brief Mock wrapper for ui_component_set_default_style.
 * @param comp Target component.
 * @param sheet Parsed CSS stylesheet.
 * @return UI_ERROR_NONE or simulated error.
 */
static ui_error_t
mock_dialog_component_set_default_style(struct ui_component *comp,
                                        struct ui_css_stylesheet *sheet) {
  if (g_dialog_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_component_set_default_style)(comp, sheet);
}
#undef ui_component_set_default_style
/** @cond */
#define ui_component_set_default_style mock_dialog_component_set_default_style
/** @endcond */

/**
 * @brief Mock wrapper for ui_overlay_director_unmount.
 * @param director Overlay director instance.
 * @param overlay Mounted overlay handle.
 * @return UI_ERROR_NONE or simulated error after unmounting.
 */
static ui_error_t
mock_dialog_overlay_director_unmount(struct ui_overlay_director *director,
                                     struct ui_overlay *overlay) {
  if (g_dialog_mock_fail == 2) {
    return ui_error_coalesce_destroy(
        UI_ERROR_UNKNOWN, (ui_overlay_director_unmount)(director, overlay));
  }
  return (ui_overlay_director_unmount)(director, overlay);
}
#undef ui_overlay_director_unmount
/** @cond */
#define ui_overlay_director_unmount mock_dialog_overlay_director_unmount
/** @endcond */
#endif

/** @brief Default CSS stylesheet for dialog base component */
static const char *ui_dialog_base_default_css =
    "dialog[role=\"dialog\"] { "
    "background: var(--dialog-bg, #fff); "
    "border: var(--dialog-border, none); "
    "border-radius: var(--dialog-border-radius, 8px); "
    "padding: var(--dialog-padding, 24px); "
    "box-shadow: var(--dialog-shadow, 0 4px 6px rgba(0,0,0,0.1)); "
    "position: relative; "
    "z-index: 100; "
    "}";

/**
 * @struct ui_dialog_base
 * @struct ui_dialog_base
 * @brief Internal representation of a dialog component.
 */
struct ui_dialog_base {
  /* @brief The base component. */
  struct ui_component *component; /**< component */
  /* @brief The content component mounted inside. */
  struct ui_component *content_component; /**< content_component */
  /* @brief The overlay director handling layering. */
  struct ui_overlay_director *director; /**< director */
  /* @brief Focus manager to trap focus when open. */
  struct ui_focus_manager *focus_manager; /**< focus_manager */
  /* @brief Backdrop component. */
  struct ui_backdrop *backdrop; /**< backdrop */
  /* @brief The mounted overlay for the dialog. */
  struct ui_overlay *overlay; /**< overlay */
  /* @brief 1 if the dialog is open, 0 otherwise. */
  int is_open; /**< is_open */
  /* @brief Callback for dialog close events. */
  ui_dialog_on_close_t on_close; /**< on_close */
  /* @brief User data for the close callback. */
  void *user_data; /**< user_data */
  /* @brief Signal bound to the open state. */
  struct ui_signal *open_signal; /**< open_signal */
  /* @brief Computed signal for animation state. */
  struct ui_computed *animating_signal; /**< animating_signal */
};

/**
 * @brief ui_dialog_base_create.
 * @param out_dialog Parameter out_dialog.
 * @return Return value.
 */
ui_error_t ui_dialog_base_create(struct ui_dialog_base **out_dialog) {
  struct ui_dialog_base *dialog = NULL;
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_dom_node *root_node = NULL;
  struct ui_css_stylesheet *default_style = NULL;

  if (!out_dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dialog = (struct ui_dialog_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_dialog_base));
  if (!dialog) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(dialog, 0, sizeof(*dialog));

  rc = ui_component_create(&dialog->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_backdrop_create(&dialog->backdrop);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(root_node, "dialog");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "role", "dialog");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "aria-modal", "true");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "tabindex", "-1");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_css_parse_stylesheet(ui_dialog_base_default_css, &default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_component_set_default_style(dialog->component, default_style);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_style = NULL;

  dialog->component->shadow_root = root_node;
  root_node = NULL; /* Owned by component now */

  *out_dialog = dialog;
  return UI_ERROR_NONE;

cleanup:
  if (default_style) {
    rc =
        ui_error_coalesce_destroy(rc, ui_css_stylesheet_destroy(default_style));
  }
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (dialog->backdrop) {
    rc = ui_error_coalesce_destroy(rc, ui_backdrop_destroy(dialog->backdrop));
  }
  if (dialog->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(dialog->component));
  }
  C_MULTIPLATFORM_FREE(dialog);
  return rc;
}

/**
 * @brief Unmounts the dialog overlay if mounted.
 * @param dialog Parameter dialog.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t dialog_overlay_free(struct ui_dialog_base *dialog) {
  if (dialog->director && dialog->overlay) {
    struct ui_overlay *ov = dialog->overlay;
    dialog->overlay = NULL;
    return ui_overlay_director_unmount(dialog->director, ov);
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Pops the focus trap during teardown.
 * @param focus_manager Parameter focus_manager.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
dialog_pop_trap_destroy(struct ui_focus_manager *focus_manager) {
  return ui_focus_manager_pop_trap(focus_manager);
}

/**
 * @brief ui_dialog_base_destroy.
 * @param dialog Parameter dialog.
 * @return Return value.
 */
ui_error_t ui_dialog_base_destroy(struct ui_dialog_base *dialog) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dialog->content_component = NULL;

  if (dialog->is_open && dialog->director) {
    rc = ui_error_coalesce_destroy(rc, dialog_overlay_free(dialog));
  }

  if (dialog->is_open && dialog->focus_manager) {
    rc = ui_error_coalesce_destroy(
        rc, dialog_pop_trap_destroy(dialog->focus_manager));
  }

  if (dialog->backdrop) {
    rc = ui_error_coalesce_destroy(rc, ui_backdrop_destroy(dialog->backdrop));
  }
  if (dialog->component) {
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(dialog->component));
  }

  C_MULTIPLATFORM_FREE(dialog);
  return rc;
}

/**
 * @brief ui_dialog_base_set_content.
 * @param dialog Parameter dialog.
 * @param content Parameter content.
 * @return Return value.
 */
ui_error_t ui_dialog_base_set_content(struct ui_dialog_base *dialog,
                                      struct ui_component *content) {
  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dialog->content_component = content;
  if (content) {
    return ui_component_mount(content, dialog->component->shadow_root);
  }

  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_set_overlay_director.
 * @param dialog Parameter dialog.
 * @param director Parameter director.
 * @return Return value.
 */
ui_error_t
ui_dialog_base_set_overlay_director(struct ui_dialog_base *dialog,
                                    struct ui_overlay_director *director) {
  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  dialog->director = director;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_set_focus_manager.
 * @param dialog Parameter dialog.
 * @param focus_manager Parameter focus_manager.
 * @return Return value.
 */
ui_error_t
ui_dialog_base_set_focus_manager(struct ui_dialog_base *dialog,
                                 struct ui_focus_manager *focus_manager) {
  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  dialog->focus_manager = focus_manager;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_set_open.
 * @param dialog Parameter dialog.
 * @param is_open Parameter is_open.
 * @return Return value.
 */
ui_error_t ui_dialog_base_set_open(struct ui_dialog_base *dialog, int is_open) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (dialog->is_open == is_open) {
    return UI_ERROR_NONE;
  }

  if (is_open) {
    if (dialog->director) {
      /* Use a high z-index for dialogs by default */
      rc = ui_overlay_director_mount_component(
          dialog->director, dialog->component, 1000, &dialog->overlay);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }

    if (dialog->focus_manager) {
      rc = ui_focus_manager_push_trap(dialog->focus_manager,
                                      dialog->component->shadow_root);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
  } else {
    if (dialog->focus_manager) {
      rc = ui_focus_manager_pop_trap(dialog->focus_manager);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
    rc = dialog_overlay_free(dialog);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  dialog->is_open = is_open;
  return UI_ERROR_NONE;

cleanup:
  rc = ui_error_coalesce_destroy(rc, dialog_overlay_free(dialog));
  return rc;
}

/**
 * @brief ui_dialog_base_is_open.
 * @param dialog Parameter dialog.
 * @param out_is_open Parameter out_is_open.
 * @return Return value.
 */
ui_error_t ui_dialog_base_is_open(const struct ui_dialog_base *dialog,
                                  int *out_is_open) {
  if (!dialog || !out_is_open) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_is_open = dialog->is_open;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_set_on_close.
 * @param dialog Parameter dialog.
 * @param on_close Parameter on_close.
 * @param user_data Parameter user_data.
 * @return Return value.
 */
ui_error_t ui_dialog_base_set_on_close(struct ui_dialog_base *dialog,
                                       ui_dialog_on_close_t on_close,
                                       void *user_data) {
  if (!dialog) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  dialog->on_close = on_close;
  dialog->user_data = user_data;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_process_event.
 * @param dialog Parameter dialog.
 * @param event Parameter event.
 * @param timestamp_ms Parameter timestamp_ms.
 * @return Return value.
 */
ui_error_t ui_dialog_base_process_event(struct ui_dialog_base *dialog,
                                        const struct ui_event *event,
                                        double timestamp_ms) {
  int should_dismiss = 0;
  ui_error_t rc;

  if (timestamp_ms > 0.0) {
  }

  if (!dialog || !event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!dialog->is_open) {
    return UI_ERROR_NONE;
  }

  /* In a real engine, content dimensions would come from the layout tree.
     For headless testing, we pass dummy bounds (0,0,0,0) or rely on Escape key.
   */
  rc = ui_backdrop_process_event(dialog->backdrop, event, 0.0f, 0.0f, 0.0f,
                                 0.0f, &should_dismiss);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (should_dismiss) {
    if (dialog->on_close) {
      rc = dialog->on_close(dialog, dialog->user_data);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    } else {
      /* Default behavior if no listener is attached: close it */
      return ui_dialog_base_set_open(dialog, 0);
    }
  }

  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_get_component.
 * @param dialog Parameter dialog.
 * @param out_component Parameter out_component.
 * @return Return value.
 */
ui_error_t ui_dialog_base_get_component(struct ui_dialog_base *dialog,
                                        struct ui_component **out_component) {
  if (!dialog || !out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = dialog->component;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_bind_open.
 * @param widget Parameter widget.
 * @param open_signal Parameter open_signal.
 * @return Return value.
 */
ui_error_t ui_dialog_base_bind_open(struct ui_dialog_base *widget,
                                    struct ui_signal *open_signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->open_signal = open_signal;
  return UI_ERROR_NONE;
}

/**
 * @brief ui_dialog_base_get_animating_signal.
 * @param widget Parameter widget.
 * @param out_animating Parameter out_animating.
 * @return Return value.
 */
ui_error_t
ui_dialog_base_get_animating_signal(struct ui_dialog_base *widget,
                                    struct ui_computed **out_animating) {
  if (!widget || !out_animating) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_animating = widget->animating_signal;
  return UI_ERROR_NONE;
}
