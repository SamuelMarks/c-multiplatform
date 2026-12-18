/**
 * @file main.c
 * @brief Entry point for OAuth2 sync flow example application.
 */

/* clang-format off */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_state.h"
#include "oauth2_controller.h"
#include "ui_engine.h"
#include "ui_router.h"
#include "ui_arena.h"
#include "ui_dom_node.h"
#include "ui_css_parser.h"
#include "ui_layout.h"
#include "ui_renderer.h"
#include "ui_renderer_gles2.h"
#include "ui_window_backend.h"

#if defined(__EMSCRIPTEN__)
#include "ui_window_backend_web.h"
#elif defined(_WIN32) || defined(__CYGWIN__)
#include "ui_window_backend_win32.h"
__declspec(dllimport) void __stdcall Sleep(unsigned long dwMilliseconds);
#elif defined(__APPLE__)
#include "ui_window_backend_macos.h"
#elif defined(__linux__) || defined(__unix__)
#include "ui_window_backend_linux.h"
#endif

#if !defined(_WIN32) && !defined(__CYGWIN__) && !defined(_MSC_VER) &&          \
    !defined(__WATCOMC__)
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#endif
/* clang-format on */

/**
 * @brief Cleanup wrapper destroying a native window via its backend vtable.
 * @param backend Active window backend.
 * @param window Native window handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t window_handle_destroy(struct ui_window_backend *backend,
                                        struct ui_window *window) {
  return backend->destroy_window(backend, window);
}

#ifdef OMIT_MAIN
int example_oauth2_sync_flow_main_args(int argc, char **argv);
int example_oauth2_sync_flow_main(void);

/**
 * @brief Zero-argument entry point wrapper for tests.
 * @return 0 on success, or 1 on failure.
 */
int example_oauth2_sync_flow_main(void) {
  return example_oauth2_sync_flow_main_args(0, NULL);
}

/**
 * @brief Application entry point implementation accepting arguments.
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return 0 on success, or 1 on failure.
 */
int example_oauth2_sync_flow_main_args(int argc, char **argv) {
#else
/**
 * @brief Process entry point.
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return 0 on success, or non-zero on failure.
 */
int main(int argc, char **argv) {
#endif
  struct app_state *state = NULL;
  struct ui_engine *engine = NULL;
  struct ui_router *router = NULL;
  struct ui_arena *arena = NULL;
  struct ui_dom_node *root = NULL;
  struct ui_dom_node *router_outlet = NULL;
  struct ui_css_stylesheet *stylesheet = NULL;
  struct ui_layout_node *layout_tree = NULL;
  struct ui_window_backend *backend = NULL;
  struct ui_window *window = NULL;
  struct ui_renderer_backend *renderer = NULL;
  struct ui_engine_config config;
  char app_css[4096];
  const char *backend_url = NULL;
  const char *ci_test = NULL;
#if defined(_MSC_VER)
  char *ci_env_val = NULL;
  size_t ci_env_len = 0;
#endif
#if defined(_WIN32) || defined(__CYGWIN__)
  int is_wine = 0;
#if defined(_MSC_VER)
  char *wine_val = NULL;
  size_t wine_len = 0;
#endif
#endif
  int running = 1;
  int frame_count = 0;
  int demo_frame = 0;
  int needs_layout = 1;
  int exit_code = 0;
  float window_width = 900.0f;
  float window_height = 650.0f;
  struct oauth2_render_context rctx;
  enum oauth2_app_error app_rc = OAUTH2_APP_OK;
  enum oauth2_app_error cleanup_app_rc = OAUTH2_APP_OK;
  ui_error_t err = UI_ERROR_NONE;
  ui_error_t cleanup_err = UI_ERROR_NONE;
  int i;

  /* Initialize core application state */
  app_rc = app_state_init(&state);
  if (app_rc != OAUTH2_APP_OK) {
    fprintf(stderr, "Failed to initialize app state: %d\n", (int)app_rc);
    return 1;
  }

  /* Parse optional CLI backend URL */
  if (argv != NULL) {
    for (i = 1; i < argc; ++i) {
      if ((strcmp(argv[i], "--url") == 0 ||
           strcmp(argv[i], "--backend-url") == 0) &&
          i + 1 < argc) {
        app_rc = app_state_set_backend_url(state, argv[i + 1]);
        if (app_rc != OAUTH2_APP_OK) {
          fprintf(stderr, "Failed to set backend URL: %d\n", (int)app_rc);
        }
        i++;
      }
    }
  }

  /* Initialize engine */
  config.num_threads = 0;
  err = ui_engine_create(&config, &engine);
  if (err != UI_ERROR_NONE) {
    fprintf(stderr, "Failed to initialize UI engine: %d\n", (int)err);
    exit_code = 1;
    goto cleanup;
  }

  err = ui_arena_create(1024 * 1024, &arena);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  state->arena = arena;

  /* Initialize router */
  err = ui_router_create(&router);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  state->router = router;

  err = oauth2_ctrl_setup_routes(router, state);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  /* Create DOM root and router outlet */
  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  err = ui_dom_node_set_tag_name(root, "body");
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  err = ui_dom_node_set_attribute(root, "id", "app-root");
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  err = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &router_outlet);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  err = ui_dom_node_set_tag_name(router_outlet, "div");
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  err = ui_dom_node_set_attribute(router_outlet, "id", "router-outlet");
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  err = ui_dom_node_append_child(root, router_outlet);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  /* Parse stylesheet */
  err = oauth2_ctrl_build_app_css(app_css, sizeof(app_css));
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }
  err = ui_css_parse_stylesheet(app_css, &stylesheet);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  /* Navigate to initial login page */
  err = ui_router_navigate(router, "/login");
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  err = oauth2_ctrl_mount_active_route_view(router, router_outlet);
  if (err != UI_ERROR_NONE) {
    exit_code = 1;
    goto cleanup;
  }

  /* Initialize native window backend */
