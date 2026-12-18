/**
 * @file oauth2_controller.c
 * @brief Route registration, hit-test click dispatch, demo sequencer, and
 * layout rendering controller for the OAuth2 sync flow example.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "oauth2_controller.h"
#include "views.h"
#include "ui_component.h"
#include "ui_cssom_view.h"
#include "ui_dom_node.h"
#include "ui_layout.h"
#include "ui_renderer.h"
#include "ui_router.h"
#include "ui_test_visual.h"
#include "ui_window_backend.h"
/* clang-format on */

/**
 * @brief CSS stylesheet fragments for the OAuth2 sync flow GUI.
 */
static const char *APP_CSS_PARTS[] = {
    "body { width: 900px; height: 650px; display: flex; flex-direction: "
    "column; margin: 0; padding: 0; } ",
    "#router-outlet { display: flex; flex-direction: column; width: 100%; "
    "flex-grow: 1; } ",
    ".login-card { display: flex; flex-direction: column; width: 868px; "
    "height: 618px; padding: 24px; box-sizing: border-box; } ",
    ".profile-container { display: flex; flex-direction: column; width: 868px; "
    "height: 618px; padding: 24px; box-sizing: border-box; } ",
    ".admin-directory-container { display: flex; flex-direction: column; "
    "width: 868px; height: 618px; padding: 24px; box-sizing: border-box; } ",
    ".user-detail-container { display: flex; flex-direction: column; width: "
    "868px; height: 618px; padding: 24px; box-sizing: border-box; } ",
    ".login-title { width: 820px; height: 44px; margin-bottom: 16px; } ",
    ".profile-user { width: 820px; height: 44px; margin-bottom: 16px; } ",
    ".admin-dir-title { width: 600px; height: 44px; } ",
    ".user-detail-title { width: 820px; height: 44px; margin-bottom: 16px; } ",
    ".mode-control-container { display: flex; flex-direction: row; width: "
    "820px; height: 44px; margin-bottom: 12px; } ",
    ".backend-url-group { display: flex; flex-direction: row; width: 820px; "
    "height: 44px; margin-bottom: 12px; } ",
    ".credentials-group { display: flex; flex-direction: row; width: 820px; "
    "height: 44px; margin-bottom: 12px; } ",
    ".quick-accounts { display: flex; flex-direction: row; width: 820px; "
    "height: 44px; margin-bottom: 12px; } ",
    ".admin-toolbar { display: flex; flex-direction: row; width: 820px; "
    "height: 44px; margin-bottom: 12px; } ",
    ".mode-toggle-btn { width: 180px; height: 38px; margin-right: 12px; } ",
    ".quick-chip-admin { width: 160px; height: 38px; margin-right: 12px; } ",
    ".quick-chip-alice { width: 160px; height: 38px; margin-right: 12px; } ",
    ".login-submit-btn { width: 180px; height: 40px; margin-top: 12px; } ",
    ".profile-save-btn { width: 180px; height: 38px; margin-right: 12px; } ",
    ".admin-directory-btn { width: 180px; height: 38px; margin-right: 12px; } ",
    ".sync-changes-btn { width: 180px; height: 38px; } ",
    ".back-to-profile-btn { width: 180px; height: 38px; margin-top: 12px; } ",
    ".back-to-directory-btn { width: 180px; height: 38px; margin-top: 12px; } ",
    ".backend-url-input { width: 320px; height: 36px; margin-right: 12px; } ",
    ".login-input { width: 240px; height: 36px; margin-right: 12px; } ",
    ".profile-bio-input { width: 600px; height: 80px; margin-bottom: 12px; } ",
    ".mode-indicator { width: 140px; height: 32px; margin-right: 12px; } ",
    ".profile-role { width: 120px; height: 32px; margin-right: 12px; } ",
    ".profile-sync-status { width: 120px; height: 32px; margin-right: 12px; } ",
    ".ui-dl-container { display: flex; flex-direction: column; width: 820px; "
    "height: 360px; } ",
    ".ui-dl-row { display: flex; flex-direction: row; width: 820px; height: "
    "36px; margin-bottom: 6px; } ",
    ".ui-dl-term { width: 240px; height: 32px; margin-right: 12px; } ",
    ".ui-dl-desc { width: 550px; height: 32px; } ",
    NULL};

