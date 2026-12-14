/**
 * @file ui_data_source.h
 * @brief Paginated, sorted, and filtered reactive abstract DataSource and Room
 * DAO paging bridge backed by c-frontend-core (cfc/data_source.h and
 * cfc/room_paging.h).
 */

#ifndef UI_DATA_SOURCE_H
#define UI_DATA_SOURCE_H

/* clang-format off */
#include "cfc/data_source.h"
#include "cfc/room_paging.h"
#include "ui_error.h"
#include "ui_signal.h"
#include "ui_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Forward declaration for a data source instance.
 */
struct ui_data_source;

/**
 * @brief Sort direction for data source columns.
 */
enum ui_sort_direction {
  UI_SORT_ASCENDING = 0,  /**< Ascending sort direction. */
  UI_SORT_DESCENDING = 1, /**< Descending sort direction. */
  UI_SORT_NONE = 2        /**< No sort direction. */
};

/**
 * @brief Represents a sort descriptor.
 */
struct ui_sort_descriptor {
  const char *column_id;            /**< The ID of the column to sort by. */
  enum ui_sort_direction direction; /**< The sort direction. */
};

/**
 * @brief Represents a filter descriptor (`CONTAINS` match by default).
 */
struct ui_filter_descriptor {
  const char *column_id; /**< The ID of the column to filter. */
  const char *query;     /**< The filter query string. */
};

/**
 * @brief State structure for the data source.
 */
struct ui_data_source_state {
  ui_uint32 total_items;  /**< Total number of items available. */
  ui_uint32 loaded_items; /**< Number of items currently loaded. */
  ui_bool_t is_loading;   /**< 1 if a fetch is in progress, 0 otherwise. */
  ui_error_t last_error;  /**< The last error encountered, if any. */
};

