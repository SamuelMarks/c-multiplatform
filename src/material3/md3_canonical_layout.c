/**
 * @file md3_canonical_layout.c
 * @brief Implementation of Material 3 Adaptive Canonical Layout component
 * wrapping ui_canonical_layout_base.
 */

/* clang-format off */
#include "material3/md3_canonical_layout.h"
#include "material3/md3_shell_layout_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_arena_create.
 * @param sz Initial size.
 * @param out Output arena pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_arena_create(size_t sz, struct ui_arena **out) {
  if (g_md3_shell_layout_mock_fail == 16) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_arena_create(sz, out);
}

/**
 * @brief Mock for ui_canonical_layout_base_create.
 * @param a Arena pointer.
 * @param cfg Configuration.
 * @param out Output layout pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_canonical_layout_base_create(struct ui_arena *a,
                                  const struct ui_canonical_layout_config *cfg,
                                  struct ui_canonical_layout_base **out) {
  if (g_md3_shell_layout_mock_fail == 17) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_canonical_layout_base_create(a, cfg, out);
}

/**
 * @brief Mock for ui_canonical_layout_base_destroy.
 * @param b Layout pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_canonical_layout_base_destroy(struct ui_canonical_layout_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 18) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc,
                                   (ui_canonical_layout_base_destroy)(b));
}

/**
 * @brief Mock for ui_arena_destroy.
 * @param a Arena pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_arena_destroy(struct ui_arena *a) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 19) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_arena_destroy)(a));
}

/**
 * @brief Mock for ui_canonical_layout_base_set_size_class.
 * @param b Layout pointer.
 * @param sc Size class.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_canonical_layout_base_set_size_class(struct ui_canonical_layout_base *b,
                                          enum ui_window_size_class sc) {
  if (g_md3_shell_layout_mock_fail == 20) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_canonical_layout_base_set_size_class(b, sc);
}

/**
 * @brief Mock for ui_canonical_layout_base_set_body.
 * @param b Layout pointer.
 * @param c Component pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_canonical_layout_base_set_body(struct ui_canonical_layout_base *b,
                                    struct ui_component *c) {
  if (g_md3_shell_layout_mock_fail == 21) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_canonical_layout_base_set_body(b, c);
}

/**
 * @brief Mock for ui_canonical_layout_base_set_leading_pane.
 * @param b Layout pointer.
 * @param c Component pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_canonical_layout_base_set_leading_pane(struct ui_canonical_layout_base *b,
                                            struct ui_component *c) {
  if (g_md3_shell_layout_mock_fail == 22) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_canonical_layout_base_set_leading_pane(b, c);
}

/**
 * @brief Mock for ui_canonical_layout_base_set_trailing_pane.
 * @param b Layout pointer.
 * @param c Component pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_canonical_layout_base_set_trailing_pane(struct ui_canonical_layout_base *b,
                                             struct ui_component *c) {
  if (g_md3_shell_layout_mock_fail == 23) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_canonical_layout_base_set_trailing_pane(b, c);
}
/** @cond */
#undef ui_arena_create
#define ui_arena_create mock_arena_create
#undef ui_canonical_layout_base_create
#define ui_canonical_layout_base_create mock_canonical_layout_base_create
#undef ui_canonical_layout_base_destroy
#define ui_canonical_layout_base_destroy mock_canonical_layout_base_destroy
#undef ui_arena_destroy
#define ui_arena_destroy mock_arena_destroy
#undef ui_canonical_layout_base_set_size_class
#define ui_canonical_layout_base_set_size_class                                \
  mock_canonical_layout_base_set_size_class
#undef ui_canonical_layout_base_set_body
#define ui_canonical_layout_base_set_body mock_canonical_layout_base_set_body
#undef ui_canonical_layout_base_set_leading_pane
#define ui_canonical_layout_base_set_leading_pane                              \
  mock_canonical_layout_base_set_leading_pane
#undef ui_canonical_layout_base_set_trailing_pane
#define ui_canonical_layout_base_set_trailing_pane                             \
  mock_canonical_layout_base_set_trailing_pane
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* Canonical Layout Implementation                                           */
/* ========================================================================= */

