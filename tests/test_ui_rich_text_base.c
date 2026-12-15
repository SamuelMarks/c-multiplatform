/* clang-format off */
#include "../include/ui_rich_text_base.h"
#include "../include/ui_error.h"
#include "../include/ui_component.h"
#include "../src/ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* clang-format on */

extern int g_malloc_fail_countdown;
extern int g_rtb_mock_destroy_fail;
extern int g_rtb_mock_node_destroy_fail;
extern int g_rtb_mock_append_fail;

#define EXPECT(cond)                                                           \
  do {                                                                         \
    if (!(cond)) {                                                             \
      printf("failed %d\n", __LINE__);                                         \
      failed = 1;                                                              \
    }                                                                          \
  } while (0)

struct ui_rich_text_run_mock {
  char *text;
  int format_flags;
  struct ui_rich_text_run_mock *next;
};

struct ui_rich_text_history_entry_mock {
  char *state_snapshot;
  struct ui_rich_text_history_entry_mock *next;
  struct ui_rich_text_history_entry_mock *prev;
};

struct ui_rich_text_base_mock {
  struct ui_component *component;
  struct ui_rich_text_run_mock *document_head;
  int selection_start;
  int selection_end;
  struct ui_rich_text_history_entry_mock *history_head;
  struct ui_rich_text_history_entry_mock *history_current;
  char *ime_composition;
  struct ui_signal *text_signal;
};

