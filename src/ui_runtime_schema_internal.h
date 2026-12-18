/**
 * @file ui_runtime_schema_internal.h
 * @brief Internal JSON DOM lookup and error-mapping helpers shared between
 * runtime schema validation and AST parsing.
 */

#ifndef UI_RUNTIME_SCHEMA_INTERNAL_H
#define UI_RUNTIME_SCHEMA_INTERNAL_H

/* clang-format off */
#include "ui_runtime_schema.h"
#include "c_cdd/json_dom.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Maps a cdd-c JSON DOM error code to a UI schema parse error code.
 *
 * @param jrc cdd-c error code.
 * @return UI_ERROR_NONE on CDD_C_SUCCESS, otherwise UI_ERROR_PARSE_FAILED.
 */
ui_error_t ui_schema_map_cdd_parse_destroy(cdd_c_error_t jrc);

/**
 * @brief Frees a JSON_Value tree while preserving an existing ui_error_t.
 *
 * @param val The root JSON_Value to free.
 * @param prev_err The error code to return.
 * @return Coalesced error code preserving prev_err.
 */
ui_error_t ui_schema_json_val_destroy(JSON_Value *val, ui_error_t prev_err);

/**
 * @brief Looks up a direct child value by key in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching child JSON_Value pointer, or NULL if absent.
 */
const JSON_Value *find_ui_schema_dom_obj_val(const JSON_Object *obj,
                                             const char *key);

/**
 * @brief Looks up an optional string field in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching string pointer, or NULL if absent or non-string.
 */
const char *find_ui_schema_dom_obj_str(const JSON_Object *obj, const char *key);

/**
 * @brief Looks up an optional child JSON_Object field in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching child JSON_Object pointer, or NULL if absent or non-object.
 */
const JSON_Object *find_ui_schema_dom_obj_obj(const JSON_Object *obj,
                                              const char *key);

/**
 * @brief Looks up an optional child JSON_Array field in a JSON_Object.
 *
 * @param obj Non-NULL JSON_Object to inspect.
 * @param key Non-NULL key string to locate.
 * @return Matching child JSON_Array pointer, or NULL if absent or non-array.
 */
const JSON_Array *find_ui_schema_dom_obj_arr(const JSON_Object *obj,
                                             const char *key);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_RUNTIME_SCHEMA_INTERNAL_H */
