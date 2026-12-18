/**
 * @file md3_table.c
 * @brief Implementation of Material 3 Data Table component.
 */

/* clang-format off */
#include "material3/md3_table.h"
#include "material3/md3_data_hierarchy_internal.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Global flag to simulate failures in mocked dependencies. */
int g_md3_data_hierarchy_mock_fail = 0;

/**
 * @brief Mock for ui_table_base_create.
 * @param out Output table.
 * @param m Table model.
 * @return ui_error_t result code.
 */
static ui_error_t mock_table_base_create(struct ui_table_base **out,
                                         const struct ui_table_model *m) {
  if (g_md3_data_hierarchy_mock_fail == 1) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_table_base_create(out, m);
}

/**
 * @brief Mock for ui_table_base_destroy.
 * @param b Table pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_table_base_destroy(struct ui_table_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_data_hierarchy_mock_fail == 2) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_table_base_destroy)(b));
}

ui_error_t md3_mock_datagrid_base_create(struct ui_datagrid_base **out) {
  if (g_md3_data_hierarchy_mock_fail == 3) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_datagrid_base_create(out);
}

ui_error_t md3_mock_datagrid_base_destroy(struct ui_datagrid_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_data_hierarchy_mock_fail == 4) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_datagrid_base_destroy)(b));
}

/**
 * @brief Mock for ui_datagrid_base_resize_column.
 * @param b Datagrid pointer.
 * @param c Column index.
 * @param w Width.
 * @return ui_error_t result code.
 */
