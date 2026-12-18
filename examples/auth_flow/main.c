/**
 * @file main.c
 * @brief Core entry point for the auth flow standalone application example.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "auth_controller.h"
#include "ui_engine.h"
#include "ui_window_backend.h"
#include "ui_renderer_gles2.h"
#include "ui_renderer.h"
#include "ui_event.h"
#include "ui_dom_node.h"
#include "ui_css_parser.h"
#include "ui_layout.h"
#include "ui_theme_manager.h"
#include "ui_i18n.h"
#include "ui_button_base.h"
#include "ui_input_base.h"
#include "ui_arena.h"
#include "ui_router.h"

#if defined(__EMSCRIPTEN__)
#include "ui_window_backend_web.h"
#elif defined(_WIN32) || defined(__CYGWIN__)
#include "ui_window_backend_win32.h"
#if defined(_MSC_VER)
__declspec(dllimport) void __stdcall Sleep(unsigned long dwMilliseconds);
#endif
#elif defined(__APPLE__)
#include "ui_window_backend_macos.h"
#elif defined(__linux__) || defined(__unix__)
#include "ui_window_backend_linux.h"
#endif
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif
/* clang-format on */

#if defined(__EMSCRIPTEN__)
static struct app_context g_app_ctx;
static struct render_context g_rctx;

/**
 * @brief Emscripten main loop tick.
 */
static void main_loop_step(void) {
  struct ui_event event;
  int has_event = 0;
  ui_error_t err;

  do {
    err = g_rctx.window_backend->poll_events(g_rctx.window_backend,
                                             g_rctx.window, &event, &has_event);
    if (err != UI_ERROR_NONE) {
      emscripten_cancel_main_loop();
      return;
    }
    if (has_event) {
      if (event.type == UI_EVENT_WINDOW_CLOSE) {
        emscripten_cancel_main_loop();
        return;
      } else if (event.type == UI_EVENT_WINDOW_RESIZE) {
        g_app_ctx.window_width = (float)event.event_data.window.width;
        g_app_ctx.window_height = (float)event.event_data.window.height;
        g_app_ctx.needs_layout = 1;
      }
      err = auth_controller_route_event(&g_app_ctx, &event);
      if (err != UI_ERROR_NONE) {
        emscripten_cancel_main_loop();
        return;
      }
      err = ui_router_process_event(g_app_ctx.state.router, &event);
      if (err != UI_ERROR_NONE) {
        emscripten_cancel_main_loop();
        return;
      }
    }
  } while (has_event);

  {
    ui_error_t rc_render = auth_controller_do_render(&g_rctx);
    if (rc_render != UI_ERROR_NONE) {
      emscripten_cancel_main_loop();
      return;
    }
  }
}
#endif

#ifndef OMIT_MAIN
/**
 * @brief Application entry point.
 * @return 0 on success, non-zero on failure.
 */
