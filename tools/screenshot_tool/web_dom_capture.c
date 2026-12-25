/**
 * @file web_dom_capture.c
 * @brief Emits real inspectable HTML5 DOM + ARIA + CSS Custom Property
 * workspace pages (`#app-root`) driven by `md3_color_scheme_create`,
 * `fluent2_palette_init`, and `md3_shape_to_svg_path` for headless Chromium
 * capture (strict C89 `< 509`-char string literals).
 */

/* clang-format off */
#include "web_dom_capture.h"
#include "fluent2/fluent2_tokens.h"
#include "material3/md3_color.h"
#include "material3/md3_shape_morph.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Formats a `ui_color_t` into a `#RRGGBB` CSS hex string.
 * @param col Source ARGB color.
 * @param out_hex Output 8-byte buffer (`#RRGGBB\0`).
 * @return UI_ERROR_NONE.
 */
static ui_error_t format_css_hex(ui_color_t col, char out_hex[8]) {
  unsigned int r = (unsigned int)UI_COLOR_RED(col);
  unsigned int g = (unsigned int)UI_COLOR_GREEN(col);
  unsigned int b = (unsigned int)UI_COLOR_BLUE(col);
#if defined(_MSC_VER)
  sprintf_s(out_hex, 8, "#%02X%02X%02X", r, g, b);
#else
  sprintf(out_hex, "#%02X%02X%02X", r, g, b);
#endif
  return UI_ERROR_NONE;
}

/**
 * @brief Writes a NULL-terminated array of short C89 lines to `fp`.
 * @param fp Open file handle.
 * @param lines NULL-terminated array of short strings (< 500 chars each).
 * @return UI_ERROR_NONE on success, or UI_ERROR_IO_FAILED.
 */