static ui_error_t mock_datagrid_base_resize_column(struct ui_datagrid_base *b,
                                                   int c, float w) {
  if (g_md3_data_hierarchy_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_datagrid_base_resize_column(b, c, w);
}

/** @cond */
#undef ui_table_base_create
#define ui_table_base_create mock_table_base_create
#undef ui_table_base_destroy
#define ui_table_base_destroy mock_table_base_destroy
#undef ui_datagrid_base_create
#define ui_datagrid_base_create md3_mock_datagrid_base_create
#undef ui_datagrid_base_destroy
#define ui_datagrid_base_destroy md3_mock_datagrid_base_destroy
#undef ui_datagrid_base_resize_column
#define ui_datagrid_base_resize_column mock_datagrid_base_resize_column
/** @endcond */

/** @brief Global default table model instance for mock tests. */
struct ui_table_model g_default_table_model;
/** @cond */
#define s_default_table_model g_default_table_model
/** @endcond */
#else
/** @brief Default zero-row table model before user model assignment. */
static struct ui_table_model s_default_table_model;
#endif

/**
 * @brief Returns default row count (0) when no model is bound.
 * @param user_data Optional user context.
 * @return Always 0.
 */
static size_t get_md3_default_row_count(void *user_data) {
  if (user_data != NULL) {
    return 0;
  }
  return 0;
}

/**
 * @brief Returns default column count (0) when no model is bound.
 * @param user_data Optional user context.
 * @return Always 0.
 */
static size_t get_md3_default_col_count(void *user_data) {
  if (user_data != NULL) {
    return 0;
  }
  return 0;
}

/**
 * @brief Default no-op cell renderer callback.
 * @param row Zero-based row index.
 * @param col Zero-based column index.
 * @param cell_node Target cell DOM node.
 * @param user_data Optional user context.
 * @return UI_ERROR_NONE.
 */
static ui_error_t md3_default_render_cell(size_t row, size_t col,
                                          struct ui_dom_node *cell_node,
                                          void *user_data) {
  if (row > 0 || col > 0 || cell_node != NULL || user_data != NULL) {
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Default no-op header renderer callback.
 * @param col Zero-based column index.
 * @param header_node Target header DOM node.
 * @param user_data Optional user context.
 * @return UI_ERROR_NONE.
 */
static ui_error_t md3_default_render_header(size_t col,
                                            struct ui_dom_node *header_node,
                                            void *user_data) {
  if (col > 0 || header_node != NULL || user_data != NULL) {
    return UI_ERROR_NONE;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_create(struct ui_engine *engine,
                            struct md3_table **out_table) {
  struct md3_table *tbl = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (engine == NULL || out_table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  tbl = (struct md3_table *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_table));
  if (tbl == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(tbl, 0, sizeof(struct md3_table));

  s_default_table_model.get_row_count = get_md3_default_row_count;
  s_default_table_model.get_column_count = get_md3_default_col_count;
  s_default_table_model.render_cell = md3_default_render_cell;
  s_default_table_model.render_header = md3_default_render_header;
  s_default_table_model.user_data = NULL;

  rc = ui_table_base_create(&tbl->table_base, &s_default_table_model);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_datagrid_base_create(&tbl->datagrid_base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  tbl->density = MD3_TABLE_DENSITY_NORMAL;
  tbl->sticky_header = 1;
  tbl->sticky_first_column = 0;
  tbl->sticky_last_column = 0;
  tbl->is_selectable = 0;
  tbl->glassmorphism_enabled = 0;
  tbl->virtual_scroll_enabled = 0;
  tbl->virtual_viewport_height = 400;
  tbl->horizontal_scroll_enabled = 1;
  tbl->hovered_row = 0;
  tbl->has_hovered_row = 0;
  tbl->selected_count = 0;
  tbl->expanded_count = 0;
  tbl->total_rows = 0;

  *out_table = tbl;
  tbl = NULL;

cleanup:
  if (tbl != NULL) {
    md3_table_destroy(tbl);
  }
  return rc;
}

ui_error_t md3_table_destroy(struct md3_table *table) {
  ui_error_t rc = UI_ERROR_NONE;

  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (table->table_base != NULL) {
    rc =
        ui_error_coalesce_destroy(rc, ui_table_base_destroy(table->table_base));
    table->table_base = NULL;
  }

  if (table->datagrid_base != NULL) {
    rc = ui_error_coalesce_destroy(
        rc, ui_datagrid_base_destroy(table->datagrid_base));
    table->datagrid_base = NULL;
  }

  C_MULTIPLATFORM_FREE(table);
  return rc;
}

ui_error_t md3_table_set_density(struct md3_table *table,
                                 enum md3_table_density density) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->density = density;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_get_row_height(const struct md3_table *table,
                                    float *out_height_dp) {
  if (table == NULL || out_height_dp == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (table->density == MD3_TABLE_DENSITY_DENSE) {
    *out_height_dp = 40.0f;
  } else if (table->density == MD3_TABLE_DENSITY_RELAXED) {
    *out_height_dp = 64.0f;
  } else {
    *out_height_dp = 52.0f;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_model(struct md3_table *table,
                               const struct ui_table_model *model) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (model != NULL && model->get_row_count != NULL) {
    table->total_rows = model->get_row_count(model->user_data);
  } else {
    table->total_rows = 0;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_sticky_header(struct md3_table *table, int sticky) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->sticky_header = sticky ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_sticky_first_column(struct md3_table *table,
                                             int sticky) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->sticky_first_column = sticky ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_sticky_last_column(struct md3_table *table,
                                            int sticky) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->sticky_last_column = sticky ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_selectable(struct md3_table *table, int selectable) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->is_selectable = selectable ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_select_row(struct md3_table *table, size_t row_index,
                                int selected) {
  size_t i;
  int found = 0;
  size_t found_idx = 0;

  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < table->selected_count; ++i) {
    if (table->selected_rows[i] == row_index) {
      found = 1;
      found_idx = i;
      break;
    }
  }

  if (selected && !found) {
    if (table->selected_count < 64) {
      table->selected_rows[table->selected_count++] = row_index;
    }
  } else if (!selected && found) {
    for (i = found_idx; i + 1 < table->selected_count; ++i) {
      table->selected_rows[i] = table->selected_rows[i + 1];
    }
    table->selected_count--;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_is_row_selected(const struct md3_table *table,
                                     size_t row_index, int *out_selected) {
  size_t i;

  if (table == NULL || out_selected == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_selected = 0;
  for (i = 0; i < table->selected_count; ++i) {
    if (table->selected_rows[i] == row_index) {
      *out_selected = 1;
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_select_all(struct md3_table *table, int selected) {
  size_t i;
  size_t limit;

  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!selected) {
    table->selected_count = 0;
    return UI_ERROR_NONE;
  }

  limit = table->total_rows < 64 ? table->total_rows : 64;
  table->selected_count = limit;
  for (i = 0; i < limit; ++i) {
    table->selected_rows[i] = i;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_get_selection_state(const struct md3_table *table,
                                         int *out_all_selected,
                                         int *out_indeterminate) {
  if (table == NULL || out_all_selected == NULL || out_indeterminate == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (table->total_rows == 0 || table->selected_count == 0) {
    *out_all_selected = 0;
    *out_indeterminate = 0;
  } else if (table->selected_count >= table->total_rows) {
    *out_all_selected = 1;
    *out_indeterminate = 0;
  } else {
    *out_all_selected = 0;
    *out_indeterminate = 1;
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_hovered_row(struct md3_table *table,
                                     size_t row_index) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->hovered_row = row_index;
  table->has_hovered_row = 1;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_virtual_scroll(struct md3_table *table, int enabled,
                                        size_t viewport_height) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->virtual_scroll_enabled = enabled ? 1 : 0;
  table->virtual_viewport_height = viewport_height;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_horizontal_scroll(struct md3_table *table,
                                           int enabled) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->horizontal_scroll_enabled = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_set_glassmorphism(struct md3_table *table, int enabled) {
  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  table->glassmorphism_enabled = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}

ui_error_t md3_table_toggle_row_expansion(struct md3_table *table,
                                          size_t row_index) {
  size_t i;
  int found = 0;
  size_t found_idx = 0;

  if (table == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  for (i = 0; i < table->expanded_count; ++i) {
    if (table->expanded_rows[i] == row_index) {
      found = 1;
      found_idx = i;
      break;
    }
  }

  if (found) {
    for (i = found_idx; i + 1 < table->expanded_count; ++i) {
      table->expanded_rows[i] = table->expanded_rows[i + 1];
    }
    table->expanded_count--;
  } else {
    if (table->expanded_count < 64) {
      table->expanded_rows[table->expanded_count++] = row_index;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_is_row_expanded(const struct md3_table *table,
                                     size_t row_index, int *out_expanded) {
  size_t i;

  if (table == NULL || out_expanded == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_expanded = 0;
  for (i = 0; i < table->expanded_count; ++i) {
    if (table->expanded_rows[i] == row_index) {
      *out_expanded = 1;
      break;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t md3_table_resize_column(struct md3_table *table, size_t col_index,
                                   float new_width) {
  if (table == NULL || table->datagrid_base == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_datagrid_base_resize_column(table->datagrid_base, (int)col_index,
                                        new_width);
}