int main(void) {
#else
int example_auth_flow_main(void);
/**
 * @brief Testable entry point for auth flow example.
 * @return 0 on success, non-zero on failure.
 */
int example_auth_flow_main(void) {
#endif
  struct ui_engine_config config;
  struct ui_engine *engine = NULL;
  struct ui_window_backend *backend = NULL;
  struct ui_renderer_backend *renderer = NULL;
  struct ui_window *window = NULL;
  struct app_context app_ctx;
  struct render_context rctx;
  struct ui_dom_node *actions_container = NULL;
  struct ui_event event;
  struct ui_event simulate_click;
#if !defined(__EMSCRIPTEN__)
  const char *ci_test = NULL;
  int running = 1;
  int frame = 0;
  int frame_count = 0;
  int has_event = 0;
#if !defined(CI_TEST_RUN) && defined(_MSC_VER)
  char *ci_env_val = NULL;
  size_t ci_env_len = 0;
#endif
#endif
#if defined(_WIN32) || defined(__CYGWIN__)
  int is_wine = 0;
#if defined(_MSC_VER)
  char *wine_val = NULL;
  size_t wine_len = 0;
#endif
#endif
  int exit_code = 0;
  ui_error_t err = UI_ERROR_NONE;
  ui_error_t cleanup_err = UI_ERROR_NONE;

  printf("Starting Auth Flow Example...\n");

  memset(&app_ctx, 0, sizeof(app_ctx));
  memset(&rctx, 0, sizeof(rctx));
  memset(&event, 0, sizeof(event));
  memset(&simulate_click, 0, sizeof(simulate_click));
  app_ctx.window_width = 800.0f;
  app_ctx.window_height = 600.0f;
  app_ctx.needs_layout = 1;

  config.num_threads = 2;
  err = ui_engine_create(&config, &engine);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  err = auth_controller_init_routes_and_dom(&app_ctx, &actions_container);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

#if defined(__EMSCRIPTEN__)
  err = ui_window_backend_web_create(&backend);
#elif defined(_WIN32) || defined(__CYGWIN__)
  err = ui_window_backend_win32_create(&backend);
#elif defined(__APPLE__)
err = ui_window_backend_macos_create(&backend);
#elif defined(__linux__) || defined(__unix__)
err = ui_window_backend_linux_create(&backend);
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(_MSC_VER)
  if (_dupenv_s(&wine_val, &wine_len, "WINELOADER") == 0 && wine_val != NULL) {
    is_wine = 1;
    free(wine_val);
  }
#else
  if (getenv("WINELOADER") != NULL) {
    is_wine = 1;
  }
#endif
  if (is_wine) {
    if (backend) {
      err = ui_window_backend_win32_destroy(backend);
      if (err != UI_ERROR_NONE && exit_code == 0) {
        exit_code = 1;
      }
      backend = NULL;
    }
  }
#endif

  if (backend != NULL && err == UI_ERROR_NONE) {
    err =
        backend->create_window(backend, "Auth Flow", (int)app_ctx.window_width,
                               (int)app_ctx.window_height, &window);
    if (err == UI_ERROR_NONE && window != NULL) {
      err = ui_renderer_gles2_create(&renderer);
      if (err == UI_ERROR_NONE && renderer != NULL) {
        err = renderer->init(renderer, backend, window);
        if (err != UI_ERROR_NONE) {
          err = ui_renderer_gles2_destroy(renderer);
          if (err != UI_ERROR_NONE && exit_code == 0) {
            exit_code = 1;
          }
          renderer = NULL;
        }
      }
      if (renderer != NULL) {
        rctx.app_ctx = &app_ctx;
        rctx.renderer = renderer;
        rctx.window_backend = backend;
        rctx.window = window;
        rctx.engine = engine;

        if (backend->set_on_resize_callback) {
          err = backend->set_on_resize_callback(
              backend, window, auth_controller_on_resize, &rctx);
        }

        if (err == UI_ERROR_NONE) {
          err = backend->show_window(backend, window);
        }
        if (err != UI_ERROR_NONE) {
          cleanup_err = ui_error_coalesce_destroy(
              cleanup_err, ui_renderer_gles2_destroy(renderer));
          renderer = NULL;
        }
      }
    }
  }

  if (backend != NULL && window != NULL && renderer != NULL) {
#if defined(__EMSCRIPTEN__)
    g_app_ctx = app_ctx;
    g_rctx = rctx;
    g_rctx.app_ctx = &g_app_ctx;
    if (backend->set_on_resize_callback) {
      err = backend->set_on_resize_callback(backend, window,
                                            auth_controller_on_resize, &g_rctx);
      if (err != UI_ERROR_NONE) {
        exit_code = 1;
        goto cleanup;
      }
    }
    emscripten_set_main_loop(main_loop_step, 0, 1);
#else
#if defined(CI_TEST_RUN)
    ci_test = "1";
#else
#if defined(_MSC_VER)
    if (_dupenv_s(&ci_env_val, &ci_env_len, "CI_TEST_RUN") == 0 &&
        ci_env_val != NULL) {
      ci_test = "1";
      free(ci_env_val);
    }
#else
    ci_test = getenv("CI_TEST_RUN");
#endif
#endif

    while (running) {
      if (ci_test && frame_count++ > 0) {
        break;
      }

      do {
        err = backend->poll_events(backend, window, &event, &has_event);
        if (err != UI_ERROR_NONE) {
          running = 0;
          exit_code = 1;
          break;
        }
        if (has_event) {
          if (event.type == UI_EVENT_WINDOW_CLOSE) {
            running = 0;
          } else if (event.type == UI_EVENT_WINDOW_RESIZE) {
            app_ctx.window_width = (float)event.event_data.window.width;
            app_ctx.window_height = (float)event.event_data.window.height;
            app_ctx.needs_layout = 1;
          }
          err = auth_controller_route_event(&app_ctx, &event);
          if (err != UI_ERROR_NONE) {
            exit_code = 1;
            goto cleanup;
          }
          err = ui_router_process_event(app_ctx.state.router, &event);
          if (err != UI_ERROR_NONE) {
            exit_code = 1;
            goto cleanup;
          }
        }
      } while (has_event && running);

      if (!running) {
        break;
      }

      frame++;
      if (frame == 120) {
        simulate_click.type = UI_EVENT_MOUSE_DOWN;
        err = ui_button_base_process_event(app_ctx.state.btn_theme,
                                           &simulate_click, 0.0);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          goto cleanup;
        }
        simulate_click.type = UI_EVENT_MOUSE_UP;
        err = ui_button_base_process_event(app_ctx.state.btn_theme,
                                           &simulate_click, 10.0);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          goto cleanup;
        }
      } else if (frame == 240) {
        simulate_click.type = UI_EVENT_MOUSE_DOWN;
        err = ui_button_base_process_event(app_ctx.state.btn_lang,
                                           &simulate_click, 0.0);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          goto cleanup;
        }
        simulate_click.type = UI_EVENT_MOUSE_UP;
        err = ui_button_base_process_event(app_ctx.state.btn_lang,
                                           &simulate_click, 10.0);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          goto cleanup;
        }
      } else if (frame == 360) {
        frame = 0;
      }

      err = auth_controller_do_render(&rctx);
      if (err != UI_ERROR_NONE) {
        exit_code = 1;
        goto cleanup;
      }

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(_MSC_VER)
      if (!ci_test) {
        Sleep(16);
      }
