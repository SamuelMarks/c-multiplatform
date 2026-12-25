/**
 * @file main.c
 * @brief Multi-platform native OS window screenshot, widget comparison matrix,
 * Web DOM exporter, and vendor-authentic physics telemetry CLI.
 */

/* clang-format off */
#include "design_system_renderer.h"
#include "native_window_capture.h"
#include "scenes_physics_telemetry.h"
#include "scenes_platform_showcase.h"
#include "scenes_widget_matrix.h"
#include "web_dom_capture.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
#include <direct.h>
/** @brief Platform directory creation helper macro. */
#define MKDIR_CMD(p) _mkdir(p)
#else
/** @brief Platform directory creation helper macro. */
#define MKDIR_CMD(p) mkdir(p, 0755)
#endif
/* clang-format on */

/**
 * @brief Recursively creates parent directories for `path`.
 * @param path Directory path to create.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t ensure_dir_exists(const char *path) {
  char temp[512];
  char *p = NULL;
  size_t len;

  if (!path) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
#if defined(_MSC_VER)
  strncpy_s(temp, sizeof(temp), path, _TRUNCATE);
#else
  strncpy(temp, path, sizeof(temp) - 1);
  temp[sizeof(temp) - 1] = '\0';
#endif
  len = strlen(temp);
  if (len > 0 && (temp[len - 1] == '/' || temp[len - 1] == '\\')) {
    temp[len - 1] = '\0';
  }
  for (p = temp + 1; *p; p++) {
    if (*p == '/' || *p == '\\') {
      *p = '\0';
      MKDIR_CMD(temp);
      *p = '/';
    }
  }
  MKDIR_CMD(temp);
  return UI_ERROR_NONE;
}

/**
 * @brief Maps driver name string to `enum widget_ds_kind`.
 * @param name Driver slug (`"material3"`, `"cupertino"`, `"fluent2"`).
 * @param out_kind Output enum value.
 * @return UI_ERROR_NONE on match, or UI_ERROR_NOT_FOUND.
 */
