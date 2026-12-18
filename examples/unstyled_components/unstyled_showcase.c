/**
 * @file unstyled_showcase.c
 * @brief Component showcase DOM construction, state updates, and layout
 * rendering for the unstyled components example.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unstyled_showcase.h"
#include "ui_button_base.h"
#include "ui_component.h"
#include "ui_css_parser.h"
#include "ui_cssom_view.h"
#include "ui_dom_node.h"
#include "ui_engine.h"
#include "ui_layout.h"
#include "ui_renderer.h"
#include "ui_test_visual.h"
#include "ui_window_backend.h"
/* clang-format on */

/**
 * @brief CSS stylesheet for unstyled components example.
 */
static const char *TOOLBAR_CSS = "body {"
                                 "  display: flex;"
                                 "  flex-direction: column;"
                                 "  width: 100%;"
                                 "  height: 100%;"
                                 "}"
                                 "#toolbar {"
                                 "  display: flex;"
                                 "  flex-direction: row;"
                                 "  width: 100%;"
                                 "  height: 80px;"
                                 "  align-items: center;"
                                 "}"
                                 ".btn-host {"
                                 "  width: 120px;"
                                 "  height: 50px;"
                                 "  margin: 10px;"
                                 "}";

/** @brief Supported display languages cycled by the language toggle. */
static const char *languages[] = {"English", "Hebrew", "Arabic", "Japanese"};

/** @brief Supported theme names cycled by the theme toggle. */
static const char *themes[] = {"Light", "Dark"};