#endif
#endif
    }
#endif
  } else {
    err = ui_layout_tree_generate(app_ctx.state.root, app_ctx.stylesheet,
                                  &app_ctx.layout_tree);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    err = ui_layout_solve_viewport(app_ctx.layout_tree, app_ctx.window_width,
                                   app_ctx.window_height);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    simulate_click.type = UI_EVENT_MOUSE_DOWN;
    err = ui_button_base_process_event(app_ctx.state.btn_theme, &simulate_click,
                                       0.0);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    simulate_click.type = UI_EVENT_MOUSE_UP;
    err = ui_button_base_process_event(app_ctx.state.btn_theme, &simulate_click,
                                       10.0);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    simulate_click.type = UI_EVENT_MOUSE_DOWN;
    err = ui_button_base_process_event(app_ctx.state.btn_lang, &simulate_click,
                                       0.0);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    simulate_click.type = UI_EVENT_MOUSE_UP;
    err = ui_button_base_process_event(app_ctx.state.btn_lang, &simulate_click,
                                       10.0);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    err = ui_engine_tick(engine);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
  }

cleanup:
  if (app_ctx.layout_tree) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_layout_tree_destroy(app_ctx.layout_tree));
  }
  if (app_ctx.stylesheet) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_css_stylesheet_destroy(app_ctx.stylesheet));
  }
  if (app_ctx.state.input_username) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_input_base_destroy(app_ctx.state.input_username));
  }
  if (app_ctx.state.input_password) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_input_base_destroy(app_ctx.state.input_password));
  }
  if (app_ctx.state.btn_submit) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_button_base_destroy(app_ctx.state.btn_submit));
  }
  if (app_ctx.state.btn_logout) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_button_base_destroy(app_ctx.state.btn_logout));
  }
  if (app_ctx.state.btn_theme) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_button_base_destroy(app_ctx.state.btn_theme));
  }
  if (app_ctx.state.btn_lang) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_button_base_destroy(app_ctx.state.btn_lang));
  }
  if (app_ctx.state.router) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_router_destroy(app_ctx.state.router));
  }
  if (app_ctx.state.router_outlet && !app_ctx.state.router_outlet->parent) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(app_ctx.state.router_outlet));
  }
  if (app_ctx.state.host_lang && !app_ctx.state.host_lang->parent) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(app_ctx.state.host_lang));
  }
  if (app_ctx.state.host_theme && !app_ctx.state.host_theme->parent) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(app_ctx.state.host_theme));
  }
  if (actions_container && !actions_container->parent) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(actions_container));
  }
  if (app_ctx.state.toolbar_title && !app_ctx.state.toolbar_title->parent) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(app_ctx.state.toolbar_title));
  }
  if (app_ctx.state.toolbar && !app_ctx.state.toolbar->parent) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(app_ctx.state.toolbar));
  }
  if (app_ctx.state.root) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_dom_node_destroy(app_ctx.state.root));
  }
  if (app_ctx.state.theme_manager) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_theme_manager_destroy(app_ctx.state.theme_manager));
  }
  if (app_ctx.state.i18n) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_i18n_destroy(app_ctx.state.i18n));
  }
  if (app_ctx.state.arena) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_arena_destroy(app_ctx.state.arena));
  }

  if (renderer) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_renderer_gles2_destroy(renderer));
  }
  if (window && backend) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, backend->destroy_window(backend, window));
  }
  if (backend) {
#if defined(__EMSCRIPTEN__)
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_window_backend_web_destroy(backend));
#elif defined(_WIN32) || defined(__CYGWIN__)
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_window_backend_win32_destroy(backend));
#elif defined(__APPLE__)
  cleanup_err = ui_error_coalesce_destroy(
      cleanup_err, ui_window_backend_macos_destroy(backend));
#elif defined(__linux__) || defined(__unix__)
  cleanup_err = ui_error_coalesce_destroy(
      cleanup_err, ui_window_backend_linux_destroy(backend));
#endif
  }
  if (engine) {
    cleanup_err =
        ui_error_coalesce_destroy(cleanup_err, ui_engine_destroy(engine));
  }
  if (cleanup_err != UI_ERROR_NONE && exit_code == 0) {
    exit_code = 1;
  }

  return exit_code;
}
