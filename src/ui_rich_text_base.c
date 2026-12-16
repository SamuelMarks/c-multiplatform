/**
 * @file ui_rich_text_base.c
 * @brief Implementation of the UI Rich Text Base component.
 */
/* clang-format off */
#include "ui_rich_text_base.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Fault-injection flag for component destruction. */
int g_rtb_mock_destroy_fail = 0;
/** @brief Fault-injection flag for DOM node destruction. */
int g_rtb_mock_node_destroy_fail = 0;
/** @brief Fault-injection flag for append_child. */
int g_rtb_mock_append_fail = 0;

/**
 * @brief Mock wrapper for ui_dom_node_append_child supporting fault injection.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real status.
 */
static ui_error_t mock_rtb_append_child(struct ui_dom_node *parent,
                                        struct ui_dom_node *child) {
  if (g_rtb_mock_append_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_dom_node_append_child)(parent, child);
}
#undef ui_dom_node_append_child
/** @cond */
#define ui_dom_node_append_child mock_rtb_append_child
/** @endcond */
/**
 * @brief Mock wrapper for ui_component_destroy supporting fault injection.
 *
 * @param comp Component to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_rtb_component_destroy(struct ui_component *comp) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_rtb_mock_destroy_fail != 0) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_component_destroy)(comp));
}
#undef ui_component_destroy
/** @cond */
#define ui_component_destroy mock_rtb_component_destroy
/** @endcond */
/**
 * @brief Mock wrapper for ui_dom_node_destroy supporting fault injection.
 *
 * @param node DOM node to destroy.
 * @return UI_ERROR_UNKNOWN when fault-injected, else real destructor status.
 */
static ui_error_t mock_rtb_dom_node_destroy(struct ui_dom_node *node) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_rtb_mock_node_destroy_fail != 0) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_dom_node_destroy)(node));
}
#undef ui_dom_node_destroy
/** @cond */
#define ui_dom_node_destroy mock_rtb_dom_node_destroy
/** @endcond */
#endif

/**
 * @struct ui_rich_text_run
 * @brief Represents a single run of text with consistent formatting.
 */
struct ui_rich_text_run {
  char *text;                    /**< Text content. */
  int format_flags;              /**< Applied formatting flags. */
  struct ui_rich_text_run *next; /**< Next run in the document. */
};

/**
 * @struct ui_rich_text_history_entry
 * @brief Internal structure representing a history entry for undo/redo.
 */
struct ui_rich_text_history_entry {
  char *state_snapshot;                    /**< Snapshot string. */
  struct ui_rich_text_history_entry *next; /**< Next entry. */
  struct ui_rich_text_history_entry *prev; /**< Previous entry. */
};

/**
 * @struct ui_rich_text_base
 * @brief Internal structure representing a rich text editor.
 */
struct ui_rich_text_base {
  struct ui_component *component;         /**< Underlying component. */
  struct ui_rich_text_run *document_head; /**< Head of text runs. */

  int selection_start; /**< Selection start index. */
  int selection_end;   /**< Selection end index. */

  struct ui_rich_text_history_entry *history_head; /**< Head of history. */
  struct ui_rich_text_history_entry
      *history_current; /**< Current history position. */

  char *ime_composition;         /**< IME composition text. */
  struct ui_signal *text_signal; /**< Text property signal. */
};

/**
 * @brief Frees a linked list of text runs.
 *
 * @param head The head of the run list.
 */
static void free_runs(struct ui_rich_text_run *head) {
  struct ui_rich_text_run *current = head;
  struct ui_rich_text_run *next = NULL;
  while (current) {
    next = current->next;
    if (current->text) {
      C_MULTIPLATFORM_FREE(current->text);
    }
    C_MULTIPLATFORM_FREE(current);
    current = next;
  }
}

/**
 * @brief Frees a linked list of history entries.
 *
 * @param head The head of the history list.
 */
static void free_history(struct ui_rich_text_history_entry *head) {
  struct ui_rich_text_history_entry *current = head;
  struct ui_rich_text_history_entry *next = NULL;
  while (current) {
    next = current->next;
    C_MULTIPLATFORM_FREE(current->state_snapshot);
    C_MULTIPLATFORM_FREE(current);
    current = next;
  }
}

