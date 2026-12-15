/**
 * @file test_ui_data_source.c
 * @brief Exhaustive greatest.h unit tests for ui_data_source backed by
 * cfc_data_source_t and cfc_room_paging_t (SQLite live paging, sorting, SQL
 * injection protection, filtering, and reactive signals).
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "c_orm_inline_macros.h"
#include "cfc/room_dao.h"
#include "cfc/room_db.h"
#include "../include/ui_data_source.h"
/* clang-format on */

extern int g_malloc_fail_countdown;

static int g_state_eq_fail_countdown = -1;

static ui_error_t state_ptr_eq_cb(union ui_signal_payload a,
                                  union ui_signal_payload b,
                                  ui_bool_t *out_equal) {
  union ui_signal_payload ua = a;
  union ui_signal_payload ub = b;
  a = ua;
  b = ub;
  if (g_state_eq_fail_countdown == 0) {
    return UI_ERROR_SYNC_FAILED;
  }
  if (g_state_eq_fail_countdown > 0) {
    g_state_eq_fail_countdown--;
  }
  *out_equal = UI_FALSE;
  return UI_ERROR_NONE;
}

struct ds_cb_probe {
  int fetch_calls;
  int sort_calls;
  int filter_calls;
  ui_uint32 last_offset;
  ui_uint32 last_limit;
  int fail_mode;
};

static ui_error_t probe_fetch_cb(struct ui_data_source *ds, ui_uint32 offset,
                                 ui_uint32 limit, void *user_data) {
  struct ds_cb_probe *p = (struct ds_cb_probe *)user_data;
  p->fetch_calls += 1;
  p->last_offset = offset;
  p->last_limit = limit;
  if (p->fail_mode) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  return ui_data_source_notify_loaded(ds, (void *)"page_rows", limit, 100);
}

static ui_error_t probe_sort_cb(struct ui_data_source *ds,
                                const struct ui_sort_descriptor *sorts,
                                ui_uint32 num_sorts, void *user_data) {
  struct ds_cb_probe *p = (struct ds_cb_probe *)user_data;
  struct ui_data_source *uds = ds;
  const struct ui_sort_descriptor *us = sorts;
  ui_uint32 un = num_sorts;
  ds = uds;
  sorts = us;
  num_sorts = un;
  p->sort_calls += 1;
  return p->fail_mode ? UI_ERROR_OUT_OF_MEMORY : UI_ERROR_NONE;
}

static ui_error_t probe_filter_cb(struct ui_data_source *ds,
                                  const struct ui_filter_descriptor *filters,
                                  ui_uint32 num_filters, void *user_data) {
  struct ds_cb_probe *p = (struct ds_cb_probe *)user_data;
  struct ui_data_source *uds = ds;
  const struct ui_filter_descriptor *uf = filters;
  ui_uint32 un = num_filters;
  ds = uds;
  filters = uf;
  num_filters = un;
  p->filter_calls += 1;
  return p->fail_mode ? UI_ERROR_OUT_OF_MEMORY : UI_ERROR_NONE;
}

typedef struct grid_item {
  int32_t id;
  char *name;
  int32_t score;
} grid_item_t;