#if defined(__EMSCRIPTEN__)
  err = ui_window_backend_web_create(&backend);
#elif defined(_WIN32) || defined(__CYGWIN__)
  err = ui_window_backend_win32_create(&backend);
#elif defined(__APPLE__)
err = ui_window_backend_macos_create(&backend);
#elif defined(__linux__) || defined(__unix__)
err = ui_window_backend_linux_create(&backend);
#endif
  if (err != UI_ERROR_NONE) {
    if (err == UI_ERROR_OUT_OF_MEMORY) {
      exit_code = 1;
      goto cleanup;
    }
    backend = NULL;
    err = UI_ERROR_NONE;
  }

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

  if (backend != NULL) {
    err =
        backend->create_window(backend, "OAuth2 Sync Flow", 900, 650, &window);
    if (err != UI_ERROR_NONE) {
      if (err == UI_ERROR_OUT_OF_MEMORY) {
        exit_code = 1;
        goto cleanup;
      }
      window = NULL;
      err = UI_ERROR_NONE;
    }
    if (window != NULL) {
      err = ui_renderer_gles2_create(&renderer);
      if (err != UI_ERROR_NONE) {
        if (err == UI_ERROR_OUT_OF_MEMORY) {
          exit_code = 1;
          goto cleanup;
        }
        renderer = NULL;
        err = UI_ERROR_NONE;
      }
      if (renderer != NULL) {
        err = renderer->init(renderer, backend, window);
        if (err != UI_ERROR_NONE) {
          fprintf(stderr, "Failed to init renderer: %d\n", (int)err);
          err = ui_renderer_gles2_destroy(renderer);
          if (err != UI_ERROR_NONE && exit_code == 0) {
            exit_code = 1;
          }
          renderer = NULL;
          err = UI_ERROR_NONE;
        }
      }
      if (renderer != NULL) {
        if (backend->set_on_resize_callback) {
          rctx.window_width = &window_width;
          rctx.window_height = &window_height;
          rctx.needs_layout = &needs_layout;
          rctx.root = root;
          rctx.stylesheet = stylesheet;
          rctx.layout_tree = &layout_tree;
          rctx.renderer = renderer;
          rctx.backend = backend;
          rctx.window = window;
          err = backend->set_on_resize_callback(
              backend, window, oauth2_on_resize_callback, &rctx);
          if (err != UI_ERROR_NONE) {
            fprintf(stderr, "Failed to set resize callback: %d\n", (int)err);
            err = UI_ERROR_NONE;
          }
        }
        err = backend->show_window(backend, window);
        if (err != UI_ERROR_NONE) {
          fprintf(stderr, "Failed to show window: %d\n", (int)err);
          err = UI_ERROR_NONE;
        }
      }
    }
  }

  app_rc = app_state_get_backend_url(state, &backend_url);
  if (app_rc != OAUTH2_APP_OK) {
    backend_url = NULL;
  }
  printf("=======================================================\n");
  printf("  c-multiplatform OAuth2 Sync Flow GUI\n");
  printf("  Window: %s (900x650)\n",
         window != NULL ? "Active (Native Window)" : "Headless / Test Mode");
  printf("  Mode: %s (Toggle with checkbox in GUI)\n",
         state->mode == OAUTH2_MODE_ONLINE ? "ONLINE" : "OFFLINE");
  printf("  Backend URL: %s\n",
         backend_url != NULL ? backend_url : "http://127.0.0.1:8080");
  printf("  Active Route: /login\n");
  printf("=======================================================\n");
  fflush(stdout);

