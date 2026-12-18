/**
 * @file md3_chat_bubble.c
 * @brief Implementation of Material 3 Conversational Chat Bubble component
 * wrapping ui_chat_bubble_base.
 */

/* clang-format off */
#include "material3/md3_chat_bubble.h"
#include "material3/md3_media_workspace_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_arena_create.
 * @param s Arena initial size.
 * @param out Output arena pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_arena_create(size_t s, struct ui_arena **out) {
  if (g_md3_media_workspace_mock_fail == 4) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_arena_create(s, out);
}

/**
 * @brief Mock for ui_chat_bubble_base_create.
 * @param a Arena pointer.
 * @param c Configuration pointer.
 * @param out Output chat bubble pointer.
 * @return ui_error_t result code.
 */
static ui_error_t
mock_chat_bubble_base_create(struct ui_arena *a,
                             const struct ui_chat_bubble_config *c,
                             struct ui_chat_bubble_base **out) {
  if (g_md3_media_workspace_mock_fail == 5) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_chat_bubble_base_create(a, c, out);
}

/**
 * @brief Mock for ui_chat_bubble_base_destroy.
 * @param b Chat bubble pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_chat_bubble_base_destroy(struct ui_chat_bubble_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 6) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_chat_bubble_base_destroy)(b));
}

/**
 * @brief Mock for ui_arena_destroy.
 * @param a Arena pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_arena_destroy(struct ui_arena *a) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_media_workspace_mock_fail == 7) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_arena_destroy)(a));
}
/** @cond */
#undef ui_arena_create
#define ui_arena_create mock_arena_create
#undef ui_chat_bubble_base_create
#define ui_chat_bubble_base_create mock_chat_bubble_base_create
#undef ui_chat_bubble_base_destroy
#define ui_chat_bubble_base_destroy mock_chat_bubble_base_destroy
#undef ui_arena_destroy
#define ui_arena_destroy mock_arena_destroy
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_chat_bubble                                                           */
/* ========================================================================= */

/** @brief md3_chat_bubble_create function. */
ui_error_t md3_chat_bubble_create(struct ui_engine *engine,
                                  enum md3_chat_bubble_direction direction,
                                  struct md3_chat_bubble **out_bubble) {
  struct md3_chat_bubble *b = NULL;
  struct ui_chat_bubble_config cfg;
  ui_error_t rc = UI_ERROR_NONE;

  if (engine == NULL || out_bubble == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  b = (struct md3_chat_bubble *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_chat_bubble));
  if (b == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(b, 0, sizeof(struct md3_chat_bubble));

  cfg.tail_placement = (direction == MD3_CHAT_INCOMING)
                           ? UI_CHAT_BUBBLE_TAIL_BOTTOM_LEFT
                           : UI_CHAT_BUBBLE_TAIL_BOTTOM_RIGHT;
  cfg.group_position = UI_CHAT_BUBBLE_GROUP_SINGLE;

  rc = ui_arena_create(4096, &b->arena);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = ui_chat_bubble_base_create(b->arena, &cfg, &b->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  b->direction = direction;
  b->message_text[0] = '\0';
  b->timestamp[0] = '\0';
  b->status = MD3_MSG_SENT;
  b->reaction_count = 0;
  b->is_expressive = 0;

  *out_bubble = b;
  b = NULL;

cleanup:
  if (b != NULL) {
    md3_chat_bubble_destroy(b);
  }
  return rc;
}

/** @brief md3_chat_bubble_destroy function. */
ui_error_t md3_chat_bubble_destroy(struct md3_chat_bubble *bubble) {
  ui_error_t rc = UI_ERROR_NONE;

  if (bubble == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (bubble->base != NULL) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_chat_bubble_base_destroy(bubble->base));
    bubble->base = NULL;
  }

  if (bubble->arena != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_arena_destroy(bubble->arena));
    bubble->arena = NULL;
  }

  C_MULTIPLATFORM_FREE(bubble);
  return rc;
}

/** @brief md3_chat_bubble_set_message function. */
ui_error_t md3_chat_bubble_set_message(struct md3_chat_bubble *bubble,
                                       const char *text, const char *timestamp,
                                       enum md3_message_status status) {
  if (bubble == NULL || text == NULL || timestamp == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  strncpy_s(bubble->message_text, sizeof(bubble->message_text), text,
            sizeof(bubble->message_text) - 1);
  strncpy_s(bubble->timestamp, sizeof(bubble->timestamp), timestamp,
            sizeof(bubble->timestamp) - 1);
#else
  strncpy(bubble->message_text, text, sizeof(bubble->message_text) - 1);
  bubble->message_text[sizeof(bubble->message_text) - 1] = '\0';
  strncpy(bubble->timestamp, timestamp, sizeof(bubble->timestamp) - 1);
  bubble->timestamp[sizeof(bubble->timestamp) - 1] = '\0';
#endif

  bubble->status = status;
  return UI_ERROR_NONE;
}

/** @brief md3_chat_bubble_add_reaction function. */
ui_error_t md3_chat_bubble_add_reaction(struct md3_chat_bubble *bubble,
                                        const char *emoji, int count) {
  if (bubble == NULL || emoji == NULL || count <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (bubble->reaction_count < 8) {
#if defined(_MSC_VER)
    strncpy_s(bubble->reactions[bubble->reaction_count].emoji,
              sizeof(bubble->reactions[0].emoji), emoji,
              sizeof(bubble->reactions[0].emoji) - 1);
#else
    strncpy(bubble->reactions[bubble->reaction_count].emoji, emoji,
            sizeof(bubble->reactions[0].emoji) - 1);
    bubble->reactions[bubble->reaction_count]
        .emoji[sizeof(bubble->reactions[0].emoji) - 1] = '\0';
#endif
    bubble->reactions[bubble->reaction_count].count = count;
    bubble->reaction_count++;
    return UI_ERROR_NONE;
  }
  return UI_ERROR_OUT_OF_MEMORY;
}

/** @brief md3_chat_bubble_set_expressive function. */
ui_error_t md3_chat_bubble_set_expressive(struct md3_chat_bubble *bubble,
                                          int enabled) {
  if (bubble == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  bubble->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