/**
 * @brief Detaches a child node prior to destroying it during content reset.
 *
 * @param parent Parent DOM node.
 * @param child Child DOM node to detach.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t detach_child_for_destroy(struct ui_dom_node *parent,
                                           struct ui_dom_node *child) {
  return ui_dom_node_remove_child(parent, child);
}

/**
 * @brief Creates a rich text editor base component.
 *
 * @param out_editor Pointer to receive the allocated component.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_create(struct ui_rich_text_base **out_editor) {
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_rich_text_base *editor = NULL;
  struct ui_dom_node *root_node = NULL;

  if (!out_editor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  editor = (struct ui_rich_text_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_rich_text_base));
  if (!editor) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(editor, 0, sizeof(*editor));

  rc = ui_component_create(&editor->component);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root_node);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_tag_name(root_node, "div");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "contenteditable", "true");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "role", "textbox");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_dom_node_set_attribute(root_node, "aria-multiline", "true");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  editor->component->shadow_root = root_node;
  root_node = NULL;

  *out_editor = editor;
  editor = NULL;

cleanup:
  if (root_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(root_node));
  }
  if (editor) {
    rc = ui_error_coalesce_destroy(rc, ui_rich_text_base_destroy(editor));
  }
  return rc;
}

/*
 * @brief Destroys a rich text editor base component.
 *
 * @param editor The rich text editor.
 * @return UI_ERROR_NONE on success, or the first teardown error code.
 */
ui_error_t ui_rich_text_base_destroy(struct ui_rich_text_base *editor) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!editor) {
    return UI_ERROR_NONE;
  }

  free_runs(editor->document_head);
  editor->document_head = NULL;
  free_history(editor->history_head);
  editor->history_head = NULL;
  editor->history_current = NULL;

  if (editor->ime_composition) {
    C_MULTIPLATFORM_FREE(editor->ime_composition);
    editor->ime_composition = NULL;
  }

  if (editor->component) {
    if (editor->component->shadow_root) {
      rc = ui_error_coalesce_destroy(
          rc, ui_dom_node_destroy(editor->component->shadow_root));
      editor->component->shadow_root = NULL;
    }
    rc = ui_error_coalesce_destroy(rc, ui_component_destroy(editor->component));
    editor->component = NULL;
  }

  C_MULTIPLATFORM_FREE(editor);
  return rc;
}