/**
 * @brief Callback for fetching a page of data.
 *
 * @param ds The data source.
 * @param offset The starting offset index.
 * @param limit The maximum number of items to fetch.
 * @param user_data Opaque user data.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_data_source_fetch_page_fn)(struct ui_data_source *ds,
                                                   ui_uint32 offset,
                                                   ui_uint32 limit,
                                                   void *user_data);

/**
 * @brief Callback for applying sorts.
 *
 * @param ds The data source.
 * @param sorts An array of sort descriptors.
 * @param num_sorts The number of sort descriptors in the array.
 * @param user_data Opaque user data.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_data_source_apply_sort_fn)(
    struct ui_data_source *ds, const struct ui_sort_descriptor *sorts,
    ui_uint32 num_sorts, void *user_data);

/**
 * @brief Callback for applying filters.
 *
 * @param ds The data source.
 * @param filters An array of filter descriptors.
 * @param num_filters Number of filter descriptors in the array.
 * @param user_data Opaque user data.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
typedef ui_error_t (*ui_data_source_apply_filter_fn)(
    struct ui_data_source *ds, const struct ui_filter_descriptor *filters,
    ui_uint32 num_filters, void *user_data);

/**
 * @brief Creates a new abstract data source backed by `cfc_data_source_t`.
 *
 * @param out_ds Pointer to store the created data source.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_data_source_create(struct ui_data_source **out_ds);

/**
 * @brief Creates a live Room DAO-backed data source via `cfc_room_paging_t`,
 * enabling virtualized grids, tables, and sort headers to page, sort (with
 * SQL-injection-safe column validation), filter, and live-reload directly
 * against `c-orm` / SQLite tables.
 *
 * @param dao Non-NULL open Room DAO handle.
 * @param page_size Default page size (must be >= 1).
 * @param out_ds Non-NULL output pointer receiving created data source.
 * @return `UI_ERROR_NONE` on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_create_from_room_dao(
    cfc_room_dao_t *dao, ui_uint32 page_size, struct ui_data_source **out_ds);

/**
 * @brief Destroys the data source (and any owned `cfc_room_paging_t`).
 *
 * @param ds Pointer to the data source to destroy.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT` if NULL.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_data_source_destroy(struct ui_data_source *ds);

/**
 * @brief Sets the callback for fetching a page.
 *
 * @param ds Pointer to the data source.
 * @param fetch_page The callback function.
 * @param user_data Opaque user data for the callback.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_set_fetch_page_callback(
    struct ui_data_source *ds, ui_data_source_fetch_page_fn fetch_page,
    void *user_data);

/**
 * @brief Sets the callback for sorting.
 *
 * @param ds Pointer to the data source.
 * @param apply_sort The callback function.
 * @param user_data Opaque user data for the callback.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_set_apply_sort_callback(
    struct ui_data_source *ds, ui_data_source_apply_sort_fn apply_sort,
    void *user_data);

/**
 * @brief Sets the callback for filtering.
 *
 * @param ds Pointer to the data source.
 * @param apply_filter The callback function.
 * @param user_data Opaque user data for the callback.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_data_source_set_apply_filter_callback(
    struct ui_data_source *ds, ui_data_source_apply_filter_fn apply_filter,
    void *user_data);

/**
 * @brief Fetches a page of data `[offset, offset + limit)` via the registered
 * callback or Room DAO paging bridge.
 *
 * @param ds Pointer to the data source.
 * @param offset The starting offset index.
 * @param limit The maximum number of items to fetch.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_fetch_page(
    struct ui_data_source *ds, ui_uint32 offset, ui_uint32 limit);

/**
 * @brief Applies sorts to the data source (validating column names against
 * `c_orm_table_meta_t` when Room-backed).
 *
 * @param ds Pointer to the data source.
 * @param sorts Array of sort descriptors.
 * @param num_sorts Number of sort descriptors in the array.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_apply_sort(
    struct ui_data_source *ds, const struct ui_sort_descriptor *sorts,
    ui_uint32 num_sorts);

/**
 * @brief Applies filters to the data source (validating column names against
 * `c_orm_table_meta_t` when Room-backed).
 *
 * @param ds Pointer to the data source.
 * @param filters Array of filter descriptors.
 * @param num_filters Number of filter descriptors in the array.
 * @return `UI_ERROR_NONE` on success, or an appropriate error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_apply_filter(
    struct ui_data_source *ds, const struct ui_filter_descriptor *filters,
    ui_uint32 num_filters);

/**
 * @brief Completes a page load, updating `loaded_items` / `total_items`,
 * clearing `is_loading`, and emitting `page_data` and `ui_data_source_state` to
 * bound signals.
 *
 * @param ds Non-NULL data source.
 * @param page_data Loaded page payload pointer (may be NULL for empty pages).
 * @param loaded_items Number of items in `page_data`.
 * @param total_items Total matching items across all pages.
 * @return `UI_ERROR_NONE` on success, or percolated signal error.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_data_source_notify_loaded(struct ui_data_source *ds, void *page_data,
                             ui_uint32 loaded_items, ui_uint32 total_items);

/**
 * @brief Reports an asynchronous page-load failure, clearing `is_loading`,
 * recording `fetch_error`, and emitting `ui_data_source_state`.
 *
 * @param ds Non-NULL data source.
 * @param fetch_error Non-zero UI error encountered during fetch.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_data_source_notify_error(struct ui_data_source *ds, ui_error_t fetch_error);

/**
 * @brief Copies a snapshot of the data source's pagination/loading state into
 * `*out_state`.
 *
 * @param ds Non-NULL data source.
 * @param out_state Non-NULL output receiving state snapshot.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_get_state(
    const struct ui_data_source *ds, struct ui_data_source_state *out_state);

/**
 * @brief Binds the data source state to a `UI_SIGNAL_TYPE_POINTER` signal
 * emitting `const struct ui_data_source_state *`.
 *
 * @param ds Pointer to the data source.
 * @param state_signal Non-NULL signal to bind to.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_bind_state(
    struct ui_data_source *ds, struct ui_signal *state_signal);

/**
 * @brief Binds the data change notification to a `UI_SIGNAL_TYPE_POINTER`
 * signal emitting `void *page_data` (or `const cfc_room_array_t *` for Room
 * paging sources).
 *
 * @param ds Pointer to the data source.
 * @param data_signal Non-NULL signal to bind to.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_bind_data(
    struct ui_data_source *ds, struct ui_signal *data_signal);

/**
 * @brief Retrieves the currently loaded `cfc_room_array_t` page snapshot from a
 * Room-backed data source.
 *
 * @param ds Non-NULL Room-backed data source.
 * @param out_items Non-NULL output receiving borrowed `const cfc_room_array_t
 * *`.
 * @return `UI_ERROR_NONE` on success, `UI_ERROR_UNSUPPORTED` if not
 * Room-backed, or `UI_ERROR_INVALID_ARGUMENT`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_room_get_current_items(
    const struct ui_data_source *ds, const cfc_room_array_t **out_items);

/**
 * @brief Re-executes the active Room DAO page and `COUNT(*)` query immediately.
 *
 * @param ds Non-NULL Room-backed data source.
 * @return `UI_ERROR_NONE` on success, `UI_ERROR_UNSUPPORTED` if not
 * Room-backed, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
ui_data_source_room_reload(struct ui_data_source *ds);

/**
 * @brief Retrieves the underlying `cfc_data_source_t *` handle.
 *
 * @param ds Non-NULL data source.
 * @param out_cfc_ds Non-NULL output pointer receiving borrowed handle.
 * @return `UI_ERROR_NONE` on success, or `UI_ERROR_INVALID_ARGUMENT`.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t ui_data_source_get_cfc(
    const struct ui_data_source *ds, cfc_data_source_t **out_cfc_ds);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_DATA_SOURCE_H */