#if defined(_MSC_VER)
  if (_dupenv_s(&ci_env_val, &ci_env_len, "CI_TEST_RUN") == 0 &&
      ci_env_val != NULL) {
    ci_test = "1";
    free(ci_env_val);
  }
#else
  ci_test = getenv("CI_TEST_RUN");
#endif
#if defined(CI_TEST_RUN)
  ci_test = "1";
#endif

  /* Run GUI event loop if window is active */
  if (backend != NULL && window != NULL) {
    while (running) {
      struct ui_event event;
      int has_event = 0;

      if (ci_test != NULL && frame_count++ > 2) {
        break;
      }

      do {
        err = backend->poll_events(backend, window, &event, &has_event);
        if (err != UI_ERROR_NONE) {
          running = 0;
          break;
        }
        if (has_event) {
          if (event.type == UI_EVENT_WINDOW_CLOSE) {
            running = 0;
            break;
          }
          if (event.type == UI_EVENT_WINDOW_RESIZE) {
            window_width = (float)event.event_data.window.width;
            window_height = (float)event.event_data.window.height;
            needs_layout = 1;
          }
          if (event.type == UI_EVENT_MOUSE_UP) {
            int click_needs_layout = 0;
            err = oauth2_ctrl_handle_click(
                state, router, router_outlet, layout_tree,
                (float)event.event_data.mouse.x,
                (float)event.event_data.mouse.y, &click_needs_layout);
            if (err != UI_ERROR_NONE) {
              exit_code = 1;
              running = 0;
              break;
            }
            if (click_needs_layout) {
              needs_layout = 1;
            }
          }
          err = ui_router_process_event(router, &event);
          if (err != UI_ERROR_NONE) {
            exit_code = 1;
            running = 0;
            break;
          }
        }
      } while (has_event && running);

      if (!running) {
        break;
      }

      if (ci_test == NULL) {
        demo_frame++;
        err = oauth2_ctrl_step_demo(state, router, router_outlet, demo_frame,
                                    &needs_layout);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          break;
        }
      }

      if (needs_layout) {
        if (layout_tree != NULL) {
          err = ui_layout_tree_destroy(layout_tree);
          if (err != UI_ERROR_NONE) {
            exit_code = 1;
            break;
          }
          layout_tree = NULL;
        }
        err = ui_layout_tree_generate(root, stylesheet, &layout_tree);
        if (err == UI_ERROR_NONE && layout_tree != NULL) {
          err = ui_layout_solve_viewport(layout_tree, window_width,
                                         window_height);
          if (err != UI_ERROR_NONE) {
            exit_code = 1;
            break;
          }
        }
        needs_layout = 0;
      }

      if (renderer != NULL) {
        struct ui_color bg;
        bg.r = 0.94f;
        bg.g = 0.95f;
        bg.b = 0.97f;
        bg.a = 1.0f;
        err = renderer->set_viewport(renderer, 0, 0, (int)window_width,
                                     (int)window_height);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          break;
        }
        err = renderer->clear(renderer, bg);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          break;
        }
        if (layout_tree != NULL) {
          err = oauth2_ctrl_draw_layout_node(renderer, layout_tree);
          if (err != UI_ERROR_NONE) {
            exit_code = 1;
            break;
          }
        }
        err = renderer->flush(renderer);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          break;
        }
        err = oauth2_ctrl_maybe_save_screenshot(renderer, (int)window_width,
                                                (int)window_height);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          break;
        }
        err = backend->swap_buffers(backend, window);
        if (err != UI_ERROR_NONE) {
          exit_code = 1;
          break;
        }
      }

      err = ui_engine_tick(engine);
      if (err != UI_ERROR_NONE) {
        exit_code = 1;
        break;
      }

      err = backend->swap_buffers(backend, window);
      if (err != UI_ERROR_NONE) {
        exit_code = 1;
        break;
      }

