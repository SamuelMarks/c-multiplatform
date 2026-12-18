/**
 * @file md3_scaffold.c
 * @brief Implementation of Material 3 App Shell Scaffold component wrapping
 * ui_scaffold_base.
 */

/* clang-format off */
#include "material3/md3_scaffold.h"
#include "material3/md3_shell_layout_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_scaffold_base_create.
 * @param out Output scaffold pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_scaffold_base_create(struct ui_scaffold_base **out) {
  if (g_md3_shell_layout_mock_fail == 12) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_scaffold_base_create(out);
}

/**
 * @brief Mock for ui_scaffold_base_destroy.
 * @param b Scaffold base pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_scaffold_base_destroy(struct ui_scaffold_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_shell_layout_mock_fail == 13) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_scaffold_base_destroy)(b));
}

/**
 * @brief Mock for ui_scaffold_base_set_top_bar.
 * @param s Scaffold pointer.
 * @param tb Top bar component.
 * @return ui_error_t result code.
 */
static ui_error_t mock_scaffold_base_set_top_bar(struct ui_scaffold_base *s,
                                                 struct ui_component *tb) {
  if (g_md3_shell_layout_mock_fail == 14) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_scaffold_base_set_top_bar(s, tb);
}

/**
 * @brief Mock for ui_scaffold_base_set_main_content.
 * @param s Scaffold pointer.
 * @param c Main content component.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_scaffold_base_set_main_content(struct ui_scaffold_base *s,
                                    struct ui_component *c) {
  if (g_md3_shell_layout_mock_fail == 15) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_scaffold_base_set_main_content(s, c);
}
/** @cond */
#undef ui_scaffold_base_create
#define ui_scaffold_base_create mock_scaffold_base_create
#undef ui_scaffold_base_destroy
#define ui_scaffold_base_destroy mock_scaffold_base_destroy
#undef ui_scaffold_base_set_top_bar
#define ui_scaffold_base_set_top_bar mock_scaffold_base_set_top_bar
#undef ui_scaffold_base_set_main_content
#define ui_scaffold_base_set_main_content mock_scaffold_base_set_main_content
#undef ui_dom_node_create
#define ui_dom_node_create md3_shell_mock_dom_node_create
#undef ui_dom_node_destroy
#define ui_dom_node_destroy md3_shell_mock_dom_node_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* Scaffold Implementation                                                   */
/* ========================================================================= */

/** @brief md3_scaffold_create function. */
ui_error_t md3_scaffold_create(struct ui_engine *engine,
                               struct md3_scaffold **out_scaffold) {
  struct md3_scaffold *scf;
  ui_error_t rc;

  if (!engine || !out_scaffold) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scf = (struct md3_scaffold *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_scaffold));
  if (!scf) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(scf, 0, sizeof(struct md3_scaffold));

  rc = ui_scaffold_base_create(&scf->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(scf);
    return rc;
  }

  *out_scaffold = scf;
  return UI_ERROR_NONE;
}

/** @brief md3_scaffold_destroy function. */
ui_error_t md3_scaffold_destroy(struct md3_scaffold *scaffold) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!scaffold) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (scaffold->base) {
    rc =
        ui_error_coalesce_destroy(rc, ui_scaffold_base_destroy(scaffold->base));
  }

  C_MULTIPLATFORM_FREE(scaffold);
  return rc;
}

/** @brief md3_scaffold_set_top_bar function. */
ui_error_t md3_scaffold_set_top_bar(struct md3_scaffold *scaffold,
                                    struct ui_component *top_bar) {
  int created_shadow = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!scaffold || !top_bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!top_bar->shadow_root) {
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &top_bar->shadow_root);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    created_shadow = 1;
  }

  rc = ui_scaffold_base_set_top_bar(scaffold->base, top_bar);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  created_shadow = 0;
  scaffold->top_bar = top_bar;

cleanup:
  if (created_shadow) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_dom_node_destroy(top_bar->shadow_root));
    top_bar->shadow_root = NULL;
  }
  return rc;
}

/** @brief md3_scaffold_set_bottom_bar function. */
ui_error_t md3_scaffold_set_bottom_bar(struct md3_scaffold *scaffold,
                                       struct ui_component *bottom_bar) {
  if (!scaffold || !bottom_bar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scaffold->bottom_bar = bottom_bar;
  return UI_ERROR_NONE;
}

/** @brief md3_scaffold_set_side_nav function. */
ui_error_t md3_scaffold_set_side_nav(struct md3_scaffold *scaffold,
                                     struct ui_component *side_nav) {
  if (!scaffold || !side_nav) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scaffold->side_nav = side_nav;
  return UI_ERROR_NONE;
}

/** @brief md3_scaffold_set_main_content function. */
ui_error_t md3_scaffold_set_main_content(struct md3_scaffold *scaffold,
                                         struct ui_component *content) {
  int created_shadow = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!scaffold || !content) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!content->shadow_root) {
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &content->shadow_root);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    created_shadow = 1;
  }

  rc = ui_scaffold_base_set_main_content(scaffold->base, content);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  created_shadow = 0;
  scaffold->main_content = content;

cleanup:
  if (created_shadow) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_dom_node_destroy(content->shadow_root));
    content->shadow_root = NULL;
  }
  return rc;
}

/** @brief md3_scaffold_set_fab function. */
ui_error_t md3_scaffold_set_fab(struct md3_scaffold *scaffold,
                                struct ui_component *fab, int cradle_docked) {
  if (!scaffold || !fab) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scaffold->fab = fab;
  scaffold->fab_cradle_docked = (cradle_docked != 0);
  return UI_ERROR_NONE;
}

/** @brief md3_scaffold_set_safe_area function. */
ui_error_t md3_scaffold_set_safe_area(struct md3_scaffold *scaffold, float top,
                                      float bottom, float left, float right) {
  if (!scaffold || top < 0.0f || bottom < 0.0f || left < 0.0f || right < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scaffold->safe_area_top = top;
  scaffold->safe_area_bottom = bottom;
  scaffold->safe_area_left = left;
  scaffold->safe_area_right = right;
  return UI_ERROR_NONE;
}

/** @brief md3_scaffold_on_scroll function. */
ui_error_t md3_scaffold_on_scroll(struct md3_scaffold *scaffold,
                                  float scroll_offset_y) {
  if (!scaffold) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scaffold->scroll_offset_y = scroll_offset_y;
  if (scroll_offset_y > 4.0f) {
    scaffold->top_bar_elevation = 2.0f;
    scaffold->bottom_bar_elevation = 2.0f;
  } else {
    scaffold->top_bar_elevation = 0.0f;
    scaffold->bottom_bar_elevation = 0.0f;
  }

  return UI_ERROR_NONE;
}