ui_error_t unstyled_showcase_update_ui(struct app_context *ctx) {
  char buffer[256];
  const char *lang;
  const char *theme;
  ui_error_t err;

  if (!ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  lang = languages[ctx->state.lang_idx];
  theme = themes[ctx->state.is_dark];

#if defined(_MSC_VER)
  sprintf_s(buffer, sizeof(buffer), "Language: %s | Theme: %s", lang, theme);
#else
  sprintf(buffer, "Language: %s | Theme: %s", lang, theme);
#endif

  err = ui_dom_node_set_text_content(ctx->state.status_text, buffer);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (ctx->state.lang_idx == 1 || ctx->state.lang_idx == 2) {
    err = ui_dom_node_set_attribute(ctx->state.toolbar, "dir", "rtl");
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = ui_dom_node_set_attribute(ctx->state.toolbar, "style",
                                    "flex-direction: row-reverse;");
    if (err != UI_ERROR_NONE) {
      return err;
    }
  } else {
    err = ui_dom_node_set_attribute(ctx->state.toolbar, "dir", "ltr");
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = ui_dom_node_set_attribute(ctx->state.toolbar, "style",
                                    "flex-direction: row;");
    if (err != UI_ERROR_NONE) {
      return err;
    }
  }

  if (ctx->state.is_dark) {
    err = ui_dom_node_set_attribute(ctx->state.toolbar, "data-theme", "dark");
    if (err != UI_ERROR_NONE) {
      return err;
    }
  } else {
    err = ui_dom_node_set_attribute(ctx->state.toolbar, "data-theme", "light");
    if (err != UI_ERROR_NONE) {
      return err;
    }
  }

  ctx->needs_layout = 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Button click handler for toggling the color theme.
 * @param button Pointer to the clicked button.
 * @param user_data Pointer to application context.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t on_theme_click(struct ui_button_base *button,
                                 void *user_data) {
  struct app_context *ctx = (struct app_context *)user_data;
  ui_error_t err;
  if (!button || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ctx->state.is_dark = !ctx->state.is_dark;
  printf("[Event] Theme toggled to %s\n", themes[ctx->state.is_dark]);
  err = unstyled_showcase_update_ui(ctx);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Button click handler for toggling the active language.
 * @param button Pointer to the clicked button.
 * @param user_data Pointer to application context.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t on_lang_click(struct ui_button_base *button,
                                void *user_data) {
  struct app_context *ctx = (struct app_context *)user_data;
  ui_error_t err;
  if (!button || !user_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ctx->state.lang_idx = (ctx->state.lang_idx + 1) % 4;
  printf("[Event] Language toggled to %s\n", languages[ctx->state.lang_idx]);
  err = unstyled_showcase_update_ui(ctx);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  return UI_ERROR_NONE;
}

ui_error_t unstyled_showcase_build_dom(struct app_context *app_ctx,
                                       struct ui_dom_node **out_host_theme,
                                       struct ui_dom_node **out_host_lang) {
  struct ui_component *tmp_comp = NULL;
  ui_error_t err;

  if (!app_ctx || !out_host_theme || !out_host_lang) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &app_ctx->state.root);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_tag_name(app_ctx->state.root, "body");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(app_ctx->state.root, "id", "app");
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &app_ctx->state.toolbar);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_tag_name(app_ctx->state.toolbar, "div");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(app_ctx->state.toolbar, "id", "toolbar");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_append_child(app_ctx->state.root, app_ctx->state.toolbar);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &app_ctx->state.status_text);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_append_child(app_ctx->state.toolbar,
                                 app_ctx->state.status_text);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_button_base_create(&app_ctx->state.btn_theme);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_button_base_set_on_click(app_ctx->state.btn_theme, on_theme_click,
                                    app_ctx);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, out_host_theme);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(*out_host_theme, "class", "btn-host");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(*out_host_theme, "id", "host-theme");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_append_child(app_ctx->state.toolbar, *out_host_theme);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_button_base_get_component(app_ctx->state.btn_theme, &tmp_comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_component_mount(tmp_comp, *out_host_theme);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_button_base_create(&app_ctx->state.btn_lang);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_button_base_set_on_click(app_ctx->state.btn_lang, on_lang_click,
                                    app_ctx);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, out_host_lang);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(*out_host_lang, "class", "btn-host");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_set_attribute(*out_host_lang, "id", "host-lang");
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_dom_node_append_child(app_ctx->state.toolbar, *out_host_lang);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  tmp_comp = NULL;
  err = ui_button_base_get_component(app_ctx->state.btn_lang, &tmp_comp);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = ui_component_mount(tmp_comp, *out_host_lang);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = ui_css_parse_stylesheet(TOOLBAR_CSS, &app_ctx->stylesheet);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  app_ctx->state.is_dark = 0;
  app_ctx->state.lang_idx = 0;
  return unstyled_showcase_update_ui(app_ctx);
}

/**
 * @brief Recursively renders a layout node and its children.
 * @param ctx Pointer to application context.
 * @param renderer Pointer to renderer backend.
 * @param node Pointer to layout node.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t draw_layout_node(struct app_context *ctx,
                                   struct ui_renderer_backend *renderer,
                                   struct ui_layout_node *node) {
  struct ui_dom_rect rect;
  struct ui_color color;
  struct ui_layout_node *child;
  const char *id = NULL;
  const char *cls = NULL;
  ui_error_t err;

  color.r = 0.8f;
  color.g = 0.8f;
  color.b = 0.8f;
  color.a = 1.0f;

  err = ui_cssom_view_get_bounding_client_rect(node, &rect);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (node->dom_node && node->dom_node->type == UI_DOM_NODE_TYPE_ELEMENT) {
    err = ui_dom_node_get_attribute(node->dom_node, "id", &id);
    if (err != UI_ERROR_NONE && err != UI_ERROR_NOT_FOUND) {
      return err;
    }
    err = ui_dom_node_get_attribute(node->dom_node, "class", &cls);
    if (err != UI_ERROR_NONE && err != UI_ERROR_NOT_FOUND) {
      return err;
    }

    if (id && strcmp(id, "toolbar") == 0) {
      if (ctx->state.is_dark) {
        color.r = 0.2f;
        color.g = 0.2f;
        color.b = 0.2f;
      } else {
        color.r = 0.9f;
        color.g = 0.9f;
        color.b = 0.9f;
      }
    } else if (id && strcmp(id, "host-theme") == 0) {
      color.r = 0.8f;
      color.g = 0.3f;
      color.b = 0.3f;
    } else if (id && strcmp(id, "host-lang") == 0) {
      color.r = 0.3f;
      color.g = 0.3f;
      color.b = 0.8f;
    } else if (id && strcmp(id, "app") == 0) {
      color.r = 0.5f;
      color.g = 0.5f;
      color.b = 0.5f;
    }
  }

  if (rect.width > 0 && rect.height > 0) {
    err = renderer->draw_rect(renderer, (float)rect.x, (float)rect.y,
                              (float)rect.width, (float)rect.height, color);
    if (err != UI_ERROR_NONE) {
      return err;
    }
  }

  child = node->first_child;
  while (child) {
    err = draw_layout_node(ctx, renderer, child);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    child = child->next_sibling;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Conditionally saves a screenshot to disk if UI_SCREENSHOT_PATH is set.
 * @param rctx Pointer to render context.
 * @param width Window width.
 * @param height Window height.
 * @return UI_ERROR_NONE on success or if unconfigured, or an error code on
 * failure.
 */
static ui_error_t maybe_save_screenshot(struct render_context *rctx,
                                        float width, float height) {
  const char *shot_path = NULL;
  unsigned char *pixels = NULL;
  unsigned char *row_tmp = NULL;
  unsigned char *top = NULL;
  unsigned char *bot = NULL;
  int w = (int)width;
  int h = (int)height;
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

  if (!rctx || !rctx->renderer || !rctx->renderer->read_pixels || w <= 0 ||
      h <= 0) {
    err = UI_ERROR_INVALID_ARGUMENT;
    goto cleanup;
  }

  pixels = (unsigned char *)malloc((size_t)w * (size_t)h * 4);
  if (!pixels) {
    err = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  err = rctx->renderer->read_pixels(rctx->renderer, w, h, pixels);
  if (err != UI_ERROR_NONE) {
    goto cleanup;
  }

  row_tmp = (unsigned char *)malloc((size_t)w * 4);
  if (row_tmp) {
    for (row = 0; row < h / 2; ++row) {
      top = pixels + (size_t)row * (size_t)w * 4;
      bot = pixels + (size_t)(h - 1 - row) * (size_t)w * 4;
      memcpy(row_tmp, top, (size_t)w * 4);
      memcpy(top, bot, (size_t)w * 4);
      memcpy(bot, row_tmp, (size_t)w * 4);
    }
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

ui_error_t unstyled_showcase_do_render(struct render_context *rctx) {
  struct app_context *app_ctx;
  struct ui_renderer_backend *renderer;
  struct ui_color bg;
  ui_error_t err;

  if (!rctx || !rctx->app_ctx || !rctx->renderer) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  app_ctx = rctx->app_ctx;
  renderer = rctx->renderer;
  bg.r = 0.1f;
  bg.g = 0.1f;
  bg.b = 0.1f;
  bg.a = 1.0f;

  if (app_ctx->needs_layout) {
    if (app_ctx->layout_tree) {
      err = ui_layout_tree_destroy(app_ctx->layout_tree);
      if (err != UI_ERROR_NONE) {
        return err;
      }
      app_ctx->layout_tree = NULL;
    }
    err = ui_layout_tree_generate(app_ctx->state.root, app_ctx->stylesheet,
                                  &app_ctx->layout_tree);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    err = ui_layout_solve_viewport(app_ctx->layout_tree, app_ctx->window_width,
                                   app_ctx->window_height);
    if (err != UI_ERROR_NONE) {
      return err;
    }
    app_ctx->needs_layout = 0;
  }

  err = ui_engine_tick(rctx->engine);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = renderer->set_viewport(renderer, 0, 0, (int)app_ctx->window_width,
                               (int)app_ctx->window_height);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  err = renderer->clear(renderer, bg);
  if (err != UI_ERROR_NONE) {
    return err;
  }

  if (app_ctx->layout_tree) {
    err = draw_layout_node(app_ctx, renderer, app_ctx->layout_tree);
    if (err != UI_ERROR_NONE) {
      return err;
    }
  }

  err = renderer->flush(renderer);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = maybe_save_screenshot(rctx, app_ctx->window_width,
                              app_ctx->window_height);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  err = rctx->window_backend->swap_buffers(rctx->window_backend, rctx->window);
  if (err != UI_ERROR_NONE) {
    return err;
  }
  return UI_ERROR_NONE;
}

ui_error_t unstyled_showcase_on_resize(void *user_data, int width, int height) {
  struct render_context *rctx = (struct render_context *)user_data;
  if (!rctx || !rctx->app_ctx) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  rctx->app_ctx->window_width = (float)width;
  rctx->app_ctx->window_height = (float)height;
  rctx->app_ctx->needs_layout = 1;
  if (rctx->renderer) {
    return unstyled_showcase_do_render(rctx);
  }
  return UI_ERROR_NONE;
}