static const c_orm_column_meta_t g_grid_cols[] = {
    C_ORM_DEFINE_COLUMN("id", C_ORM_TYPE_INT32, offsetof(grid_item_t, id), true,
                        false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("name", C_ORM_TYPE_STRING, offsetof(grid_item_t, name),
                        false, false, NULL, false, false),
    C_ORM_DEFINE_COLUMN("score", C_ORM_TYPE_INT32, offsetof(grid_item_t, score),
                        false, false, NULL, false, false)};

static const c_orm_table_meta_t g_grid_meta = C_ORM_DEFINE_MODEL(
    "grid_items", g_grid_cols, 3u, sizeof(grid_item_t),
    "SELECT id, name, score FROM grid_items ORDER BY id ASC",
    "SELECT id, name, score FROM grid_items WHERE id = ?",
    "INSERT INTO grid_items (id, name, score) VALUES (?, ?, ?)",
    "UPDATE grid_items SET id = ?, name = ?, score = ? WHERE id = ?",
    "DELETE FROM grid_items WHERE id = ?",
    "SELECT id, name, score FROM grid_items WHERE id = ?", false, 0u, 0u, NULL,
    0u);

TEST test_data_source_callbacks_and_reactive_signals(void) {
  struct ui_data_source *ds = NULL;
  struct ds_cb_probe probe;
  struct ui_sort_descriptor sorts[3];
  struct ui_filter_descriptor filter;
  struct ui_data_source_state st;
  const struct ui_data_source_state *sig_st = NULL;
  const cfc_room_array_t *room_items = NULL;
  cfc_data_source_t *cfc = NULL;
  ui_signal_t *state_sig = NULL;
  ui_signal_t *data_sig = NULL;
  union ui_signal_payload val;
  ui_error_t rc;
  int step;

  memset(&probe, 0, sizeof(probe));
  g_state_eq_fail_countdown = -1;
  val.ptr_val = NULL;
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_POINTER, state_ptr_eq_cb,
                             NULL, UI_SIGNAL_MODE_SINGLE_THREADED, &state_sig));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_signal_create(NULL, val, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                             UI_SIGNAL_MODE_SINGLE_THREADED, &data_sig));

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_create(&ds));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_get_cfc(ds, &cfc));
  ASSERT(cfc != NULL);

  /* Exhaustive invalid argument checks across all public accessors/mutators */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_set_fetch_page_callback(NULL, probe_fetch_cb, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_set_apply_sort_callback(NULL, probe_sort_cb, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_set_apply_filter_callback(
                                           NULL, probe_filter_cb, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_fetch_page(NULL, 0, 10));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_apply_sort(NULL, NULL, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_apply_sort(ds, NULL, 1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_apply_filter(NULL, NULL, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_apply_filter(ds, NULL, 1));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_notify_loaded(NULL, NULL, 0, 0));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_notify_error(NULL, UI_ERROR_IO_FAILED));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_notify_error(ds, UI_ERROR_NONE));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_get_state(NULL, &st));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_get_state(ds, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_bind_state(NULL, state_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_bind_state(ds, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_bind_data(NULL, data_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_bind_data(ds, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_room_get_current_items(NULL, &room_items));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_room_get_current_items(ds, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_room_reload(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_get_cfc(NULL, &cfc));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_get_cfc(ds, NULL));

  /* Non-Room data source rejects Room helpers cleanly */
  ASSERT_EQ(UI_ERROR_UNSUPPORTED,
            ui_data_source_room_get_current_items(ds, &room_items));
  ASSERT_EQ(UI_ERROR_UNSUPPORTED, ui_data_source_room_reload(ds));

  /* Unregistered callbacks return UI_ERROR_UNSUPPORTED */
  ASSERT_EQ(UI_ERROR_UNSUPPORTED, ui_data_source_fetch_page(ds, 0, 10));
  ASSERT_EQ(UI_ERROR_UNSUPPORTED, ui_data_source_apply_sort(ds, NULL, 0));
  ASSERT_EQ(UI_ERROR_UNSUPPORTED, ui_data_source_apply_filter(ds, NULL, 0));

  /* Failing ui_signal_set during bind_state does not commit bound_state_signal
   */
  g_state_eq_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_SYNC_FAILED, ui_data_source_bind_state(ds, state_sig));
  g_state_eq_fail_countdown = -1;
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_notify_loaded(ds, NULL, 0, 0));

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_bind_state(ds, state_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_bind_data(ds, data_sig));

  ASSERT_EQ(UI_ERROR_NONE,
            ui_data_source_set_fetch_page_callback(ds, probe_fetch_cb, &probe));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_data_source_set_apply_sort_callback(ds, probe_sort_cb, &probe));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_set_apply_filter_callback(
                               ds, probe_filter_cb, &probe));

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_fetch_page(ds, 20, 10));
  ASSERT_EQ(1, probe.fetch_calls);
  ASSERT_EQ(20u, probe.last_offset);
  ASSERT_EQ(10u, probe.last_limit);

  /* Verify data_sig and state_sig updated reactively! */
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(data_sig, &val));
  ASSERT_STR_EQ("page_rows", (const char *)val.ptr_val);

  ASSERT_EQ(UI_ERROR_NONE, ui_signal_get(state_sig, &val));
  sig_st = (const struct ui_data_source_state *)val.ptr_val;
  ASSERT(sig_st != NULL);
  ASSERT_EQ(100u, sig_st->total_items);
  ASSERT_EQ(10u, sig_st->loaded_items);
  ASSERT_EQ(UI_FALSE, sig_st->is_loading);
  ASSERT_EQ(UI_ERROR_NONE, sig_st->last_error);

  /* notify_error updates state_sig */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_data_source_notify_error(ds, UI_ERROR_NETWORK_FAILED));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_get_state(ds, &st));
  ASSERT_EQ(UI_ERROR_NETWORK_FAILED, st.last_error);

  /* Sorts & filters (including UI_SORT_NONE and 0-count clearing) */
  sorts[0].column_id = "score";
  sorts[0].direction = UI_SORT_DESCENDING;
  sorts[1].column_id = "name";
  sorts[1].direction = UI_SORT_ASCENDING;
  sorts[2].column_id = "id";
  sorts[2].direction = UI_SORT_NONE;
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_apply_sort(ds, sorts, 3));
  ASSERT_EQ(1, probe.sort_calls);
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_apply_sort(ds, NULL, 0));
  ASSERT_EQ(2, probe.sort_calls);

  filter.column_id = "name";
  filter.query = "alpha";
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_apply_filter(ds, &filter, 1));
  ASSERT_EQ(1, probe.filter_calls);
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_apply_filter(ds, NULL, 0));
  ASSERT_EQ(2, probe.filter_calls);

  /* OOM sweeps across apply_sort and apply_filter */
  for (step = 0; step <= 6; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_data_source_apply_sort(ds, sorts, 3);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }
  for (step = 0; step <= 6; ++step) {
    g_malloc_fail_countdown = step;
    rc = ui_data_source_apply_filter(ds, &filter, 1);
    g_malloc_fail_countdown = -1;
    ASSERT(rc == UI_ERROR_NONE || rc == UI_ERROR_OUT_OF_MEMORY);
  }

  /* Callback failure percolation */
  probe.fail_mode = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_data_source_fetch_page(ds, 0, 5));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_data_source_apply_sort(ds, sorts, 1));
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
            ui_data_source_apply_filter(ds, &filter, 1));

  /* Bound state signal propagation failure (notify_loaded, notify_error, and
   * double error recording after fetch callback failure) */
  g_state_eq_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_SYNC_FAILED, ui_data_source_notify_loaded(ds, NULL, 0, 0));
  ASSERT_EQ(UI_ERROR_SYNC_FAILED,
            ui_data_source_notify_error(ds, UI_ERROR_IO_FAILED));
  g_state_eq_fail_countdown = 1;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_data_source_fetch_page(ds, 0, 5));
  g_state_eq_fail_countdown = -1;
  probe.fail_mode = 0;

  /* Clearing callbacks with NULL */
  ASSERT_EQ(UI_ERROR_NONE,
            ui_data_source_set_fetch_page_callback(ds, NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_data_source_set_apply_sort_callback(ds, NULL, NULL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_data_source_set_apply_filter_callback(ds, NULL, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_destroy(ds));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(state_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_destroy(data_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

TEST test_data_source_room_paging_live_reload_and_oom(void) {
  cfc_room_db_t *db = NULL;
  cfc_room_dao_t *dao = NULL;
  struct ui_data_source *ds = NULL;
  const cfc_room_array_t *items = NULL;
  const grid_item_t *rows = NULL;
  struct ui_sort_descriptor sort;
  struct ui_filter_descriptor filter;
  struct ui_data_source_state st;
  grid_item_t item;
  ui_error_t rc;
  int step;

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(CFC_OK, cfc_room_db_open_sqlite(":memory:", &db));
  ASSERT_EQ(CFC_OK,
            cfc_room_db_execute(
                db, "CREATE TABLE grid_items (id INTEGER PRIMARY KEY, name "
                    "TEXT NOT NULL, score INTEGER NOT NULL);"));
  ASSERT_EQ(CFC_OK, cfc_room_dao_create(db, &g_grid_meta, &dao));

  item.id = 1;
  item.name = (char *)"Alpha";
  item.score = 10;
  ASSERT_EQ(CFC_OK, cfc_room_dao_insert(dao, &item));
  item.id = 2;
  item.name = (char *)"Beta";
  item.score = 30;
  ASSERT_EQ(CFC_OK, cfc_room_dao_insert(dao, &item));
  item.id = 3;
  item.name = (char *)"Alpine";
  item.score = 20;
  ASSERT_EQ(CFC_OK, cfc_room_dao_insert(dao, &item));

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_create_from_room_dao(dao, 2, &ds));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_get_state(ds, &st));
  ASSERT_EQ(3u, st.total_items);
  ASSERT_EQ(2u, st.loaded_items);

  /* Sort DESC by score -> Beta (30), Alpine (20) */
  sort.column_id = "score";
  sort.direction = UI_SORT_DESCENDING;
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_apply_sort(ds, &sort, 1));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_room_get_current_items(ds, &items));
  ASSERT_EQ(2u, items->length);
  rows = (const grid_item_t *)items->data;
  ASSERT_EQ(30, rows[0].score);
  ASSERT_EQ(20, rows[1].score);

  /* SQL-injection column name rejected! */
  sort.column_id = "score; DROP TABLE grid_items;--";
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_apply_sort(ds, &sort, 1));

  /* Filter name CONTAINS "Alp" -> Alpine (20), Alpha (10) */
  filter.column_id = "name";
  filter.query = "Alp";
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_apply_filter(ds, &filter, 1));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_get_state(ds, &st));
  ASSERT_EQ(2u, st.total_items);

  /* Live reload when a new matching row is inserted into dao! */
  item.id = 4;
  item.name = (char *)"Alps";
  item.score = 99;
  ASSERT_EQ(CFC_OK, cfc_room_dao_insert(dao, &item));
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_get_state(ds, &st));
  ASSERT_EQ(3u, st.total_items);
  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_room_get_current_items(ds, &items));
  rows = (const grid_item_t *)items->data;
  ASSERT_EQ(99, rows[0].score);

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_room_reload(ds));

  /* Invalid arguments and OOM sweep on ui_data_source_create_from_room_dao */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_create_from_room_dao(dao, 0, &ds));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_create_from_room_dao(dao, 2, NULL));
  for (step = 0; step <= 25; ++step) {
    struct ui_data_source *oom_ds = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_data_source_create_from_room_dao(dao, 2, &oom_ds);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_data_source_destroy(oom_ds));
      break;
    }
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }

  /* DB failure propagation on room_reload and create_from_room_dao when table
   * is dropped */
  ASSERT_EQ(CFC_OK, cfc_room_db_execute(db, "DROP TABLE grid_items;"));
  ASSERT_EQ(UI_ERROR_DB_FAILED, ui_data_source_room_reload(ds));
  {
    struct ui_data_source *bad_ds = NULL;
    ASSERT_EQ(UI_ERROR_DB_FAILED,
              ui_data_source_create_from_room_dao(dao, 2, &bad_ds));
  }

  ASSERT_EQ(UI_ERROR_NONE, ui_data_source_destroy(ds));
  ASSERT_EQ(CFC_OK, cfc_room_dao_destroy(&dao));
  ASSERT_EQ(CFC_OK, cfc_room_db_close(&db));
  ASSERT_EQ(CFC_OK, cfc_signal_graph_shutdown_default());

  /* Null checks & OOM sweep */
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_create(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_data_source_create_from_room_dao(NULL, 10, &ds));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_data_source_destroy(NULL));

  for (step = 0; step <= 6; ++step) {
    ds = NULL;
    g_malloc_fail_countdown = step;
    rc = ui_data_source_create(&ds);
    g_malloc_fail_countdown = -1;
    if (rc == UI_ERROR_NONE) {
      ASSERT_EQ(UI_ERROR_NONE, ui_data_source_destroy(ds));
    } else {
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
    }
  }
  ASSERT_EQ(UI_ERROR_NONE, ui_signal_shutdown_default_graph());
  PASS();
}

SUITE(ui_data_source_suite) {
  RUN_TEST(test_data_source_callbacks_and_reactive_signals);
  RUN_TEST(test_data_source_room_paging_live_reload_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_data_source_suite);
  GREATEST_MAIN_END();
}