static int test_rich_text(void) {
  int failed = 0;
  struct ui_rich_text_base *editor = NULL;
  struct ui_component *comp = NULL;
  char *text = NULL;
  struct ui_event ev;
  int i;

  EXPECT(ui_rich_text_base_create(&editor) == UI_ERROR_NONE);

  EXPECT(ui_rich_text_base_get_component(editor, &comp) == UI_ERROR_NONE);
  EXPECT(comp != NULL);

  EXPECT(ui_rich_text_base_get_text(editor, &text) == UI_ERROR_NONE);
  EXPECT(text != NULL);
  if (text) {
    C_MULTIPLATFORM_FREE(text);
    text = NULL;
  }

  /* successful set text */
  EXPECT(ui_rich_text_base_set_text(editor, "Hello World!") == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_get_text(editor, &text) == UI_ERROR_NONE);
  if (text) {
    C_MULTIPLATFORM_FREE(text);
    text = NULL;
  }

  /* format */
  EXPECT(ui_rich_text_base_toggle_format(editor, UI_RICH_TEXT_FORMAT_BOLD) ==
         UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_undo(editor) == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_redo(editor) == UI_ERROR_NONE);

  memset(&ev, 0, sizeof(ev));
  ev.type = UI_EVENT_KEY_DOWN;
  EXPECT(ui_rich_text_base_process_event(editor, &ev) == UI_ERROR_NONE);

  ev.event_data.keyboard.key_code = 'H';
  EXPECT(ui_rich_text_base_process_event(editor, &ev) == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_process_event(editor, &ev) ==
         UI_ERROR_NONE); /* Add a second one so prev/next exist */
  EXPECT(ui_rich_text_base_undo(editor) == UI_ERROR_NONE);
  /* Append a new undo entry after undo to verify redo tail truncation */
  EXPECT(ui_rich_text_base_process_event(editor, &ev) == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_undo(editor) == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_redo(editor) == UI_ERROR_NONE);

  /* Trigger OOM on snapshot allocation in process_event */
  g_malloc_fail_countdown = 1;
  {
    ui_error_t rc_event = ui_rich_text_base_process_event(editor, &ev);
    EXPECT(rc_event == UI_ERROR_OUT_OF_MEMORY);
  }
  g_malloc_fail_countdown = -1;

  EXPECT(ui_rich_text_base_set_ime_composition(editor, "nihao") ==
         UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_set_ime_composition(editor, NULL) ==
         UI_ERROR_OUT_OF_MEMORY);
  EXPECT(ui_rich_text_base_set_ime_composition(editor, "nihaoma") ==
         UI_ERROR_NONE);

  EXPECT(ui_rich_text_base_bind_text(editor, NULL) == UI_ERROR_NONE);

  /* Test non-keydown event (line 290) */
  ev.type = UI_EVENT_MOUSE_UP;
  EXPECT(ui_rich_text_base_process_event(editor, &ev) == UI_ERROR_NONE);

  /* Test toggle_format with document_head == NULL (line 258) */
  {
    struct ui_rich_text_base_mock *meditor =
        (struct ui_rich_text_base_mock *)editor;
    struct ui_rich_text_run_mock *saved_head = meditor->document_head;
    meditor->document_head = NULL;
    EXPECT(ui_rich_text_base_toggle_format(editor, UI_RICH_TEXT_FORMAT_BOLD) ==
           UI_ERROR_NONE);
    meditor->document_head = saved_head;
  }

  /* Test get_text and free_runs with current->text == NULL (lines 114, 227,
   * 239) */
  {
    char *txt = NULL;
    struct ui_rich_text_base_mock *meditor =
        (struct ui_rich_text_base_mock *)editor;
    struct ui_rich_text_run_mock *new_run =
        (struct ui_rich_text_run_mock *)C_MULTIPLATFORM_MALLOC(
            sizeof(struct ui_rich_text_run_mock));
    new_run->text = NULL;
    new_run->format_flags = 0;
    new_run->next = meditor->document_head;
    meditor->document_head = new_run;

    EXPECT(ui_rich_text_base_get_text(editor, &txt) == UI_ERROR_NONE);
    if (txt) {
      C_MULTIPLATFORM_FREE(txt);
    }
  }

  /* Test set_text with NULL text (line 179) */
  EXPECT(ui_rich_text_base_set_text(editor, NULL) == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_set_text(editor, "") == UI_ERROR_NONE);

  /* Test set_text with NULL component/shadow_root (line 194) */
  {
    struct ui_rich_text_base_mock *meditor =
        (struct ui_rich_text_base_mock *)editor;
    struct ui_dom_node *saved_sr = meditor->component->shadow_root;
    struct ui_component *saved_comp;
    meditor->component->shadow_root = NULL;
    EXPECT(ui_rich_text_base_set_text(editor, "NoShadowRoot") == UI_ERROR_NONE);

    saved_comp = meditor->component;
    meditor->component = NULL;
    EXPECT(ui_rich_text_base_set_text(editor, "NoComponent") == UI_ERROR_NONE);

    meditor->component = saved_comp;
    meditor->component->shadow_root = saved_sr;
  }

  /* Test undo with no prev, redo with no next (lines 267, 277) */
  {
    /* Normal undo/redo boundary hitting */
    ui_rich_text_base_undo(editor);
    ui_rich_text_base_undo(editor);
    ui_rich_text_base_undo(editor);
    ui_rich_text_base_undo(editor); /* definitely hits prev == NULL */

    ui_rich_text_base_redo(editor);
    ui_rich_text_base_redo(editor);
    ui_rich_text_base_redo(editor);
    ui_rich_text_base_redo(editor); /* hits next == NULL */

    {
      struct ui_rich_text_base_mock *meditor =
          (struct ui_rich_text_base_mock *)editor;

      meditor->history_current = NULL;
      EXPECT(ui_rich_text_base_undo(editor) == UI_ERROR_NONE);
      EXPECT(ui_rich_text_base_redo(editor) == UI_ERROR_NONE);
      ev.type = UI_EVENT_KEY_DOWN;
      ev.event_data.keyboard.key_code = 'H';
      EXPECT(ui_rich_text_base_process_event(editor, &ev) == UI_ERROR_NONE);
    }
  }

  /* Test OOM on history entry creation */
  g_malloc_fail_countdown = 0;
  ev.type = UI_EVENT_KEY_DOWN;
  ev.event_data.keyboard.key_code = 'H';
  {
    ui_error_t rc_event = ui_rich_text_base_process_event(editor, &ev);
    EXPECT(rc_event == UI_ERROR_OUT_OF_MEMORY);
  }
  g_malloc_fail_countdown = -1;

  /* Test destroy with ime_composition, NULL component, NULL shadow_root (lines
   * 140, 144, 145) */
  {
    struct ui_rich_text_base_mock *meditor =
        (struct ui_rich_text_base_mock *)editor;
    ui_rich_text_base_set_ime_composition(editor, "composed");
    ui_dom_node_destroy(meditor->component->shadow_root);
    meditor->component->shadow_root = NULL;
  }
  EXPECT(ui_rich_text_base_destroy(editor) == UI_ERROR_NONE);

  /* Also test destroy with NULL component entirely */
  EXPECT(ui_rich_text_base_create(&editor) == UI_ERROR_NONE);
  {
    struct ui_rich_text_base_mock *meditor =
        (struct ui_rich_text_base_mock *)editor;
    ui_component_destroy(meditor->component);
    meditor->component = NULL;
  }
  EXPECT(ui_rich_text_base_destroy(editor) == UI_ERROR_NONE);

  /* nulls */
  EXPECT(ui_rich_text_base_create(NULL) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_destroy(NULL) == UI_ERROR_NONE);
  EXPECT(ui_rich_text_base_get_component(NULL, NULL) ==
         UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_get_component(NULL, &comp) ==
         UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_get_component(editor, NULL) ==
         UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_set_text(NULL, NULL) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_get_text(NULL, NULL) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_get_text(editor, NULL) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_toggle_format(NULL, 0) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_undo(NULL) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_redo(NULL) == UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_process_event(NULL, NULL) ==
         UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_process_event(editor, NULL) ==
         UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_set_ime_composition(NULL, NULL) ==
         UI_ERROR_INVALID_ARGUMENT);
  EXPECT(ui_rich_text_base_bind_text(NULL, NULL) == UI_ERROR_INVALID_ARGUMENT);

  /* alloc failures */
  for (i = 0; i < 20; ++i) {
    ui_error_t rc_create = UI_ERROR_NONE;
    editor = NULL;
    g_malloc_fail_countdown = i;
    rc_create = ui_rich_text_base_create(&editor);
    g_malloc_fail_countdown = -1;
    if (rc_create == UI_ERROR_NONE && editor) {
      EXPECT(ui_rich_text_base_destroy(editor) == UI_ERROR_NONE);
      editor = NULL;
    }
  }
  g_malloc_fail_countdown = -1;

  EXPECT(ui_rich_text_base_create(&editor) == UI_ERROR_NONE);

  for (i = 0; i < 15; ++i) {
    ui_error_t rc_set = UI_ERROR_NONE;
    g_malloc_fail_countdown = i;
    rc_set = ui_rich_text_base_set_text(editor, "Test");
    if (rc_set != UI_ERROR_NONE && rc_set != UI_ERROR_OUT_OF_MEMORY) {
      failed = 1;
    }
  }
  g_malloc_fail_countdown = -1;
  EXPECT(ui_rich_text_base_set_text(editor, "Test") == UI_ERROR_NONE);

  for (i = 0; i < 5; ++i) {
    ui_error_t rc_get = UI_ERROR_NONE;
    g_malloc_fail_countdown = i;
    rc_get = ui_rich_text_base_get_text(editor, &text);
    g_malloc_fail_countdown = -1;
    if (rc_get == UI_ERROR_NONE && text) {
      C_MULTIPLATFORM_FREE(text);
      text = NULL;
    }
  }
  g_malloc_fail_countdown = -1;

  for (i = 0; i < 5; ++i) {
    ui_error_t rc_ime = UI_ERROR_NONE;
    g_malloc_fail_countdown = i;
    rc_ime = ui_rich_text_base_set_ime_composition(editor, "test");
    if (rc_ime != UI_ERROR_NONE && rc_ime != UI_ERROR_OUT_OF_MEMORY) {
      failed = 1;
    }
  }
  g_malloc_fail_countdown = -1;

  EXPECT(ui_rich_text_base_destroy(editor) == UI_ERROR_NONE);

  /* Test destroy error percolation with mocks */
  {
    struct ui_rich_text_base *ed = NULL;
    EXPECT(ui_rich_text_base_create(&ed) == UI_ERROR_NONE);
    g_rtb_mock_node_destroy_fail = 1;
    EXPECT(ui_rich_text_base_destroy(ed) == UI_ERROR_UNKNOWN);
    g_rtb_mock_node_destroy_fail = 0;

    EXPECT(ui_rich_text_base_create(&ed) == UI_ERROR_NONE);
    g_rtb_mock_destroy_fail = 1;
    EXPECT(ui_rich_text_base_destroy(ed) == UI_ERROR_UNKNOWN);
    g_rtb_mock_destroy_fail = 0;

    /* Test append_child failure and child destroy failure in set_text */
    EXPECT(ui_rich_text_base_create(&ed) == UI_ERROR_NONE);
    g_rtb_mock_append_fail = 1;
    EXPECT(ui_rich_text_base_set_text(ed, "Hello") == UI_ERROR_UNKNOWN);
    g_rtb_mock_append_fail = 0;
    EXPECT(ui_rich_text_base_set_text(ed, "First") == UI_ERROR_NONE);
    g_rtb_mock_node_destroy_fail = 1;
    EXPECT(ui_rich_text_base_set_text(ed, "Second") == UI_ERROR_UNKNOWN);
    g_rtb_mock_node_destroy_fail = 0;
    EXPECT(ui_rich_text_base_destroy(ed) == UI_ERROR_NONE);
  }

  return failed;
}

int main(void) {
  int failed = 0;
  failed |= test_rich_text();
  return failed;
}