#if defined(_WIN32) || defined(__CYGWIN__)
      if (ci_test == NULL) {
        Sleep(16);
      }
#elif defined(__APPLE__) || defined(__linux__) || defined(__unix__)
      if (ci_test == NULL) {
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 16000;
        select(0, NULL, NULL, NULL, &tv);
      }
#endif
    }
  } else {
    err = ui_layout_tree_generate(root, stylesheet, &layout_tree);
    if (err != UI_ERROR_NONE) {
      exit_code = 1;
      goto cleanup;
    }
    err = ui_layout_solve_viewport(layout_tree, window_width, window_height);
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
  if (layout_tree != NULL) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_layout_tree_destroy(layout_tree));
    layout_tree = NULL;
  }
  if (router_outlet != NULL) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, oauth2_ctrl_clear_dom_children_destroy(router_outlet));
    if (router_outlet->parent == NULL) {
      cleanup_err = ui_error_coalesce_destroy(
          cleanup_err, ui_dom_node_destroy(router_outlet));
      router_outlet = NULL;
    }
  }
  if (stylesheet != NULL) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_css_stylesheet_destroy(stylesheet));
    stylesheet = NULL;
  }
  if (root != NULL) {
    cleanup_err =
        ui_error_coalesce_destroy(cleanup_err, ui_dom_node_destroy(root));
    root = NULL;
  }
  if (renderer != NULL) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, ui_renderer_gles2_destroy(renderer));
    renderer = NULL;
  }
  if (backend != NULL && window != NULL) {
    cleanup_err = ui_error_coalesce_destroy(
        cleanup_err, window_handle_destroy(backend, window));
    window = NULL;
  }
  if (backend != NULL) {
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
    backend = NULL;
  }

  if (router != NULL) {
    cleanup_err =
        ui_error_coalesce_destroy(cleanup_err, ui_router_destroy(router));
    router = NULL;
  }
  if (arena != NULL) {
    cleanup_err =
        ui_error_coalesce_destroy(cleanup_err, ui_arena_destroy(arena));
    arena = NULL;
  }
  if (engine != NULL) {
    cleanup_err =
        ui_error_coalesce_destroy(cleanup_err, ui_engine_destroy(engine));
    engine = NULL;
  }
  if (state != NULL) {
    cleanup_app_rc =
        oauth2_error_coalesce_destroy(cleanup_app_rc, app_state_destroy(state));
    state = NULL;
  }
  if ((cleanup_err != UI_ERROR_NONE || cleanup_app_rc != OAUTH2_APP_OK) &&
      exit_code == 0) {
    exit_code = 1;
  }

  return exit_code;
}