/**
 * @brief Gets the underlying component.
 *
 * @param editor The rich text editor.
 * @param out_component Output pointer.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_rich_text_base_get_component(struct ui_rich_text_base *editor,
                                struct ui_component **out_component) {
  if (!out_component) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (!editor) {
    *out_component = NULL;
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_component = editor->component;
  return UI_ERROR_NONE;
}

/**
 * @brief Sets the content of the editor.
 *
 * @param editor The rich text editor.
 * @param text The text to set.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_set_text(struct ui_rich_text_base *editor,
                                      const char *text) {
  struct ui_rich_text_run *new_run = NULL;
  struct ui_dom_node *text_node = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!editor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  free_runs(editor->document_head);
  editor->document_head = NULL;

  if (editor->component && editor->component->shadow_root) {
    struct ui_dom_node *child = editor->component->shadow_root->first_child;
    while (child) {
      struct ui_dom_node *next = child->next_sibling;
      rc = ui_error_coalesce_destroy(
          rc, detach_child_for_destroy(editor->component->shadow_root, child));
      rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(child));
      child = next;
    }
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  if (text && strlen(text) > 0) {
    new_run = (struct ui_rich_text_run *)C_MULTIPLATFORM_MALLOC(
        sizeof(struct ui_rich_text_run));
    if (!new_run) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
    memset(new_run, 0, sizeof(*new_run));

    new_run->text = C_MULTIPLATFORM_STRDUP(text);
    if (!new_run->text) {
      C_MULTIPLATFORM_FREE(new_run);
      new_run = NULL;
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
    editor->document_head = new_run;
    new_run = NULL;

    if (editor->component && editor->component->shadow_root) {
      rc = ui_dom_node_create(UI_DOM_NODE_TYPE_TEXT, &text_node);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = ui_dom_node_set_text_content(text_node, text);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      rc = ui_dom_node_append_child(editor->component->shadow_root, text_node);
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
      text_node = NULL;
    }
  }

cleanup:
  if (text_node) {
    rc = ui_error_coalesce_destroy(rc, ui_dom_node_destroy(text_node));
  }
  return rc;
}

/**
 * @brief Gets the content of the editor.
 *
 * Returned string must be freed by the caller using C_MULTIPLATFORM_FREE.
 *
 * @param editor The rich text editor.
 * @param out_text Pointer to receive the allocated string.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_get_text(struct ui_rich_text_base *editor,
                                      char **out_text) {
  struct ui_rich_text_run *current = NULL;
  size_t total_len = 0;
  char *result = NULL;

  if (!editor || !out_text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  current = editor->document_head;
  while (current) {
    if (current->text) {
      total_len += strlen(current->text);
    }
    current = current->next;
  }

  result = (char *)C_MULTIPLATFORM_MALLOC(total_len + 1);
  if (!result) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  result[0] = '\0';

  current = editor->document_head;
  while (current) {
    if (current->text) {
#if defined(_MSC_VER)
      strcat_s(result, total_len + 1, current->text);
#else
      strcat(result, current->text);
#endif
    }
    current = current->next;
  }

  *out_text = result;
  return UI_ERROR_NONE;
}

/**
 * @brief Toggles a specific format on the current selection.
 *
 * @param editor The rich text editor.
 * @param format The format flag to toggle.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_toggle_format(struct ui_rich_text_base *editor,
                                           enum ui_rich_text_format format) {
  if (!editor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (editor->document_head) {
    editor->document_head->format_flags ^= format;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Performs undo.
 *
 * @param editor The rich text editor.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_undo(struct ui_rich_text_base *editor) {
  if (!editor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (editor->history_current && editor->history_current->prev) {
    editor->history_current = editor->history_current->prev;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Performs redo.
 *
 * @param editor The rich text editor.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_redo(struct ui_rich_text_base *editor) {
  if (!editor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (editor->history_current && editor->history_current->next) {
    editor->history_current = editor->history_current->next;
  }
  return UI_ERROR_NONE;
}

/*
 * @brief Processes an input event (keyboard, mouse), freeing any truncated redo
 * tail when appending a new undo entry and propagating OOM errors.
 *
 * @param editor The rich text editor.
 * @param event The input event.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_process_event(struct ui_rich_text_base *editor,
                                           const struct ui_event *event) {
  if (!editor || !event) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (event->type == UI_EVENT_KEY_DOWN &&
      event->event_data.keyboard.key_code == 'H') {
    struct ui_rich_text_history_entry *entry =
        (struct ui_rich_text_history_entry *)C_MULTIPLATFORM_MALLOC(
            sizeof(struct ui_rich_text_history_entry));
    if (!entry) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    memset(entry, 0, sizeof(*entry));
    entry->state_snapshot = (char *)C_MULTIPLATFORM_MALLOC(2);
    if (!entry->state_snapshot) {
      C_MULTIPLATFORM_FREE(entry);
      return UI_ERROR_OUT_OF_MEMORY;
    }
    entry->state_snapshot[0] = 'a';
    entry->state_snapshot[1] = '\0';

    if (editor->history_current) {
      if (editor->history_current->next) {
        free_history(editor->history_current->next);
        editor->history_current->next = NULL;
      }
      entry->prev = editor->history_current;
      editor->history_current->next = entry;
    } else {
      if (editor->history_head) {
        free_history(editor->history_head);
      }
      entry->prev = NULL;
      editor->history_head = entry;
    }
    editor->history_current = entry;
  }

  return UI_ERROR_NONE;
}

/*
 * @brief Sets the IME composition text.
 *
 * @param editor The rich text editor.
 * @param composition_text The composition string.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t
ui_rich_text_base_set_ime_composition(struct ui_rich_text_base *editor,
                                      const char *composition_text) {
  if (!editor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (editor->ime_composition) {
    C_MULTIPLATFORM_FREE(editor->ime_composition);
    editor->ime_composition = NULL;
  }
  return ((editor->ime_composition = C_MULTIPLATFORM_STRDUP(composition_text))
              ? UI_ERROR_NONE
              : UI_ERROR_OUT_OF_MEMORY);
}

/**
 * @brief Binds the text property.
 *
 * @param widget The widget.
 * @param signal The signal to bind to.
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_rich_text_base_bind_text(struct ui_rich_text_base *widget,
                                       struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->text_signal = signal;
  return UI_ERROR_NONE;
}
