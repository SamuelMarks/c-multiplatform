/**
 * @file ui_runtime_eject_internal.h
 * @brief Internal shared structures and helpers for Ahead-of-Time C89 UI schema
 * ejection.
 */

#ifndef UI_RUNTIME_EJECT_INTERNAL_H
#define UI_RUNTIME_EJECT_INTERNAL_H

/* clang-format off */
#include "ui_runtime_eject.h"
#include "ui_coercion_utils.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @struct emit_buffer
 * @brief Helper buffer accumulator for generating C code strings.
 */
struct emit_buffer {
  char *buf;       /**< Output character buffer */
  size_t capacity; /**< Total capacity */
  size_t length;   /**< Current length */
};

/**
 * @struct node_meta
 * @brief Generated variable names and indexing for a single AST node.
 */
struct node_meta {
  int id_num;        /**< Numeric node index in traversal order */
  char inst_var[64]; /**< Widget instance variable identifier */
  char comp_var[64]; /**< Component pointer variable identifier */
  char dom_var[64];  /**< DOM node pointer variable identifier */
  char cva_var[64];  /**< Control value accessor variable identifier */
  char ctrl_var[64]; /**< Form control pointer variable identifier */
  char sig_var[64];  /**< Signal pointer variable identifier */
};

#if defined(__GNUC__) || defined(__clang__)
/**
 * @brief Appends a formatted string into an emit_buffer.
 * @param eb Destination emit buffer.
 * @param format Printf-style format string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_BOUNDS on truncation.
 */
ui_error_t ui_eject_emit_printf(struct emit_buffer *eb, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
#else
/**
 * @brief Appends a formatted string into an emit_buffer.
 * @param eb Destination emit buffer.
 * @param format Printf-style format string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_BOUNDS on truncation.
 */
ui_error_t ui_eject_emit_printf(struct emit_buffer *eb, const char *format,
                                ...);
#endif

/**
 * @brief Checks whether any ui_input_base node in the AST binds a CVA.
 * @param node AST subtree root to inspect.
 * @return Non-zero if at least one ui_input_base CVA binding exists.
 */
int tree_has_ui_eject_input_cva(const struct ui_runtime_node *node);

/**
 * @brief Recursively emits C89 variable declarations at top of mount function.
 * @param eb Destination emit buffer.
 * @param node Current AST node.
 * @param counter Pre-order node counter.
 * @return UI_ERROR_NONE on success, or error code on overflow/format failure.
 */
ui_error_t ui_eject_emit_declarations_recursive(
    struct emit_buffer *eb, const struct ui_runtime_node *node, int *counter);

/**
 * @brief Recursively emits widget instantiation, props, bindings, and DOM mount
 * logic.
 * @param eb Destination emit buffer.
 * @param node Current AST node.
 * @param parent_dom_var Optional parent DOM variable name, or NULL for root.
 * @param counter Pre-order node counter.
 * @param out_dom_var Buffer to receive generated DOM variable name.
 * @param out_dom_var_size Capacity of out_dom_var buffer.
 * @return UI_ERROR_NONE on success, or error code on overflow/format failure.
 */
ui_error_t ui_eject_emit_body_recursive(struct emit_buffer *eb,
                                        const struct ui_runtime_node *node,
                                        const char *parent_dom_var,
                                        int *counter, char *out_dom_var,
                                        size_t out_dom_var_size);

/**
 * @brief Emits post-order error rollback teardown for generated AST nodes.
 * @param eb Destination emit buffer.
 * @param node Current AST node.
 * @param func_name Generated function prefix for helper names.
 * @param counter Pre-order node counter matching declaration/body IDs.
 * @return UI_ERROR_NONE on success, or error code on buffer overflow.
 */
ui_error_t ui_eject_emit_cleanup_recursive(struct emit_buffer *eb,
                                           const struct ui_runtime_node *node,
                                           const char *func_name, int *counter);

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Countdown flag to inject string format failures during tests. */
extern int g_eject_mock_format_fail;
/** @brief Countdown flag to inject string copy failures during tests. */
extern int g_eject_mock_copy_fail;

#if defined(__GNUC__) || defined(__clang__)
/**
 * @brief Fault-injecting wrapper around string formatting for unit tests.
 * @param dest Destination string buffer.
 * @param dest_size Destination buffer capacity.
 * @param fmt Printf-style format string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when fault injected.
 */
ui_error_t ui_eject_mock_format(char *dest, size_t dest_size, const char *fmt,
                                ...) __attribute__((format(printf, 3, 4)));
#else
/**
 * @brief Fault-injecting wrapper around string formatting for unit tests.
 * @param dest Destination string buffer.
 * @param dest_size Destination buffer capacity.
 * @param fmt Printf-style format string.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNKNOWN when fault injected.
 */
ui_error_t ui_eject_mock_format(char *dest, size_t dest_size, const char *fmt,
                                ...);
#endif

/**
 * @brief Fault-injecting wrapper around ui_safe_string_copy for unit tests.
 * @param dest Destination string buffer.
 * @param dest_size Destination buffer capacity.
 * @param src Source NUL-terminated string.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t ui_eject_mock_copy(char *dest, size_t dest_size, const char *src);

/**
 * @brief Test-only entry point exposing node metadata initialization.
 * @param meta Pointer to node metadata.
 * @param id_num Unique identifier number.
 * @param node Pointer to AST node.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_test_eject_init_node_meta(struct node_meta *meta, int id_num,
                                        const struct ui_runtime_node *node);

/** @brief Dispatches string formatting through the test mock wrapper. */
#define UI_EJECT_SAFE_FORMAT ui_eject_mock_format
/** @brief Dispatches string copying through the test mock wrapper. */
#define UI_EJECT_SAFE_COPY(dest, sz, src)                                      \
  ui_eject_mock_copy((dest), (sz), (src))
#else
/** @brief Dispatches string formatting through ui_safe_string_format. */
#define UI_EJECT_SAFE_FORMAT ui_safe_string_format
/** @brief Dispatches string copying through ui_safe_string_copy. */
#define UI_EJECT_SAFE_COPY(dest, sz, src)                                      \
  ui_safe_string_copy((dest), (sz), (src))
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_RUNTIME_EJECT_INTERNAL_H */