/** @brief md3_canonical_layout_create function. */
ui_error_t
md3_canonical_layout_create(struct ui_engine *engine,
                            enum md3_canonical_layout_type type,
                            struct md3_canonical_layout **out_layout) {
  struct md3_canonical_layout *lay = NULL;
  struct ui_canonical_layout_config config;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_layout ||
      (type != MD3_CANONICAL_LAYOUT_LIST_DETAIL &&
       type != MD3_CANONICAL_LAYOUT_SUPPORTING_PANE &&
       type != MD3_CANONICAL_LAYOUT_FEED)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  lay = (struct md3_canonical_layout *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_canonical_layout));
  if (!lay) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(lay, 0, sizeof(struct md3_canonical_layout));
  lay->type = type;
  lay->size_class = UI_WINDOW_SIZE_CLASS_MEDIUM;
  lay->split_ratio =
      (type == MD3_CANONICAL_LAYOUT_SUPPORTING_PANE) ? 0.35f : 0.40f;
  lay->feed_columns = (type == MD3_CANONICAL_LAYOUT_FEED) ? 2 : 1;

  rc = ui_arena_create(4096, &lay->arena);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  memset(&config, 0, sizeof(config));
  config.initial_size_class = UI_WINDOW_SIZE_CLASS_MEDIUM;
  config.has_leading_pane = UI_TRUE;
  config.has_trailing_pane =
      (type == MD3_CANONICAL_LAYOUT_SUPPORTING_PANE) ? UI_TRUE : UI_FALSE;
  config.has_bottom_bar = UI_FALSE;

  rc = ui_canonical_layout_base_create(lay->arena, &config, &lay->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_layout = lay;
  lay = NULL;

cleanup:
  if (lay) {
    md3_canonical_layout_destroy(lay);
  }
  return rc;
}

/** @brief md3_canonical_layout_destroy function. */
ui_error_t md3_canonical_layout_destroy(struct md3_canonical_layout *layout) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!layout) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (layout->base) {
    rc = ui_error_coalesce_destroy(
        rc, ui_canonical_layout_base_destroy(layout->base));
  }

  if (layout->arena) {
    rc = ui_error_coalesce_destroy(rc, ui_arena_destroy(layout->arena));
  }

  C_MULTIPLATFORM_FREE(layout);
  return rc;
}

/** @brief md3_canonical_layout_set_size_class function. */
ui_error_t
md3_canonical_layout_set_size_class(struct md3_canonical_layout *layout,
                                    enum ui_window_size_class size_class) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!layout || (size_class != UI_WINDOW_SIZE_CLASS_COMPACT &&
                  size_class != UI_WINDOW_SIZE_CLASS_MEDIUM &&
                  size_class != UI_WINDOW_SIZE_CLASS_EXPANDED)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_canonical_layout_base_set_size_class(layout->base, size_class);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  layout->size_class = size_class;
  if (layout->type == MD3_CANONICAL_LAYOUT_FEED) {
    if (size_class == UI_WINDOW_SIZE_CLASS_COMPACT) {
      layout->feed_columns = 1;
    } else if (size_class == UI_WINDOW_SIZE_CLASS_MEDIUM) {
      layout->feed_columns = 2;
    } else {
      layout->feed_columns = 3;
    }
  }

  return UI_ERROR_NONE;
}

/** @brief md3_canonical_layout_get_size_class function. */
ui_error_t
md3_canonical_layout_get_size_class(const struct md3_canonical_layout *layout,
                                    enum ui_window_size_class *out_size_class) {
  if (!layout || !out_size_class) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_size_class = layout->size_class;
  return UI_ERROR_NONE;
}

/** @brief md3_canonical_layout_set_body function. */
ui_error_t md3_canonical_layout_set_body(struct md3_canonical_layout *layout,
                                         struct ui_component *body) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!layout || !body) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_canonical_layout_base_set_body(layout->base, body);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  layout->body = body;

  return UI_ERROR_NONE;
}

/** @brief md3_canonical_layout_set_leading_pane function. */
ui_error_t
md3_canonical_layout_set_leading_pane(struct md3_canonical_layout *layout,
                                      struct ui_component *leading) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!layout || !leading) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_canonical_layout_base_set_leading_pane(layout->base, leading);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  layout->leading_pane = leading;

  return UI_ERROR_NONE;
}

/** @brief md3_canonical_layout_set_trailing_pane function. */
ui_error_t
md3_canonical_layout_set_trailing_pane(struct md3_canonical_layout *layout,
                                       struct ui_component *trailing) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!layout || !trailing) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_canonical_layout_base_set_trailing_pane(layout->base, trailing);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  layout->trailing_pane = trailing;

  return UI_ERROR_NONE;
}

/** @brief md3_canonical_layout_set_split_ratio function. */
ui_error_t
md3_canonical_layout_set_split_ratio(struct md3_canonical_layout *layout,
                                     float ratio) {
  if (!layout || ratio < 0.1f || ratio > 0.9f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  layout->split_ratio = ratio;
  return UI_ERROR_NONE;
}
