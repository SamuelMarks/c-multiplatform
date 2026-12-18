/**
 * @file rasterizer_io.c
 * @brief PNG file serialization for software-rasterized offscreen canvases.
 */

/* clang-format off */
#include "rasterizer.h"
#include "ui_test_visual.h"
/* clang-format on */

ui_error_t save_canvas_png(const struct canvas *c, const char *filepath) {
  if (!c || !c->pixels || !filepath) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return ui_visual_write_heatmap_to_disk(filepath, c->pixels, c->width,
                                         c->height);
}