static ui_error_t write_line_table(FILE *fp, const char *const *lines) {
  size_t i;
  for (i = 0; lines[i] != NULL; ++i) {
    if (fputs(lines[i], fp) == EOF) {
      return UI_ERROR_IO_FAILED;
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Writes a single Light or Dark Inspectable Web DOM HTML5 document.
 * @param filepath Output `.html` path.
 * @param is_dark Non-zero for Dark theme, `0` for Light theme.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t emit_single_web_dom_page(const char *filepath, int is_dark) {
  static const char *const css_rules[] = {
      "* { box-sizing: border-box; margin: 0; padding: 0; }\n",
      "body { width: 1040px; height: 640px; overflow: hidden;\n",
      "  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', "
      "sans-serif;\n",
      "  background: var(--md-sys-color-surface); color: "
      "var(--md-sys-color-on-surface); }\n",
      "#browser-chrome { height: 42px; display: flex; align-items: center; "
      "gap: 12px;\n",
      "  padding: 0 16px; background: var(--md-sys-color-surface-high);\n",
      "  border-bottom: 1px solid var(--md-sys-color-outline-variant); "
      "font-size: 12px; }\n",
      ".dots { display: flex; gap: 6px; }\n",
      ".dot { width: 11px; height: 11px; border-radius: 99px; "
      "display:inline-block; }\n",
      ".urlbar { flex: 1; padding: 5px 14px; border-radius: 99px;\n",
      "  background: var(--md-sys-color-surface); border: 1px solid "
      "var(--md-sys-color-outline-variant);\n",
      "  color: var(--md-sys-color-on-surface-variant); font-family: "
      "ui-monospace, monospace; font-size: 11.5px; }\n",
      ".badge-wasm { padding: 4px 10px; border-radius: 99px; font-weight: 600; "
      "font-size: 11px;\n",
      "  background: var(--md-sys-color-secondary-container); color: "
      "var(--md-sys-color-on-secondary-container); }\n",
      "#app-root { display: grid; grid-template-columns: 206px 1fr 278px; "
      "height: 598px; }\n",
      "nav[role='navigation'] { padding: 16px 12px; background: "
      "var(--md-sys-color-surface-container);\n",
      "  border-right: 1px solid var(--md-sys-color-outline-variant); display: "
      "flex; flex-direction: column; gap: 6px; }\n",
      ".brand-row { display: flex; align-items: center; gap: 10px; padding: "
      "4px 8px 12px; font-weight: 700; font-size: 14px; }\n",
      ".nav-item { padding: 9px 12px; border-radius: 99px; font-size: 12.5px; "
      "font-weight: 500;\n",
      "  color: var(--md-sys-color-on-surface-variant); display: flex; "
      "justify-content: space-between; }\n",
      ".nav-item[aria-current='page'] { background: "
      "var(--md-sys-color-secondary-container);\n",
      "  color: var(--md-sys-color-on-secondary-container); font-weight: 600; "
      "}\n",
      "main { padding: 18px 20px; display: flex; flex-direction: column; gap: "
      "14px; }\n",
      ".top-row { display: flex; justify-content: space-between; align-items: "
      "center; }\n",
      ".ds-pills { display: flex; gap: 6px; }\n",
      ".pill { padding: 5px 11px; border-radius: 99px; font-size: 11.5px; "
      "font-weight: 600;\n",
      "  border: 1px solid var(--md-sys-color-outline-variant); background: "
      "var(--md-sys-color-surface-container); }\n",
      ".pill.active { background: var(--md-sys-color-primary); color: "
      "var(--md-sys-color-on-primary); border-color: transparent; }\n",
      ".cards { display: grid; grid-template-columns: repeat(3, 1fr); gap: "
      "10px; }\n",
      ".card { padding: 12px; border-radius: 16px; background: "
      "var(--md-sys-color-surface-container);\n",
      "  border: 1px solid var(--md-sys-color-outline-variant); display: flex; "
      "flex-direction: column; gap: 6px; }\n",
      ".card h4 { font-size: 10.5px; text-transform: uppercase; "
      "letter-spacing: 0.04em; color: var(--md-sys-color-on-surface-variant); "
      "}\n",
      ".metric { font-size: 20px; font-weight: 700; }\n",
      ".controls-card { padding: 14px; border-radius: 16px; background: "
      "var(--md-sys-color-surface-container);\n",
      "  border: 1px solid var(--md-sys-color-outline-variant); display: flex; "
      "align-items: center; gap: 10px; }\n",
      "button.cta { padding: 8px 16px; border-radius: 99px; border: none; "
      "font-weight: 600; font-size: 12px;\n",
      "  background: var(--md-sys-color-primary); color: "
      "var(--md-sys-color-on-primary); }\n",
      "button.tonal { padding: 8px 14px; border-radius: 99px; border: none; "
      "font-weight: 600; font-size: 12px;\n",
      "  background: var(--md-sys-color-secondary-container); color: "
      "var(--md-sys-color-on-secondary-container); }\n",
      "input.field { padding: 7px 11px; border-radius: 8px; border: 1.5px "
      "solid var(--md-sys-color-primary);\n",
      "  background: var(--md-sys-color-surface); color: "
      "var(--md-sys-color-on-surface); font-size: 12px; width: 185px; }\n",
      "table[role='grid'] { width: 100%; border-collapse: collapse; font-size: "
      "12px;\n",
      "  background: var(--md-sys-color-surface-container); border-radius: "
      "14px; overflow: hidden;\n",
      "  border: 1px solid var(--md-sys-color-outline-variant); }\n",
      "th, td { text-align: left; padding: 8px 11px; border-bottom: 1px solid "
      "var(--md-sys-color-outline-variant); }\n",
      "th { font-size: 10.5px; text-transform: uppercase; color: "
      "var(--md-sys-color-on-surface-variant); }\n",
      NULL};
  static const char *const main_html[] = {
      "    <div class=\"nav-item\" "
      "aria-current=\"page\"><span>Overview</span><span>*</span></div>\n",
      "    <div class=\"nav-item\"><span>Design "
      "Tokens</span><span>48</span></div>\n",
      "    <div class=\"nav-item\"><span>Spring "
      "Physics</span><span>1:1</span></div>\n",
      "    <div class=\"nav-item\"><span>Reactive "
      "Forms</span><span>CVA</span></div>\n",
      "    <div "
      "class=\"nav-item\"><span>Accessibility</span><span>AA</span></div>\n",
      "  </nav>\n  <main>\n    <div class=\"top-row\">\n",
      "      <div><h2 style=\"font-size:18px\">Cross-Design-System "
      "Studio</h2>\n",
      "      <p style=\"font-size:11.5px;color:var(--md-sys-color-on-surface-"
      "variant)\">W3C CSS Grid + Signals + Headless CDK in Real HTML5 DOM</p>"
      "</div>\n",
      "      <div class=\"ds-pills\"><span class=\"pill active\">Material "
      "3</span><span class=\"pill\">Cupertino</span><span class=\"pill\">"
      "Fluent 2</span></div>\n    </div>\n",
      "    <div class=\"cards\">\n",
      "      <div class=\"card\"><h4>Spring ODE Residual</h4><div "
      "class=\"metric\">&lt; 1e-6</div><span style=\"font-size:11px\">Exact "
      "analytical harmonic solver</span></div>\n",
      "      <div class=\"card\"><h4>Frame Budget</h4><div "
      "class=\"metric\">0.42 ms</div><span style=\"font-size:11px\">120 Hz "
      "zero-GC C89 tick</span></div>\n",
      "      <div class=\"card\"><h4>ARIA + A11y Tree</h4><div "
      "class=\"metric\">100% DOM</div><span style=\"font-size:11px\">Screen-"
      "reader &amp; Cmd+F native</span></div>\n    </div>\n",
      "    <div class=\"controls-card\">\n",
      "      <button class=\"cta\" role=\"button\" "
      "aria-pressed=\"false\">Deploy Release</button>\n",
      "      <button class=\"tonal\" role=\"button\">Preview Theme</button>\n",
      "      <input class=\"field\" type=\"text\" value=\"samuel@offscale.io\" "
      "aria-invalid=\"false\"/>\n    </div>\n",
      "    <table role=\"grid\" aria-label=\"Active Runtime Targets\">\n",
      "      <thead><tr><th>Target</th><th>Surface</th><th>Design "
      "System</th><th>Status</th></tr></thead>\n      <tbody>\n",
      "        <tr><td>macOS ARM64</td><td>Cocoa NSWindow + "
      "OpenGL</td><td>Cupertino HIG</td><td>120 FPS</td></tr>\n",
      "        <tr><td>Windows 11</td><td>Win32 HWND + WGL</td><td>Fluent 2 "
      "Acrylic</td><td>120 FPS</td></tr>\n",
      "        <tr><td>Linux Debian 13</td><td>X11 / Wayland + "
      "EGL</td><td>Material 3 Expressive</td><td>120 FPS</td></tr>\n",
      "        <tr><td>WebAssembly</td><td>Inspectable HTML5 "
      "#app-root</td><td>Live Hot-Swap</td><td>Active</td></tr>\n",
      "      </tbody>\n    </table>\n  </main>\n",
      NULL};
  static const char *const inspector_tree[] = {
      "  <aside class=\"inspector\" aria-label=\"DOM Inspector\">\n",
      "    <div class=\"insp-hdr\"><span>Elements • "
      "#app-root</span><span>DevTools</span></div>\n",
      "    <div>&lt;<span class=\"tag\">div</span> <span "
      "class=\"attr\">id</span>=\"app-root\" <span "
      "class=\"attr\">role</span>=\"application\"&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&lt;<span class=\"tag\">nav</span> <span "
      "class=\"attr\">role</span>=\"navigation\"&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&nbsp;&nbsp;&lt;<span class=\"tag\">svg</span> "
      "&lt;<span class=\"tag\">path</span> "
      "<span class=\"attr\">d</span>=\"M 41.2...\"/&gt;&lt;/svg&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&lt;/<span class=\"tag\">nav</span>&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&lt;<span class=\"tag\">main</span>&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&nbsp;&nbsp;&lt;<span class=\"tag\">button</span> "
      "<span class=\"attr\">aria-pressed</span>=\"false\"&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&nbsp;&nbsp;&lt;<span class=\"tag\">input</span> "
      "<span class=\"attr\">aria-invalid</span>=\"false\"/&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&nbsp;&nbsp;&lt;<span class=\"tag\">table</span> "
      "<span class=\"attr\">role</span>=\"grid\"&gt;...&lt;/table&gt;</div>\n",
      "    <div>&nbsp;&nbsp;&lt;/<span class=\"tag\">main</span>&gt;</div>\n",
      NULL};

  struct md3_color_scheme m3;
  struct fluent2_palette fl;
  struct md3_shape clover;
  char svg_path[2048];
  char h_bg[8], h_surf[8], h_surf_hi[8], h_pri[8], h_on_pri[8];
  char h_sec_c[8], h_on_sec_c[8], h_txt[8], h_sub[8], h_out[8], h_fl[8];
  FILE *fp = NULL;
  ui_error_t rc;
#if defined(_MSC_VER)
  errno_t ferr;
#endif

  rc = md3_color_scheme_create(UI_COLOR_ARGB(255, 103, 80, 164), is_dark,
                               MD3_PALETTE_MODE_TONAL_SPOT, &m3);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = fluent2_palette_init(is_dark, &fl);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = md3_shape_create_expressive(MD3_EXPRESSIVE_SHAPE_CLOVER_4, 64, &clover);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = md3_shape_to_svg_path(&clover, 44.0f, 44.0f, svg_path, sizeof(svg_path));
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = format_css_hex(m3.surface, h_bg);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.surface_container_low, h_surf);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.surface_container_high, h_surf_hi);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.primary, h_pri);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.on_primary, h_on_pri);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.secondary_container, h_sec_c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.on_secondary_container, h_on_sec_c);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.on_surface, h_txt);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.on_surface_variant, h_sub);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(m3.outline_variant, h_out);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = format_css_hex(fl.brand, h_fl);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  ferr = fopen_s(&fp, filepath, "wb");
  if (ferr != 0 || !fp) {
    return UI_ERROR_IO_FAILED;
  }