ui_error_t oauth2_ctrl_build_app_css(char *buffer, size_t buffer_size) {
  size_t i;
  if (!buffer || buffer_size == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  buffer[0] = '\0';
  for (i = 0; APP_CSS_PARTS[i] != NULL; ++i) {
#if defined(_MSC_VER)
    strcat_s(buffer, buffer_size, APP_CSS_PARTS[i]);
#else
    strncat(buffer, APP_CSS_PARTS[i], buffer_size - strlen(buffer) - 1);
#endif
  }
  return UI_ERROR_NONE;
}

ui_error_t oauth2_ctrl_setup_routes(struct ui_router *router,
                                    struct app_state *state) {
  ui_error_t err;

  err = ui_router_add_route(router, "/login", oauth2_view_login_factory, state);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_router_add_route(router, "/profile", oauth2_view_profile_factory,
                            state);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_router_add_route(router, "/admin",
                            oauth2_view_admin_directory_factory, state);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_router_add_route(router, "/users/:id",
                            oauth2_view_user_detail_factory, state);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Detaches all child DOM nodes from a parent container without freeing
 * them.
 * @param parent Container node to clear.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t clear_dom_children(struct ui_dom_node *parent) {
  ui_error_t err;
  if (!parent) {
    return UI_ERROR_NONE;
  }
  while (parent->first_child != NULL) {
    err = ui_dom_node_remove_child(parent, parent->first_child);
    if (err != UI_ERROR_NONE) {
      return err;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t oauth2_ctrl_clear_dom_children_destroy(struct ui_dom_node *parent) {
  return clear_dom_children(parent);
}

ui_error_t oauth2_ctrl_mount_active_route_view(struct ui_router *router,
                                               struct ui_dom_node *outlet) {
  struct ui_component *curr_comp = NULL;
  ui_error_t err;

  err = clear_dom_children(outlet);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_router_get_current(router, &curr_comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (curr_comp != NULL) {
    err = ui_component_mount(curr_comp, outlet);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    if (curr_comp->shadow_root != NULL &&
        curr_comp->shadow_root->parent != outlet) {
      err = ui_dom_node_append_child(outlet, curr_comp->shadow_root);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    }
  }

  return UI_ERROR_NONE;
}

ui_error_t oauth2_ctrl_draw_layout_node(struct ui_renderer_backend *renderer,
                                        struct ui_layout_node *node) {
  struct ui_dom_rect rect;
  struct ui_color fill_color;
  struct ui_color border_color;
  struct ui_layout_node *child;
  const char *id = NULL;
  const char *cls = NULL;
  const char *tag = NULL;
  int has_border = 0;
  ui_error_t err;

  fill_color.r = 0.0f;
  fill_color.g = 0.0f;
  fill_color.b = 0.0f;
  fill_color.a = 0.0f;

  border_color.r = 0.8f;
  border_color.g = 0.8f;
  border_color.b = 0.8f;
  border_color.a = 1.0f;

  err = ui_cssom_view_get_bounding_client_rect(node, &rect);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (node->dom_node) {
    ui_error_t id_err;
    ui_error_t cls_err;
    tag = node->dom_node->tag_name;
    id_err = ui_dom_node_get_attribute(node->dom_node, "id", &id);
    if (id_err != UI_ERROR_NONE) {
      if (id_err == UI_ERROR_OUT_OF_MEMORY) {
        return id_err;
      }
      id = NULL;
    }
    if (id != NULL) {
      /* optional id inspected */
    }
    cls_err = ui_dom_node_get_attribute(node->dom_node, "class", &cls);
    if (cls_err != UI_ERROR_NONE) {
      if (cls_err == UI_ERROR_OUT_OF_MEMORY) {
        return cls_err;
      }
      cls = NULL;
    }

    if (tag && strcmp(tag, "body") == 0) {
      fill_color.r = 0.94f;
      fill_color.g = 0.95f;
      fill_color.b = 0.97f;
      fill_color.a = 1.0f;
    } else if (cls && (strcmp(cls, "login-card") == 0 ||
                       strcmp(cls, "profile-container") == 0 ||
                       strcmp(cls, "admin-directory-container") == 0 ||
                       strcmp(cls, "user-detail-container") == 0)) {
      fill_color.r = 1.0f;
      fill_color.g = 1.0f;
      fill_color.b = 1.0f;
      fill_color.a = 1.0f;
      border_color.r = 0.82f;
      border_color.g = 0.85f;
      border_color.b = 0.90f;
      has_border = 1;
    } else if (cls && (strcmp(cls, "login-title") == 0 ||
                       strcmp(cls, "profile-user") == 0 ||
                       strcmp(cls, "admin-dir-title") == 0 ||
                       strcmp(cls, "user-detail-title") == 0)) {
      fill_color.r = 0.12f;
      fill_color.g = 0.16f;
      fill_color.b = 0.23f;
      fill_color.a = 1.0f;
    } else if (cls && (strcmp(cls, "login-submit-btn") == 0 ||
                       strcmp(cls, "profile-save-btn") == 0 ||
                       strcmp(cls, "sync-changes-btn") == 0)) {
      fill_color.r = 0.15f;
      fill_color.g = 0.45f;
      fill_color.b = 0.92f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.10f;
      border_color.g = 0.35f;
      border_color.b = 0.80f;
    } else if (cls && (strcmp(cls, "quick-chip-admin") == 0 ||
                       strcmp(cls, "quick-chip-alice") == 0)) {
      fill_color.r = 0.88f;
      fill_color.g = 0.91f;
      fill_color.b = 1.0f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.65f;
      border_color.g = 0.75f;
      border_color.b = 0.95f;
    } else if (cls && strcmp(cls, "mode-toggle-btn") == 0) {
      fill_color.r = 0.10f;
      fill_color.g = 0.65f;
      fill_color.b = 0.40f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.08f;
      border_color.g = 0.50f;
      border_color.b = 0.30f;
    } else if (cls && (strcmp(cls, "mode-indicator") == 0 ||
                       strcmp(cls, "profile-role") == 0 ||
                       strcmp(cls, "profile-sync-status") == 0 ||
                       strcmp(cls, "dl-status-badge") == 0)) {
      fill_color.r = 0.90f;
      fill_color.g = 0.93f;
      fill_color.b = 0.96f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.75f;
      border_color.g = 0.80f;
      border_color.b = 0.85f;
    } else if (cls && (strcmp(cls, "backend-url-input") == 0 ||
                       strcmp(cls, "login-input") == 0 ||
                       strcmp(cls, "profile-bio-input") == 0)) {
      fill_color.r = 0.98f;
      fill_color.g = 0.98f;
      fill_color.b = 1.0f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.78f;
      border_color.g = 0.82f;
      border_color.b = 0.88f;
    } else if (cls && (strcmp(cls, "admin-directory-btn") == 0 ||
                       strcmp(cls, "back-to-profile-btn") == 0 ||
                       strcmp(cls, "back-to-directory-btn") == 0)) {
      fill_color.r = 0.35f;
      fill_color.g = 0.40f;
      fill_color.b = 0.50f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.25f;
      border_color.g = 0.30f;
      border_color.b = 0.40f;
    } else if (cls && strcmp(cls, "ui-dl-row") == 0) {
      fill_color.r = 0.96f;
      fill_color.g = 0.97f;
      fill_color.b = 0.99f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.88f;
      border_color.g = 0.90f;
      border_color.b = 0.94f;
    } else if (cls && strcmp(cls, "ui-dl-term") == 0) {
      fill_color.r = 0.90f;
      fill_color.g = 0.93f;
      fill_color.b = 0.98f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.82f;
      border_color.g = 0.85f;
      border_color.b = 0.90f;
    } else if (cls && strcmp(cls, "ui-dl-desc") == 0) {
      fill_color.r = 0.98f;
      fill_color.g = 0.98f;
      fill_color.b = 0.99f;
      fill_color.a = 1.0f;
      has_border = 1;
      border_color.r = 0.88f;
      border_color.g = 0.90f;
      border_color.b = 0.94f;
    } else if (tag && strcmp(tag, "button") == 0) {
      fill_color.r = 0.25f;
      fill_color.g = 0.45f;
      fill_color.b = 0.85f;
      fill_color.a = 1.0f;
      has_border = 1;
    }
  }

  if (fill_color.a > 0.0f && rect.width > 0 && rect.height > 0) {
    err =
        renderer->draw_rect(renderer, (float)rect.x, (float)rect.y,
                            (float)rect.width, (float)rect.height, fill_color);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    if (has_border) {
      err = renderer->draw_border(renderer, (float)rect.x, (float)rect.y,
                                  (float)rect.width, (float)rect.height, 1.5f,
                                  border_color);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    }
  }

  child = node->first_child;
  while (child) {
    err = oauth2_ctrl_draw_layout_node(renderer, child);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    child = child->next_sibling;
  }

  return UI_ERROR_NONE;
}

ui_error_t
oauth2_ctrl_maybe_save_screenshot(struct ui_renderer_backend *renderer,
                                  int width, int height) {
  const char *shot_path = NULL;
  unsigned char *pixels = NULL;
  unsigned char *row_tmp = NULL;
  int w = width;
  int h = height;
  int row;
  ui_error_t err = UI_ERROR_NONE;
#if defined(_MSC_VER)
  char *env_val = NULL;
  size_t env_len = 0;
  if (_dupenv_s(&env_val, &env_len, "UI_SCREENSHOT_PATH") == 0 &&
      env_val != NULL) {
    shot_path = env_val;
  }
#else
  shot_path = getenv("UI_SCREENSHOT_PATH");
#endif

  if (!shot_path) {
    goto cleanup;
  }

  if (!renderer || !renderer->read_pixels || w <= 0 || h <= 0) {
    err = UI_ERROR_INVALID_ARGUMENT;
    goto cleanup;
  }

  pixels = (unsigned char *)malloc((size_t)w * (size_t)h * 4);
  if (!pixels) {
    err = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  err = renderer->read_pixels(renderer, w, h, pixels);
  if (err != UI_ERROR_NONE) {
    goto cleanup;
  }

  row_tmp = (unsigned char *)malloc((size_t)w * 4);
  if (row_tmp) {
    for (row = 0; row < h / 2; ++row) {
      unsigned char *top = pixels + (size_t)row * (size_t)w * 4;
      unsigned char *bot = pixels + (size_t)(h - 1 - row) * (size_t)w * 4;
      memcpy(row_tmp, top, (size_t)w * 4);
      memcpy(top, bot, (size_t)w * 4);
      memcpy(bot, row_tmp, (size_t)w * 4);
    }
    free(row_tmp);
    row_tmp = NULL;
  }

  err = ui_visual_write_heatmap_to_disk(shot_path, pixels, w, h);
  if (err != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  if (row_tmp) {
    free(row_tmp);
  }
  if (pixels) {
    free(pixels);
  }
#if defined(_MSC_VER)
  if (env_val) {
    free(env_val);
  }
#endif
  return err;
}

/**
 * @brief Recursively hit-tests the layout tree to identify which element was
 * clicked.
 * @param node Layout node to test.
 * @param x Mouse X coordinate.
 * @param y Mouse Y coordinate.
 * @param out_target Pointer to receive the hit layout node.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t hit_test_layout_node(struct ui_layout_node *node, float x,
                                       float y,
                                       struct ui_layout_node **out_target) {
  struct ui_dom_rect rect;
  struct ui_layout_node *child;
  struct ui_layout_node *hit;
  ui_error_t err;

  *out_target = NULL;
  if (!node) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_cssom_view_get_bounding_client_rect(node, &rect);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (x < (float)rect.x || x > (float)(rect.x + rect.width) ||
      y < (float)rect.y || y > (float)(rect.y + rect.height)) {
    return UI_ERROR_NONE;
  }

  child = node->first_child;
  while (child) {
    err = hit_test_layout_node(child, x, y, &hit);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    if (hit) {
      *out_target = hit;
      return UI_ERROR_NONE;
    }
    child = child->next_sibling;
  }

  *out_target = node;
  return UI_ERROR_NONE;
}

/**
 * @brief Navigates to `route` and mounts the active view into `outlet`.
 *
 * @param router Router instance.
 * @param outlet Outlet container node.
 * @param route Destination route path.
 * @param out_needs_layout Output flag set to 1 on success.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t navigate_and_mount(struct ui_router *router,
                                     struct ui_dom_node *outlet,
                                     const char *route, int *out_needs_layout) {
  ui_error_t err;
  err = ui_router_navigate(router, route);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = oauth2_ctrl_mount_active_route_view(router, outlet);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  *out_needs_layout = 1;
  return UI_ERROR_NONE;
}

ui_error_t oauth2_ctrl_handle_click(struct app_state *state,
                                    struct ui_router *router,
                                    struct ui_dom_node *outlet,
                                    struct ui_layout_node *layout_root, float x,
                                    float y, int *out_needs_layout) {
  struct ui_layout_node *target = NULL;
  const char *id = NULL;
  const char *cls = NULL;
  const char *user_id = NULL;
  char route_buf[64];
  size_t synced = 0;
  ui_error_t hit_err;
  ui_error_t id_err;
  ui_error_t cls_err;
  ui_error_t err;

  *out_needs_layout = 0;
  if (!layout_root) {
    return UI_ERROR_NONE;
  }

  hit_err = hit_test_layout_node(layout_root, x, y, &target);
  if (hit_err != UI_ERROR_NONE) {
    return hit_err;
  }
  if (!target || !target->dom_node) {
    return UI_ERROR_NONE;
  }

  id_err = ui_dom_node_get_attribute(target->dom_node, "id", &id);
  if (id_err != UI_ERROR_NONE) {
    if (id_err == UI_ERROR_OUT_OF_MEMORY) {
      return id_err;
    }
    id = NULL;
  }
  cls_err = ui_dom_node_get_attribute(target->dom_node, "class", &cls);
  if (cls_err != UI_ERROR_NONE) {
    if (cls_err == UI_ERROR_OUT_OF_MEMORY) {
      return cls_err;
    }
    cls = NULL;
  }

  if ((id && strcmp(id, "mode-toggle-btn") == 0) ||
      (cls && strcmp(cls, "mode-toggle-btn") == 0)) {
    err = oauth2_view_toggle_mode(state);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    return navigate_and_mount(router, outlet, "/login", out_needs_layout);
  }
  if (id && strcmp(id, "quick-admin-btn") == 0) {
    err = oauth2_view_submit_login(state, "admin", "password");
    if (err != UI_ERROR_NONE) {
      if (err != UI_ERROR_UNSUPPORTED) {
        return err;
      }
      return UI_ERROR_NONE;
    }
    return navigate_and_mount(router, outlet, "/profile", out_needs_layout);
  }
  if (id && (strcmp(id, "quick-alice-btn") == 0 ||
             strcmp(id, "login-submit-btn") == 0)) {
    err = oauth2_view_submit_login(state, "offline_alice", "password");
    if (err != UI_ERROR_NONE) {
      if (err != UI_ERROR_UNSUPPORTED) {
        return err;
      }
      return UI_ERROR_NONE;
    }
    return navigate_and_mount(router, outlet, "/profile", out_needs_layout);
  }
  if (id && strcmp(id, "save-profile-btn") == 0) {
    err = oauth2_view_save_profile(state, "Updated bio from GUI!");
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = oauth2_ctrl_mount_active_route_view(router, outlet);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    *out_needs_layout = 1;
    return UI_ERROR_NONE;
  }
  if (id && strcmp(id, "view-admin-btn") == 0) {
    return navigate_and_mount(router, outlet, "/admin", out_needs_layout);
  }
  if (id && (strcmp(id, "sync-changes-btn") == 0 ||
             strcmp(id, "admin-sync-btn") == 0)) {
    err = oauth2_view_sync_changes(state, &synced);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = oauth2_ctrl_mount_active_route_view(router, outlet);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    *out_needs_layout = 1;
    return UI_ERROR_NONE;
  }
  if (id && (strcmp(id, "back-profile-btn") == 0 ||
             strcmp(id, "back-to-profile-btn") == 0)) {
    return navigate_and_mount(router, outlet, "/profile", out_needs_layout);
  }
  if (id && strcmp(id, "back-to-directory-btn") == 0) {
    return navigate_and_mount(router, outlet, "/admin", out_needs_layout);
  }

  {
    ui_error_t uid_err;
    uid_err =
        ui_dom_node_get_attribute(target->dom_node, "data-user-id", &user_id);
    if (uid_err != UI_ERROR_NONE) {
      if (uid_err == UI_ERROR_OUT_OF_MEMORY) {
        return uid_err;
      }
      user_id = NULL;
    }
    if (!user_id && target->parent && target->parent->dom_node) {
      ui_error_t puid_err;
      puid_err = ui_dom_node_get_attribute(target->parent->dom_node,
                                           "data-user-id", &user_id);
      if (puid_err != UI_ERROR_NONE) {
        if (puid_err == UI_ERROR_OUT_OF_MEMORY) {
          return puid_err;
        }
        user_id = NULL;
      }
    }
    if (user_id != NULL) {
#if defined(_MSC_VER)
      sprintf_s(route_buf, sizeof(route_buf), "/users/%s", user_id);
#else
      sprintf(route_buf, "/users/%s", user_id);
#endif
      return navigate_and_mount(router, outlet, route_buf, out_needs_layout);
    }
  }

  return UI_ERROR_NONE;
}

ui_error_t oauth2_ctrl_step_demo(struct app_state *state,
                                 struct ui_router *router,
                                 struct ui_dom_node *router_outlet,
                                 int demo_frame, int *out_needs_layout) {
  size_t synced = 0;
  ui_error_t err;

  if (!state || !router || !router_outlet || !out_needs_layout) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (demo_frame == 90) {
    err = oauth2_view_submit_login(state, "admin", "admin123");
    if (err != UI_ERROR_NONE && err != UI_ERROR_UNSUPPORTED) {
      return err;
    }
    return navigate_and_mount(router, router_outlet, "/profile",
                              out_needs_layout);
  }
  if (demo_frame == 200) {
    err =
        oauth2_view_save_profile(state, "Platform Architect (Synced via GUI)");
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = oauth2_ctrl_mount_active_route_view(router, router_outlet);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    *out_needs_layout = 1;
    return UI_ERROR_NONE;
  }
  if (demo_frame == 320) {
    return navigate_and_mount(router, router_outlet, "/admin",
                              out_needs_layout);
  }
  if (demo_frame == 450) {
    err = oauth2_view_sync_changes(state, &synced);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = oauth2_ctrl_mount_active_route_view(router, router_outlet);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    *out_needs_layout = 1;
    return UI_ERROR_NONE;
  }
  if (demo_frame == 580) {
    return navigate_and_mount(router, router_outlet, "/users/1",
                              out_needs_layout);
  }
  return UI_ERROR_NONE;
}

ui_error_t oauth2_on_resize_callback(void *user_data, int width, int height) {
  struct oauth2_render_context *rctx =
      (struct oauth2_render_context *)user_data;
  ui_error_t err;
  struct ui_color bg;

  if (!rctx || !rctx->window_width || !rctx->window_height ||
      !rctx->needs_layout) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *rctx->window_width = (float)width;
  *rctx->window_height = (float)height;
  *rctx->needs_layout = 1;

  if (rctx->renderer && rctx->backend && rctx->window) {
    if (*rctx->layout_tree) {
      err = ui_layout_tree_destroy(*rctx->layout_tree);
      if (err != UI_ERROR_NONE) {
        return err;
      }
      *rctx->layout_tree = NULL;
    }
    err = ui_layout_tree_generate(rctx->root, rctx->stylesheet,
                                  rctx->layout_tree);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    if (*rctx->layout_tree) {
      err = ui_layout_solve_viewport(*rctx->layout_tree, *rctx->window_width,
                                     *rctx->window_height);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    }
    *rctx->needs_layout = 0;

    bg.r = 0.94f;
    bg.g = 0.95f;
    bg.b = 0.97f;
    bg.a = 1.0f;
    err = rctx->renderer->set_viewport(rctx->renderer, 0, 0,
                                       (int)*rctx->window_width,
                                       (int)*rctx->window_height);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = rctx->renderer->clear(rctx->renderer, bg);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    if (*rctx->layout_tree) {
      err = oauth2_ctrl_draw_layout_node(rctx->renderer, *rctx->layout_tree);
      if (err != UI_ERROR_NONE) {
        return err;
      }
    }
    err = rctx->renderer->flush(rctx->renderer);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = rctx->backend->swap_buffers(rctx->backend, rctx->window);
    if (err != UI_ERROR_NONE) {
      return err;
    }
  }
  return UI_ERROR_NONE;
}
