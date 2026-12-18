/**
 * @file md3_accordion.c
 * @brief Implementation of Material 3 Accordion and Expansion Panel components
 * wrapping ui_accordion_base and ui_disclosure_base.
 */

/* clang-format off */
#include "material3/md3_accordion.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock failure selector for md3_containment tests. */
int g_md3_containment_mock_fail = 0;

/** @brief Mock wrapper for ui_accordion_base_create. */
static ui_error_t mock_accordion_base_create(struct ui_accordion_base **out) {
  if (g_md3_containment_mock_fail == 1)
    return UI_ERROR_UNKNOWN;
  return (ui_accordion_base_create)(out);
}
/** @brief Mock wrapper for ui_accordion_base_destroy. */
static ui_error_t mock_accordion_base_destroy(struct ui_accordion_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_accordion_base_destroy)(b));
}
/** @brief Mock wrapper for ui_disclosure_base_create. */
static ui_error_t mock_disclosure_base_create(struct ui_disclosure_base **out) {
  if (g_md3_containment_mock_fail == 3)
    return UI_ERROR_UNKNOWN;
  return (ui_disclosure_base_create)(out);
}
/** @brief Mock wrapper for ui_disclosure_base_destroy. */
static ui_error_t mock_disclosure_base_destroy(struct ui_disclosure_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 4) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_disclosure_base_destroy)(b));
}
/** @brief Mock wrapper for ui_accordion_base_add_disclosure. */
static ui_error_t
mock_accordion_base_add_disclosure(struct ui_accordion_base *a,
                                   struct ui_disclosure_base *d) {
  if (g_md3_containment_mock_fail == 5)
    return UI_ERROR_UNKNOWN;
  return (ui_accordion_base_add_disclosure)(a, d);
}
/** @brief Mock wrapper for ui_disclosure_base_set_expanded. */
static ui_error_t
mock_disclosure_base_set_expanded(struct ui_disclosure_base *d, int e) {
  if (g_md3_containment_mock_fail == 6)
    return UI_ERROR_UNKNOWN;
  return (ui_disclosure_base_set_expanded)(d, e);
}
/** @cond */
#undef ui_accordion_base_create
#define ui_accordion_base_create mock_accordion_base_create
#undef ui_accordion_base_destroy
#define ui_accordion_base_destroy mock_accordion_base_destroy
#undef ui_disclosure_base_create
#define ui_disclosure_base_create mock_disclosure_base_create
#undef ui_disclosure_base_destroy
#define ui_disclosure_base_destroy mock_disclosure_base_destroy
#undef ui_accordion_base_add_disclosure
#define ui_accordion_base_add_disclosure mock_accordion_base_add_disclosure
#undef ui_disclosure_base_set_expanded
#define ui_disclosure_base_set_expanded mock_disclosure_base_set_expanded
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_accordion & md3_expansion_panel                                       */
/* ========================================================================= */

/** @brief md3_accordion_create function. */
ui_error_t md3_accordion_create(struct ui_engine *engine,
                                struct md3_accordion **out_accordion) {
  struct md3_accordion *acc;
  ui_error_t rc;

  if (!engine || !out_accordion) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  acc = (struct md3_accordion *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_accordion));
  if (!acc) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(acc, 0, sizeof(struct md3_accordion));

  rc = ui_accordion_base_create(&acc->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(acc);
    return rc;
  }

  acc->multi_expand = 0;
  acc->panel_count = 0;

  *out_accordion = acc;
  return UI_ERROR_NONE;
}

/** @brief md3_accordion_destroy function. */
ui_error_t md3_accordion_destroy(struct md3_accordion *accordion) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!accordion) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc =
      ui_error_coalesce_destroy(rc, ui_accordion_base_destroy(accordion->base));
  C_MULTIPLATFORM_FREE(accordion);
  return rc;
}

/** @brief md3_accordion_set_multi_expand function. */
ui_error_t md3_accordion_set_multi_expand(struct md3_accordion *accordion,
                                          int multi_expand) {
  if (!accordion) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  accordion->multi_expand = multi_expand ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief md3_expansion_panel_create function. */
ui_error_t md3_expansion_panel_create(struct ui_engine *engine,
                                      struct md3_expansion_panel **out_panel) {
  struct md3_expansion_panel *panel;
  ui_error_t rc;

  if (!engine || !out_panel) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  panel = (struct md3_expansion_panel *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_expansion_panel));
  if (!panel) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(panel, 0, sizeof(struct md3_expansion_panel));

  rc = ui_disclosure_base_create(&panel->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(panel);
    return rc;
  }

  panel->is_expanded = 0;
  panel->is_disabled = 0;
  panel->title[0] = '\0';
  panel->subtitle[0] = '\0';
  panel->elevation = 0.0f;

  *out_panel = panel;
  return UI_ERROR_NONE;
}

/** @brief md3_expansion_panel_destroy function. */
ui_error_t md3_expansion_panel_destroy(struct md3_expansion_panel *panel) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!panel) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(rc, ui_disclosure_base_destroy(panel->base));
  C_MULTIPLATFORM_FREE(panel);
  return rc;
}

/** @brief md3_accordion_add_panel function. */
ui_error_t md3_accordion_add_panel(struct md3_accordion *accordion,
                                   struct md3_expansion_panel *panel) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!accordion || !panel || !panel->base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (accordion->panel_count >=
      sizeof(accordion->panels) / sizeof(accordion->panels[0])) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = ui_accordion_base_add_disclosure(accordion->base, panel->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  accordion->panels[accordion->panel_count++] = panel;

  return UI_ERROR_NONE;
}

/** @brief md3_expansion_panel_set_expanded function. */
ui_error_t md3_expansion_panel_set_expanded(struct md3_expansion_panel *panel,
                                            int is_expanded) {
  int normalized = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!panel || !panel->base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  normalized = is_expanded ? 1 : 0;
  rc = ui_disclosure_base_set_expanded(panel->base, normalized);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  panel->is_expanded = normalized;
  panel->elevation = normalized ? 1.0f : 0.0f;

  return UI_ERROR_NONE;
}

/** @brief md3_expansion_panel_set_title function. */
ui_error_t md3_expansion_panel_set_title(struct md3_expansion_panel *panel,
                                         const char *title,
                                         const char *subtitle) {
  if (!panel || !title) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(panel->title, sizeof(panel->title), title, _TRUNCATE);
  if (subtitle) {
    strncpy_s(panel->subtitle, sizeof(panel->subtitle), subtitle, _TRUNCATE);
  } else {
    panel->subtitle[0] = '\0';
  }
#else
  strncpy(panel->title, title, sizeof(panel->title) - 1);
  panel->title[sizeof(panel->title) - 1] = '\0';
  if (subtitle) {
    strncpy(panel->subtitle, subtitle, sizeof(panel->subtitle) - 1);
    panel->subtitle[sizeof(panel->subtitle) - 1] = '\0';
  } else {
    panel->subtitle[0] = '\0';
  }
#endif

  return UI_ERROR_NONE;
}
