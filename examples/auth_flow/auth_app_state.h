/**
 * @file auth_app_state.h
 * @brief Shared application state definition for the auth_flow example.
 */
#ifndef AUTH_FLOW_APP_STATE_H
#define AUTH_FLOW_APP_STATE_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Forward declaration of memory arena. */
struct ui_arena;

/** @brief Forward declaration of theme manager. */
struct ui_theme_manager;

/** @brief Forward declaration of localization manager. */
struct ui_i18n;

/** @brief Forward declaration of router handle. */
struct ui_router;

/** @brief Forward declaration of DOM node. */
struct ui_dom_node;

/** @brief Forward declaration of base button widget. */
struct ui_button_base;

/** @brief Forward declaration of base text input widget. */
struct ui_input_base;

/**
 * @struct app_state
 * @brief Global application state maintaining active UI references and mock
 * data.
 */
struct app_state {
  struct ui_arena *arena;                 /**< Memory arena */
  struct ui_theme_manager *theme_manager; /**< Theme manager */
  struct ui_i18n *i18n;                   /**< I18n localization context */
  struct ui_router *router;               /**< Router handle */

  struct ui_dom_node *root;          /**< Root DOM node */
  struct ui_dom_node *toolbar;       /**< Toolbar node */
  struct ui_dom_node *toolbar_title; /**< Title label */
  struct ui_dom_node *router_outlet; /**< Router outlet container */

  struct ui_button_base *btn_theme; /**< Theme toggle button */
  struct ui_button_base *btn_lang;  /**< Language toggle button */

  struct ui_input_base *input_username; /**< Username input field */
  struct ui_input_base *input_password; /**< Password input field */
  struct ui_button_base *btn_submit;    /**< Submit action button */
  struct ui_button_base *btn_logout;    /**< Logout action button */

  struct ui_dom_node *host_theme; /**< Theme host element */
  struct ui_dom_node *host_lang;  /**< Language host element */

  int current_lang_idx; /**< Current language index */

  int is_authenticated;         /**< Authentication state flag */
  char current_user[64];        /**< Current user identifier */
  char auth_error_message[128]; /**< Auth error string */
};

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* AUTH_FLOW_APP_STATE_H */
