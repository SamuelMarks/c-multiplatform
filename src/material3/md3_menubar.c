/**
 * @file md3_menubar.c
 * @brief Implementation of Material 3 Menubar component wrapping
 * ui_menubar_base.
 */

/* clang-format off */
#include "material3/md3_menubar.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_dom_node.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_menubar_base_create.
 * @param out Output menubar pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_menubar_base_create(struct ui_menubar_base **out) {
  if (g_md3_overlay_menus_mock_fail == 22) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_menubar_base_create(out);
}

/**
 * @brief Mock for ui_menubar_base_destroy.
 * @param b Menubar base pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_menubar_base_destroy(struct ui_menubar_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 23) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_menubar_base_destroy)(b));
}

/**
 * @brief Mock for ui_dom_node_create.
 * @param t Node type.
 * @param out Output DOM node pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_dom_node_create(enum ui_dom_node_type t,
                                       struct ui_dom_node **out) {
  if (g_md3_overlay_menus_mock_fail == 24) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_dom_node_create(t, out);
}

/**
 * @brief Mock for ui_menubar_base_append_item.
 * @param b Menubar pointer.
 * @param i Item component.
 * @return ui_error_t result code.
 */
static ui_error_t mock_menubar_base_append_item(struct ui_menubar_base *b,
                                                struct ui_component *i) {
  if (g_md3_overlay_menus_mock_fail == 25) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_menubar_base_append_item(b, i);
}
/** @cond */
#undef ui_menubar_base_create
#define ui_menubar_base_create mock_menubar_base_create
#undef ui_menubar_base_destroy
#define ui_menubar_base_destroy mock_menubar_base_destroy
#undef ui_dom_node_create
#define ui_dom_node_create mock_dom_node_create
#undef ui_menubar_base_append_item
#define ui_menubar_base_append_item mock_menubar_base_append_item
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Menubar Implementation                                                    */
/* ========================================================================= */

/** @brief md3_menubar_create function. */
ui_error_t md3_menubar_create(struct ui_engine *engine,
                              struct md3_menubar **out_menubar) {
  struct md3_menubar *mb = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_menubar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  mb = (struct md3_menubar *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_menubar));
  if (!mb) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(mb, 0, sizeof(struct md3_menubar));

  rc = ui_menubar_base_create(&mb->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_menubar = mb;
  mb = NULL;

cleanup:
  if (mb) {
    md3_menubar_destroy(mb);
  }
  return rc;
}

/** @brief md3_menubar_destroy function. */
ui_error_t md3_menubar_destroy(struct md3_menubar *menubar) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!menubar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (menubar->base) {
    rc = ui_error_coalesce_destroy(rc, ui_menubar_base_destroy(menubar->base));
  }

  C_MULTIPLATFORM_FREE(menubar);
  return rc;
}

/** @brief md3_menubar_append_item function. */
ui_error_t md3_menubar_append_item(struct md3_menubar *menubar,
                                   struct ui_component *item) {
  int created_shadow_root = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!menubar || !item) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!item->shadow_root) {
    rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &item->shadow_root);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    created_shadow_root = 1;
  }

  rc = ui_menubar_base_append_item(menubar->base, item);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  created_shadow_root = 0;

  menubar->item_count++;

cleanup:
  if (created_shadow_root) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(item->shadow_root));
    item->shadow_root = NULL;
  }
  return rc;
}

/* ========================================================================= */
