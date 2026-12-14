/**
 * @file views.c
 * @brief UI component factories for OAuth2 sync flow application views.
 */

/* clang-format off */
#include "views.h"
#include "app_state.h"
#include "ui_dl_list.h"
#include "ui_dom_node.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Helper mapping OAuth2 app errors to standard UI error codes.
 *
 * @param rc App error code.
 * @return Mapped `ui_error_t`.
 */
static ui_error_t map_app_error(enum oauth2_app_error rc) {
  switch (rc) {
  case OAUTH2_APP_OK:
    return UI_ERROR_NONE;
  case OAUTH2_APP_ERROR_INVALID_PARAM:
    return UI_ERROR_INVALID_ARGUMENT;
  case OAUTH2_APP_ERROR_MEMORY:
    return UI_ERROR_OUT_OF_MEMORY;
  case OAUTH2_APP_ERROR_NETWORK:
    return UI_ERROR_IO_FAILED;
  case OAUTH2_APP_ERROR_AUTH_FAILED:
  case OAUTH2_APP_ERROR_PERMISSION_DENIED:
    return UI_ERROR_UNSUPPORTED;
  case OAUTH2_APP_ERROR_NOT_FOUND:
    return UI_ERROR_NOT_FOUND;
  case OAUTH2_APP_ERROR_STORAGE_FAILED:
    return UI_ERROR_IO_FAILED;
  case OAUTH2_APP_ERROR_PARSE_FAILED:
    return UI_ERROR_PARSE_FAILED;
  default:
    return UI_ERROR_UNKNOWN;
  }
}

/**
 * @brief Destroys `comp` (including its `shadow_root` subtree) while preserving
 * `prev`.
 *
 * @param comp Component to destroy.
 * @param prev Primary failure code.
 * @return `prev` or destruction failure.
 */
static ui_error_t destroy_comp_with_err(struct ui_component *comp,
                                        ui_error_t prev) {
  ui_error_t d_err;
  d_err = ui_component_destroy(comp);
  if (d_err != UI_ERROR_NONE) {
    return d_err;
  }
  return prev;
}

