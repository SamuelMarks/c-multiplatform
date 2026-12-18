/**
 * @file md3_tree_grid.c
 * @brief Implementation of Material 3 Hierarchical Tree Grid component.
 */

/* clang-format off */
#include "material3/md3_tree_grid.h"
#include "material3/md3_data_hierarchy_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @cond */
#undef ui_datagrid_base_create
#define ui_datagrid_base_create md3_mock_datagrid_base_create
#undef ui_datagrid_base_destroy
#define ui_datagrid_base_destroy md3_mock_datagrid_base_destroy
/** @endcond */
#endif

ui_error_t md3_tree_grid_create(struct ui_engine *engine,
                                const struct ui_tree_model *model,
                                struct md3_tree_grid **out_tree_grid) {
  struct md3_tree_grid *tg;
  ui_error_t rc;

  if (engine == NULL || out_tree_grid == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tg = (struct md3_tree_grid *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_tree_grid));
  if (tg == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(tg, 0, sizeof(struct md3_tree_grid));

  rc = ui_datagrid_base_create(&tg->datagrid);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(tg);
    return rc;
  }

  tg->model = model;
  tg->column_count = 1;
  tg->indent_px = 24.0f;
  tg->sticky_headers = 1;
  tg->zebra_shading = 0;
  tg->is_expressive = 0;
  tg->expanded_count = 0;
  tg->selected_count = 0;

  *out_tree_grid = tg;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_destroy(struct md3_tree_grid *tg) {
  ui_error_t rc = UI_ERROR_NONE;

  if (tg == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (tg->datagrid != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_datagrid_base_destroy(tg->datagrid));
    tg->datagrid = NULL;
  }

  C_MULTIPLATFORM_FREE(tg);
  return rc;
}

ui_error_t md3_tree_grid_set_column_count(struct md3_tree_grid *tg,
                                          size_t count) {
  if (tg == NULL || count == 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tg->column_count = count;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_set_node_expanded(struct md3_tree_grid *tg,
                                           void *node_id, int expanded) {
  size_t i;
  int found = 0;
  size_t found_idx = 0;

  if (tg == NULL || node_id == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < tg->expanded_count; ++i) {
    if (tg->expanded_nodes[i] == node_id) {
      found = 1;
      found_idx = i;
      break;
    }
  }

  if (expanded && !found) {
    if (tg->expanded_count < 128) {
      tg->expanded_nodes[tg->expanded_count++] = node_id;
    }
  } else if (!expanded && found) {
    for (i = found_idx; i + 1 < tg->expanded_count; ++i) {
      tg->expanded_nodes[i] = tg->expanded_nodes[i + 1];
    }
    tg->expanded_count--;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_is_node_expanded(const struct md3_tree_grid *tg,
                                          void *node_id, int *out_expanded) {
  size_t i;

  if (tg == NULL || node_id == NULL || out_expanded == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_expanded = 0;
  for (i = 0; i < tg->expanded_count; ++i) {
    if (tg->expanded_nodes[i] == node_id) {
      *out_expanded = 1;
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_select_row(struct md3_tree_grid *tg, void *node_id,
                                    int selected) {
  size_t i;
  int found = 0;
  size_t found_idx = 0;

  if (tg == NULL || node_id == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < tg->selected_count; ++i) {
    if (tg->selected_rows[i] == node_id) {
      found = 1;
      found_idx = i;
      break;
    }
  }

  if (selected && !found) {
    if (tg->selected_count < 128) {
      tg->selected_rows[tg->selected_count++] = node_id;
    }
  } else if (!selected && found) {
    for (i = found_idx; i + 1 < tg->selected_count; ++i) {
      tg->selected_rows[i] = tg->selected_rows[i + 1];
    }
    tg->selected_count--;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_is_row_selected(const struct md3_tree_grid *tg,
                                         void *node_id, int *out_selected) {
  size_t i;

  if (tg == NULL || node_id == NULL || out_selected == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_selected = 0;
  for (i = 0; i < tg->selected_count; ++i) {
    if (tg->selected_rows[i] == node_id) {
      *out_selected = 1;
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_set_indent(struct md3_tree_grid *tg, float indent_px) {
  if (tg == NULL || indent_px < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tg->indent_px = indent_px;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_set_sticky_headers(struct md3_tree_grid *tg,
                                            int sticky) {
  if (tg == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tg->sticky_headers = sticky ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_set_zebra_shading(struct md3_tree_grid *tg,
                                           int enabled) {
  if (tg == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tg->zebra_shading = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_tree_grid_set_expressive(struct md3_tree_grid *tg, int enabled) {
  if (tg == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  tg->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