#else
  fp = fopen(filepath, "wb");
  if (!fp) {
    return UI_ERROR_IO_FAILED;
  }
#endif

  fprintf(fp,
          "<!DOCTYPE html>\n<html lang=\"en\" data-theme=\"%s\">\n"
          "<head><meta charset=\"utf-8\"><style>\n:root {\n"
          "  --md-sys-color-surface: %s;\n"
          "  --md-sys-color-surface-container: %s;\n"
          "  --md-sys-color-surface-high: %s;\n"
          "  --md-sys-color-primary: %s;\n"
          "  --md-sys-color-on-primary: %s;\n",
          is_dark ? "dark" : "light", h_bg, h_surf, h_surf_hi, h_pri, h_on_pri);

  fprintf(fp,
          "  --md-sys-color-secondary-container: %s;\n"
          "  --md-sys-color-on-secondary-container: %s;\n"
          "  --md-sys-color-on-surface: %s;\n"
          "  --md-sys-color-on-surface-variant: %s;\n"
          "  --md-sys-color-outline-variant: %s;\n"
          "  --fluent2-brand: %s;\n}\n",
          h_sec_c, h_on_sec_c, h_txt, h_sub, h_out, h_fl);

  rc = write_line_table(fp, css_rules);
  if (rc != UI_ERROR_NONE) {
    fclose(fp);
    return rc;
  }

  fprintf(fp,
          "aside.inspector { background: %s; color: %s; border-left: 1px solid "
          "var(--md-sys-color-outline-variant); padding: 14px; font-family: "
          "ui-monospace, Menlo, monospace; font-size: 10.8px; line-height: "
          "1.55; }\n"
          ".insp-hdr { font-family: sans-serif; font-weight: 700; "
          "padding-bottom: 8px; margin-bottom: 8px; border-bottom: 1px solid "
          "var(--md-sys-color-outline-variant); display:flex; "
          "justify-content:space-between; }\n"
          ".tag { color: %s; font-weight: 600; } .attr { color: %s; }\n"
          "</style></head>\n<body>\n",
          is_dark ? "#141318" : "#F5F3F9", is_dark ? "#E6E1E5" : "#1C1B1F",
          is_dark ? "#D0BCFF" : "#6750A4", is_dark ? "#7FD8BE" : "#006C51");

  fprintf(fp,
          "<div id=\"browser-chrome\"><div class=\"dots\">"
          "<span class=\"dot\" style=\"background:#FF5F56\"></span>"
          "<span class=\"dot\" style=\"background:#FFBD2E\"></span>"
          "<span class=\"dot\" style=\"background:#27C93F\"></span></div>"
          "<div class=\"urlbar\">wasm://c-multiplatform.local/#app-root — "
          "Real Semantic HTML5 DOM + ARIA Bridge (Zero Canvas Blob)</div>"
          "<span class=\"badge-wasm\">WASM C89 • %s</span></div>\n",
          is_dark ? "Dark" : "Light");

  fprintf(fp,
          "<div id=\"app-root\" role=\"application\" "
          "aria-label=\"c-multiplatform Workspace\">\n"
          "  <nav role=\"navigation\" aria-label=\"Primary\">\n"
          "    <div class=\"brand-row\"><svg width=\"30\" height=\"30\" "
          "viewBox=\"0 0 44 44\"><path d=\"%s\" fill=\"%s\"/></svg>"
          "<span>c-multiplatform</span></div>\n",
          svg_path, h_pri);

  rc = write_line_table(fp, main_html);
  if (rc != UI_ERROR_NONE) {
    fclose(fp);
    return rc;
  }
  rc = write_line_table(fp, inspector_tree);
  if (rc != UI_ERROR_NONE) {
    fclose(fp);
    return rc;
  }

  fprintf(fp,
          "    <div style=\"margin-top:10px;padding-top:10px;border-top:1px "
          "solid var(--md-sys-color-outline-variant)\">\n"
          "      <div>/* Computed CSS Custom Props */</div>\n"
          "      <div><span class=\"attr\">--md-sys-color-primary</span>: "
          "%s;</div>\n"
          "      <div><span class=\"attr\">--md-sys-color-surface</span>: "
          "%s;</div>\n"
          "      <div><span class=\"attr\">--fluent2-brand</span>: "
          "%s;</div>\n    </div>\n  </aside>\n</div>\n</body>\n</html>\n",
          h_pri, h_bg, h_fl);

  if (fclose(fp) != 0) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

ui_error_t web_dom_capture_emit_html(const char *output_dir) {
  char light_path[512];
  char dark_path[512];
  ui_error_t rc;

  if (!output_dir || strlen(output_dir) > 460) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  sprintf_s(light_path, sizeof(light_path), "%s/web_light.html", output_dir);
  sprintf_s(dark_path, sizeof(dark_path), "%s/web_dark.html", output_dir);
#else
  sprintf(light_path, "%s/web_light.html", output_dir);
  sprintf(dark_path, "%s/web_dark.html", output_dir);
#endif

  rc = emit_single_web_dom_page(light_path, 0);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return emit_single_web_dom_page(dark_path, 1);
}