/**
 * @brief Helper to create an element node with a tag and optional class.
 *
 * @param tag Element tag name.
 * @param class_name Optional CSS class attribute.
 * @param out_node Output pointer receiving created node.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t create_element_node(const char *tag, const char *class_name,
                                      struct ui_dom_node **out_node) {
  struct ui_dom_node *node;
  ui_error_t err;
  ui_error_t d_err;

  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &node);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_dom_node_set_tag_name(node, tag);
  if (err != UI_ERROR_NONE) {
    d_err = ui_dom_node_destroy(node);
    if (d_err != UI_ERROR_NONE) {
      return d_err;
    }
    return err;
  }

  if (class_name != NULL) {
    err = ui_dom_node_set_attribute(node, "class", class_name);
    if (err != UI_ERROR_NONE) {
      d_err = ui_dom_node_destroy(node);
      if (d_err != UI_ERROR_NONE) {
        return d_err;
      }
      return err;
    }
  }

  *out_node = node;
  return UI_ERROR_NONE;
}

/**
 * @brief Helper to create a text node with given text.
 *
 * @param text UTF-8 text content.
 * @param out_node Output pointer receiving created text node.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t create_text_node(const char *text,
                                   struct ui_dom_node **out_node) {
  struct ui_dom_node *node;
  ui_error_t err;
  ui_error_t d_err;

  err = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &node);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_dom_node_set_text_content(node, text != NULL ? text : "");
  if (err != UI_ERROR_NONE) {
    d_err = ui_dom_node_destroy(node);
    if (d_err != UI_ERROR_NONE) {
      return d_err;
    }
    return err;
  }

  *out_node = node;
  return UI_ERROR_NONE;
}

/**
 * @brief Creates an element node (with optional `id` and text child) and
 * appends it to `parent`.
 *
 * @param parent Non-NULL parent DOM node.
 * @param tag Element tag name.
 * @param class_name Optional CSS class attribute.
 * @param id_attr Optional `id` attribute.
 * @param text Optional text child content (NULL for no text child).
 * @param out_node Optional output pointer receiving created element.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t append_new_element(struct ui_dom_node *parent,
                                     const char *tag, const char *class_name,
                                     const char *id_attr, const char *text,
                                     struct ui_dom_node **out_node) {
  struct ui_dom_node *elem;
  struct ui_dom_node *txt;
  ui_error_t err;
  ui_error_t d_err;

  err = create_element_node(tag, class_name, &elem);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (id_attr != NULL) {
    err = ui_dom_node_set_attribute(elem, "id", id_attr);
    if (err != UI_ERROR_NONE) {
      d_err = ui_dom_node_destroy(elem);
      if (d_err != UI_ERROR_NONE) {
        return d_err;
      }
      return err;
    }
  }

  if (text != NULL) {
    err = create_text_node(text, &txt);
    if (err != UI_ERROR_NONE) {
      d_err = ui_dom_node_destroy(elem);
      if (d_err != UI_ERROR_NONE) {
        return d_err;
      }
      return err;
    }
    err = ui_dom_node_append_child(elem, txt);
    if (err != UI_ERROR_NONE) {
      d_err = ui_dom_node_destroy(txt);
      if (d_err != UI_ERROR_NONE) {
        return d_err;
      }
      d_err = ui_dom_node_destroy(elem);
      if (d_err != UI_ERROR_NONE) {
        return d_err;
      }
      return err;
    }
  }

  err = ui_dom_node_append_child(parent, elem);
  if (err != UI_ERROR_NONE) {
    d_err = ui_dom_node_destroy(elem);
    if (d_err != UI_ERROR_NONE) {
      return d_err;
    }
    return err;
  }

  if (out_node != NULL) {
    *out_node = elem;
  }
  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_login_factory(const struct ui_route_request *req,
                                     void *user_data,
                                     struct ui_component **out_screen) {
  struct app_state *state = (struct app_state *)user_data;
  struct ui_component *comp;
  struct ui_dom_node *card;
  struct ui_dom_node *mode_container;
  struct ui_dom_node *mode_label;
  struct ui_dom_node *mode_checkbox;
  struct ui_dom_node *backend_url_group;
  struct ui_dom_node *url_label;
  struct ui_dom_node *url_input;
  struct ui_dom_node *cred_group;
  struct ui_dom_node *user_input;
  struct ui_dom_node *pass_input;
  struct ui_dom_node *quick_group;
  const char *curr_backend_url = NULL;
  enum oauth2_app_error url_rc;
  ui_error_t err;

  if (req != NULL) {
    /* req validated */
  }
  if (user_data == NULL || out_screen == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_component_create(&comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = create_element_node("div", "login-card", &card);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  comp->shadow_root = card;

  /* Title */
  err = append_new_element(card, "h1", "login-title", NULL,
                           "OAuth2 Authentication Flow", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  /* Mode control container (Checkbox & toggle switch) */
  err = append_new_element(card, "div", "mode-control-container", NULL, NULL,
                           &mode_container);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(mode_container, "label", "mode-label", NULL,
                           "Online Mode: ", &mode_label);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = ui_dom_node_set_attribute(mode_label, "for", "mode-toggle-checkbox");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(mode_container, "input", "mode-checkbox",
                           "mode-toggle-checkbox", NULL, &mode_checkbox);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = ui_dom_node_set_attribute(mode_checkbox, "type", "checkbox");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  if (state->mode == OAUTH2_MODE_ONLINE) {
    err = ui_dom_node_set_attribute(mode_checkbox, "checked", "checked");
    if (err != UI_ERROR_NONE) {
      return destroy_comp_with_err(comp, err);
    }
  }

  err = append_new_element(
      mode_container, "button", "mode-toggle-btn", "mode-toggle-btn",
      state->mode == OAUTH2_MODE_ONLINE ? "Switch to Offline"
                                        : "Switch to Online",
      NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(mode_container, "span", "mode-indicator", NULL,
                           state->mode == OAUTH2_MODE_ONLINE ? "MODE: ONLINE"
                                                             : "MODE: OFFLINE",
                           NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  /* Backend server URL specification group */
  err = append_new_element(card, "div", "backend-url-group", NULL, NULL,
                           &backend_url_group);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(backend_url_group, "label", "url-label", NULL,
                           "Backend Server URL: ", &url_label);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = ui_dom_node_set_attribute(url_label, "for", "backend-url-input");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(backend_url_group, "input", "backend-url-input",
                           "backend-url-input", NULL, &url_input);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = ui_dom_node_set_attribute(url_input, "type", "text");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  url_rc = app_state_get_backend_url(state, &curr_backend_url);
  if (url_rc != OAUTH2_APP_OK) {
    if (url_rc == OAUTH2_APP_ERROR_MEMORY) {
      return destroy_comp_with_err(comp, map_app_error(url_rc));
    }
    curr_backend_url = NULL;
  }
  err = ui_dom_node_set_attribute(
      url_input, "value",
      curr_backend_url != NULL ? curr_backend_url : "http://127.0.0.1:8080");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  /* Credentials input group */
  err = append_new_element(card, "div", "credentials-group", NULL, NULL,
                           &cred_group);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(cred_group, "label", "input-label", NULL,
                           "Username: ", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(cred_group, "input", "login-input", "username", NULL,
                           &user_input);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = ui_dom_node_set_attribute(user_input, "type", "text");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(cred_group, "label", "input-label", NULL,
                           "Password: ", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(cred_group, "input", "login-input", "password", NULL,
                           &pass_input);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = ui_dom_node_set_attribute(pass_input, "type", "password");
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  /* Quick-select offline demo account chips */
  err = append_new_element(card, "div", "quick-accounts", NULL, NULL,
                           &quick_group);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(quick_group, "button", "quick-chip-admin",
                           "quick-admin-btn", "Admin Demo Account", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err =
      append_new_element(quick_group, "button", "quick-chip-alice",
                         "quick-alice-btn", "offline_alice Demo Account", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  /* Submit button */
  err = append_new_element(card, "button", "login-submit-btn",
                           "login-submit-btn", "Log In", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  /* Error banner */
  err = append_new_element(
      card, "div", "login-error-banner", "login-error-banner",
      state->last_error[0] != '\0' ? state->last_error : "", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  *out_screen = comp;
  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_profile_factory(const struct ui_route_request *req,
                                       void *user_data,
                                       struct ui_component **out_screen) {
  struct app_state *state = (struct app_state *)user_data;
  struct ui_component *comp;
  struct ui_dom_node *container;
  struct ui_dom_node *about_me_box;
  ui_error_t err;

  if (req != NULL) {
    /* req validated */
  }
  if (user_data == NULL || out_screen == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_component_create(&comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = create_element_node("div", "profile-container", &container);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  comp->shadow_root = container;

  err = append_new_element(container, "h2", "profile-user", NULL,
                           state->current_user.username[0] != '\0'
                               ? state->current_user.username
                               : "Anonymous User",
                           NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(container, "span", "profile-role", NULL,
                           state->current_user.role == OAUTH2_ROLE_ADMIN
                               ? "Role: Administrator"
                               : "Role: Standard User",
                           NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(container, "span", "profile-sync-status", NULL,
                           state->current_user.sync_status ==
                                   OAUTH2_SYNC_STATUS_SYNCED
                               ? "Status: Synced"
                               : "Status: Modified Locally",
                           NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(container, "div", "profile-about-me", NULL, NULL,
                           &about_me_box);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(about_me_box, "label", "about-me-label", NULL,
                           "About Me:", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(about_me_box, "textarea", "profile-bio-input",
                           "about-me-textarea", state->current_user.about_me,
                           NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(container, "button", "profile-save-btn",
                           "save-profile-btn", "Save Profile", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  if (state->current_user.role == OAUTH2_ROLE_ADMIN) {
    err = append_new_element(container, "button", "admin-directory-btn",
                             "view-admin-btn", "View Admin Directory", NULL);
    if (err != UI_ERROR_NONE) {
      return destroy_comp_with_err(comp, err);
    }
  }

  *out_screen = comp;
  return UI_ERROR_NONE;
}

static ui_error_t on_admin_user_clicked(const char *user_id, void *user_data) {
  struct app_state *state = (struct app_state *)user_data;
  char route_buf[128];

  if (state == NULL || user_id == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (state->router != NULL) {
#if defined(_MSC_VER)
    sprintf_s(route_buf, sizeof(route_buf), "/users/%s", user_id);
#else
    sprintf(route_buf, "/users/%s", user_id);
#endif
    return ui_router_navigate(state->router, route_buf);
  }

  return UI_ERROR_NONE;
}

ui_error_t
oauth2_view_admin_directory_factory(const struct ui_route_request *req,
                                    void *user_data,
                                    struct ui_component **out_screen) {
  struct app_state *state = (struct app_state *)user_data;
  struct ui_component *comp;
  struct ui_component *dl_comp;
  struct ui_dom_node *container;
  struct ui_dom_node *toolbar;
  struct ui_dl_list *dl;
  struct oauth2_user *users_list = NULL;
  size_t count = 0;
  size_t i;
  enum oauth2_app_error list_rc;
  enum oauth2_app_error fb_rc;
  ui_error_t err;
  ui_error_t dl_err;

  if (req != NULL) {
    /* req validated */
  }
  if (user_data == NULL || out_screen == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_component_create(&comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = create_element_node("div", "admin-directory-container", &container);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  comp->shadow_root = container;

  err = append_new_element(container, "div", "admin-toolbar", NULL, NULL,
                           &toolbar);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(
      toolbar, "span", "toolbar-mode", NULL,
      state->mode == OAUTH2_MODE_ONLINE ? "Online Mode" : "Offline Mode", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  err = append_new_element(toolbar, "button", "sync-changes-btn",
                           "sync-changes-btn", "Sync Pending Changes", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = ui_dl_list_create(&dl);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  if (state->mode == OAUTH2_MODE_ONLINE && state->is_authenticated) {
    list_rc = oauth2_client_list_all_users(
        state->online_client, &state->current_session, &users_list, &count);
    if (list_rc != OAUTH2_APP_OK) {
      if (list_rc == OAUTH2_APP_ERROR_MEMORY) {
        dl_err = ui_dl_list_destroy(dl);
        if (dl_err != UI_ERROR_NONE) {
          return destroy_comp_with_err(comp, dl_err);
        }
        return destroy_comp_with_err(comp, map_app_error(list_rc));
      }
      fb_rc = oauth2_offline_store_list_users(state->offline_store, &users_list,
                                              &count);
      if (fb_rc != OAUTH2_APP_OK) {
        if (fb_rc == OAUTH2_APP_ERROR_MEMORY) {
          dl_err = ui_dl_list_destroy(dl);
          if (dl_err != UI_ERROR_NONE) {
            return destroy_comp_with_err(comp, dl_err);
          }
          return destroy_comp_with_err(comp, map_app_error(fb_rc));
        }
        count = 0;
      }
    }
  } else {
    list_rc = oauth2_offline_store_list_users(state->offline_store, &users_list,
                                              &count);
    if (list_rc != OAUTH2_APP_OK) {
      if (list_rc == OAUTH2_APP_ERROR_MEMORY) {
        dl_err = ui_dl_list_destroy(dl);
        if (dl_err != UI_ERROR_NONE) {
          return destroy_comp_with_err(comp, dl_err);
        }
        return destroy_comp_with_err(comp, map_app_error(list_rc));
      }
      count = 0;
    }
  }

  for (i = 0; i < count; ++i) {
    err = ui_dl_list_add_user(dl, &users_list[i], on_admin_user_clicked, state);
    if (err != UI_ERROR_NONE) {
      dl_err = ui_dl_list_destroy(dl);
      if (dl_err != UI_ERROR_NONE) {
        return destroy_comp_with_err(comp, dl_err);
      }
      return destroy_comp_with_err(comp, err);
    }
  }

  err = ui_dl_list_get_component(dl, &dl_comp);
  if (err != UI_ERROR_NONE) {
    dl_err = ui_dl_list_destroy(dl);
    if (dl_err != UI_ERROR_NONE) {
      return destroy_comp_with_err(comp, dl_err);
    }
    return destroy_comp_with_err(comp, err);
  }

  if (dl_comp != NULL && dl_comp->shadow_root != NULL) {
    struct ui_dom_node *dl_root = dl_comp->shadow_root;
    dl_comp->shadow_root = NULL;
    err = ui_dom_node_append_child(container, dl_root);
    if (err != UI_ERROR_NONE) {
      ui_error_t n_err = ui_dom_node_destroy(dl_root);
      if (n_err != UI_ERROR_NONE) {
        dl_err = ui_dl_list_destroy(dl);
        if (dl_err != UI_ERROR_NONE) {
          return destroy_comp_with_err(comp, dl_err);
        }
        return destroy_comp_with_err(comp, n_err);
      }
      dl_err = ui_dl_list_destroy(dl);
      if (dl_err != UI_ERROR_NONE) {
        return destroy_comp_with_err(comp, dl_err);
      }
      return destroy_comp_with_err(comp, err);
    }
  }
  dl_err = ui_dl_list_destroy(dl);
  if (dl_err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, dl_err);
  }

  *out_screen = comp;
  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_user_detail_factory(const struct ui_route_request *req,
                                           void *user_data,
                                           struct ui_component **out_screen) {
  struct app_state *state = (struct app_state *)user_data;
  struct ui_component *comp;
  struct ui_dom_node *container;
  const char *target_id = NULL;
  struct oauth2_user target_user;
  enum oauth2_app_error init_rc;
  enum oauth2_app_error get_rc;
  enum oauth2_app_error s_rc;
  ui_error_t param_err;
  ui_error_t err;

  if (user_data == NULL || out_screen == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (req != NULL) {
    param_err = ui_route_request_get_param(req, "id", &target_id);
    if (param_err != UI_ERROR_NONE) {
      if (param_err == UI_ERROR_OUT_OF_MEMORY) {
        return param_err;
      }
      target_id = "unknown";
    } else if (target_id == NULL) {
      target_id = "unknown";
    }
  } else {
    target_id = "unknown";
  }

  /* Query user details */
  init_rc = oauth2_user_init(&target_user);
  if (init_rc != OAUTH2_APP_OK) {
    return map_app_error(init_rc);
  }

  get_rc = oauth2_offline_store_get_user_by_id(state->offline_store, target_id,
                                               &target_user);
  if (get_rc != OAUTH2_APP_OK) {
    if (get_rc == OAUTH2_APP_ERROR_MEMORY) {
      return map_app_error(get_rc);
    }
    s_rc = oauth2_safe_strcpy(target_user.username,
                              sizeof(target_user.username), target_id);
    if (s_rc != OAUTH2_APP_OK) {
      return map_app_error(s_rc);
    }
    s_rc =
        oauth2_safe_strcpy(target_user.about_me, sizeof(target_user.about_me),
                           "No details available for this user.");
    if (s_rc != OAUTH2_APP_OK) {
      return map_app_error(s_rc);
    }
  }

  err = ui_component_create(&comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = create_element_node("div", "user-detail-container", &container);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }
  comp->shadow_root = container;

  err = append_new_element(container, "h1", "user-detail-title", NULL,
                           target_user.username, NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(container, "p", "user-detail-bio", NULL,
                           target_user.about_me, NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  err = append_new_element(container, "button", "back-to-directory-btn",
                           "back-to-directory-btn", "Back to Directory", NULL);
  if (err != UI_ERROR_NONE) {
    return destroy_comp_with_err(comp, err);
  }

  *out_screen = comp;
  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_toggle_mode(struct app_state *state) {
  enum oauth2_app_mode target_mode;
  enum oauth2_app_error rc;

  if (state == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  target_mode = (state->mode == OAUTH2_MODE_ONLINE) ? OAUTH2_MODE_OFFLINE
                                                    : OAUTH2_MODE_ONLINE;
  rc = app_state_set_mode(state, target_mode);
  if (rc != OAUTH2_APP_OK) {
    return map_app_error(rc);
  }

  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_set_backend_url(struct app_state *state,
                                       const char *url) {
  enum oauth2_app_error rc;

  if (state == NULL || url == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = app_state_set_backend_url(state, url);
  if (rc != OAUTH2_APP_OK) {
    return map_app_error(rc);
  }

  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_submit_login(struct app_state *state,
                                    const char *username,
                                    const char *password) {
  enum oauth2_app_error rc;

  if (state == NULL || username == NULL || password == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = app_state_login(state, username, password);
  if (rc != OAUTH2_APP_OK) {
    return map_app_error(rc);
  }

  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_save_profile(struct app_state *state,
                                    const char *new_about_me) {
  enum oauth2_app_error rc;

  if (state == NULL || new_about_me == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = app_state_update_about_me(state, new_about_me);
  if (rc != OAUTH2_APP_OK) {
    return map_app_error(rc);
  }

  return UI_ERROR_NONE;
}

ui_error_t oauth2_view_sync_changes(struct app_state *state,
                                    size_t *out_synced_count) {
  enum oauth2_app_error rc;

  if (state == NULL || out_synced_count == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = app_state_sync_dirty_records(state, out_synced_count);
  if (rc != OAUTH2_APP_OK) {
    return map_app_error(rc);
  }

  return UI_ERROR_NONE;
}