static ui_error_t resolve_ds_kind(const char *name,
                                  enum widget_ds_kind *out_kind) {
  if (!name || !out_kind) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (strcmp(name, "material3") == 0) {
    *out_kind = WIDGET_DS_MATERIAL3;
    return UI_ERROR_NONE;
  }
  if (strcmp(name, "cupertino") == 0) {
    *out_kind = WIDGET_DS_CUPERTINO;
    return UI_ERROR_NONE;
  }
  if (strcmp(name, "fluent2") == 0) {
    *out_kind = WIDGET_DS_FLUENT2;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NOT_FOUND;
}

/**
 * @brief CLI entry point for native OS window screenshot & animation capture.
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return 0 on success, or non-zero error code.
 */
int main(int argc, char **argv) {
  const char *target_system = "all";
  const char *output_base = "../cc0-assets/c-multiplatform";
  const char *explicit_output_dir = NULL;
  const char *web_dom_dir = NULL;
  const char *platform_tag = NULL;
  int theme_mode = 2; /* 0 = light, 1 = dark, 2 = both */
  int run_widgets = 1;
  int run_platforms = 1;
  int run_physics = 1;
  int include_switch_anim = 1;
  int allow_headless = 0;
  struct native_capture_session *sess = NULL;
  const struct design_system_driver *const *drivers = NULL;
  size_t driver_count = 0;
  size_t i;
  int theme_pass;
  int processed = 0;
  int exit_code = 0;
  ui_error_t rc;
  ui_error_t unload_rc;

  rc = ds_registry_register(&g_driver_material3);
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }
  rc = ds_registry_register(&g_driver_cupertino);
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }
  rc = ds_registry_register(&g_driver_fluent2);
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }
  rc = ds_registry_get_all(&drivers, &driver_count);
  if (rc != UI_ERROR_NONE) {
    return (int)rc;
  }

  for (i = 1; i < (size_t)argc; ++i) {
    if ((strcmp(argv[i], "--system") == 0 ||
         strcmp(argv[i], "--design-system") == 0 ||
         strcmp(argv[i], "-s") == 0) &&
        i + 1 < (size_t)argc) {
      target_system = argv[++i];
    } else if (strcmp(argv[i], "--output-base") == 0 && i + 1 < (size_t)argc) {
      output_base = argv[++i];
    } else if (strcmp(argv[i], "--output-dir") == 0 && i + 1 < (size_t)argc) {
      explicit_output_dir = argv[++i];
    } else if (strcmp(argv[i], "--emit-web-dom") == 0 && i + 1 < (size_t)argc) {
      web_dom_dir = argv[++i];
    } else if (strcmp(argv[i], "--platform-tag") == 0 && i + 1 < (size_t)argc) {
      platform_tag = argv[++i];
    } else if (strcmp(argv[i], "--theme") == 0 && i + 1 < (size_t)argc) {
      const char *tv = argv[++i];
      if (strcmp(tv, "light") == 0) {
        theme_mode = 0;
      } else if (strcmp(tv, "dark") == 0) {
        theme_mode = 1;
      } else {
        theme_mode = 2;
      }
    } else if (strcmp(argv[i], "--light") == 0) {
      theme_mode = 0;
    } else if (strcmp(argv[i], "--dark") == 0) {
      theme_mode = 1;
    } else if (strcmp(argv[i], "--platforms-only") == 0) {
      run_platforms = 1;
      run_widgets = 0;
      run_physics = 0;
      include_switch_anim = 0;
    } else if (strcmp(argv[i], "--no-switch-anim") == 0) {
      include_switch_anim = 0;
    } else if (strcmp(argv[i], "--physics-only") == 0) {
      run_platforms = 0;
      run_widgets = 0;
      run_physics = 1;
    } else if (strcmp(argv[i], "--widgets-only") == 0) {
      run_platforms = 0;
      run_widgets = 1;
      run_physics = 0;
    } else if (strcmp(argv[i], "--allow-headless") == 0) {
      allow_headless = 1;
    } else if (strcmp(argv[i], "--list") == 0) {
      printf("Available Design Systems:\n");
      for (i = 0; i < driver_count; ++i) {
        printf("  - %-12s : %s\n", drivers[i]->name, drivers[i]->title);
      }
      return 0;
    } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      printf("Usage: %s [OPTIONS]\n\n", argv[0]);
      printf("Options:\n");
      printf("  -s, --system <name>       Target design system (material3, "
             "cupertino, fluent2, or all)\n");
      printf("  --output-base <path>      Base output directory (default: "
             "../cc0-assets/c-multiplatform)\n");
      printf("  --theme <light|dark|both> Theme variants (default: both)\n");
      printf("  --platforms-only          Capture only host OS window "
             "platforms/<os>_{light,dark}.png\n");
      printf("  --platform-tag <slug>     Override OS slug (macos, linux, "
             "windows)\n");
      printf("  --physics-only            Capture only vendor-authentic "
             "physics telemetry animations\n");
      printf("  --widgets-only            Capture only widget matrix PNGs and "
             "animations\n");
      printf("  --emit-web-dom <dir>      Export semantic HTML5 Inspectable "
             "DOM pages for Chromium\n");
      printf("  --list                    List registered design systems\n");
      printf("  -h, --help                Show this help message\n");
      return 0;
    }
  }

  if (web_dom_dir) {
    rc = ensure_dir_exists(web_dom_dir);
    if (rc != UI_ERROR_NONE) {
      fprintf(stderr, "Failed creating web DOM dir %s (rc=%d)\n", web_dom_dir,
              (int)rc);
      return (int)rc;
    }
    rc = web_dom_capture_emit_html(web_dom_dir);
    if (rc != UI_ERROR_NONE) {
      fprintf(stderr, "Failed emitting web DOM HTML (rc=%d)\n", (int)rc);
      return (int)rc;
    }
    printf("==> Exported Inspectable Web DOM HTML pages to %s\n", web_dom_dir);
    if (!run_platforms && !run_widgets && !run_physics) {
      return 0;
    }
  }

  printf("========================================================\n");
  printf("  c-multiplatform Native OS Window Framebuffer Capture  \n");
  printf("========================================================\n");
  printf("Output Base : %s\n", output_base);
  printf("Themes      : %s\n\n", theme_mode == 2
                                     ? "Light + Dark"
                                     : (theme_mode == 1 ? "Dark" : "Light"));

  rc = native_capture_open("c-multiplatform Native Capture Studio", 1160, 760,
                           allow_headless, &sess);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "Failed to open native OS window capture session (rc=%d)\n",
            (int)rc);
    return (int)rc;
  }

  for (theme_pass = 0; theme_pass <= 1; ++theme_pass) {
    const char *theme_slug = theme_pass ? "dark" : "light";
    if ((theme_mode == 0 && theme_pass == 1) ||
        (theme_mode == 1 && theme_pass == 0)) {
      continue;
    }

    if (run_platforms) {
      char plat_dir[512];
#if defined(_MSC_VER)
      sprintf_s(plat_dir, sizeof(plat_dir), "%s/platforms", output_base);
#else
      sprintf(plat_dir, "%s/platforms", output_base);
#endif
      rc = ensure_dir_exists(plat_dir);
      if (rc != UI_ERROR_NONE) {
        exit_code = (int)rc;
        goto cleanup;
      }
      printf("==> [platforms/%s] Capturing native OS window showcase...\n",
             theme_slug);
      rc = scenes_render_platform_showcase(sess, plat_dir, platform_tag,
                                           theme_pass, include_switch_anim);
      if (rc != UI_ERROR_NONE) {
        fprintf(stderr, "Platform showcase failed (rc=%d)\n", (int)rc);
        exit_code = (int)rc;
        goto cleanup;
      }
      processed++;
    }

    if (run_widgets) {
      for (i = 0; i < driver_count; ++i) {
        enum widget_ds_kind kind = WIDGET_DS_MATERIAL3;
        char dir_buf[512];

        if (strcmp(target_system, "all") != 0 &&
            strcmp(target_system, drivers[i]->name) != 0) {
          continue;
        }
        rc = resolve_ds_kind(drivers[i]->name, &kind);
        if (rc != UI_ERROR_NONE) {
          continue;
        }

        if (explicit_output_dir) {
#if defined(_MSC_VER)
          strncpy_s(dir_buf, sizeof(dir_buf), explicit_output_dir, _TRUNCATE);
#else
          strncpy(dir_buf, explicit_output_dir, sizeof(dir_buf) - 1);
          dir_buf[sizeof(dir_buf) - 1] = '\0';
#endif
        } else {
#if defined(_MSC_VER)
          sprintf_s(dir_buf, sizeof(dir_buf), "%s/%s/%s", output_base,
                    drivers[i]->name, theme_slug);
#else
          sprintf(dir_buf, "%s/%s/%s", output_base, drivers[i]->name,
                  theme_slug);
#endif
        }

        rc = ensure_dir_exists(dir_buf);
        if (rc != UI_ERROR_NONE) {
          exit_code = (int)rc;
          goto cleanup;
        }

        printf("==> [%s/%s] Capturing 8 widget animations + 10 PNGs...\n",
               drivers[i]->name, theme_slug);
        rc = scenes_render_widget_animations(sess, kind, theme_pass, dir_buf);
        if (rc != UI_ERROR_NONE) {
          fprintf(stderr, "Widget animations failed for %s (rc=%d)\n",
                  drivers[i]->name, (int)rc);
          exit_code = (int)rc;
          goto cleanup;
        }
        rc = scenes_render_widget_statics(sess, kind, theme_pass, dir_buf);
        if (rc != UI_ERROR_NONE) {
          fprintf(stderr, "Widget statics failed for %s (rc=%d)\n",
                  drivers[i]->name, (int)rc);
          exit_code = (int)rc;
          goto cleanup;
        }
        processed++;
      }
    }

    if (run_physics) {
      char phys_dir[512];
      float max_res = 0.0f;
#if defined(_MSC_VER)
      sprintf_s(phys_dir, sizeof(phys_dir), "%s/physics", output_base);
#else
      sprintf(phys_dir, "%s/physics", output_base);
#endif
      rc = ensure_dir_exists(phys_dir);
      if (rc != UI_ERROR_NONE) {
        exit_code = (int)rc;
        goto cleanup;
      }
      printf("==> [physics/%s] Capturing vendor-authentic telemetry...\n",
             theme_slug);
      rc =
          scenes_render_physics_telemetry(sess, phys_dir, theme_pass, &max_res);
      if (rc != UI_ERROR_NONE) {
        fprintf(stderr, "Physics telemetry failed (rc=%d)\n", (int)rc);
        exit_code = (int)rc;
        goto cleanup;
      }
      printf("    Verified analytical ODE residual max|dx| = %.3e (< 1e-5)\n",
             (double)max_res);
      if (max_res >= 1e-5f) {
        fprintf(stderr, "Physics residual exceeded 1e-5 threshold!\n");
        exit_code = 2;
        goto cleanup;
      }
      processed++;
    }
  }

  if (processed == 0) {
    fprintf(stderr, "No matching capture targets executed for '%s'.\n",
            target_system);
    exit_code = 1;
    goto cleanup;
  }

  printf("\n[SUCCESS] All native OS window screenshots & animations saved!\n");

cleanup:
  if (sess) {
    ui_error_t crc = native_capture_close(sess);
    if (crc != UI_ERROR_NONE && exit_code == 0) {
      exit_code = (int)crc;
    }
  }
  unload_rc = rasterizer_unload_font();
  if (unload_rc != UI_ERROR_NONE && exit_code == 0) {
    exit_code = (int)unload_rc;
  }
  return exit_code;
}
