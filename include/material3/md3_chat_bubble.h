/**
 * @file md3_chat_bubble.h
 * @brief Material 3 Conversational Chat Bubble component wrapping
 * ui_chat_bubble_base.
 */

#ifndef MATERIAL3_MD3_CHAT_BUBBLE_H
#define MATERIAL3_MD3_CHAT_BUBBLE_H

/* clang-format off */
#include "ui_arena.h"
#include "ui_chat_bubble_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_chat_bubble                                                           */
/* ========================================================================= */

/**
 * @enum md3_chat_bubble_direction
 * @brief Directional orientation for chat messages.
 */
enum md3_chat_bubble_direction { MD3_CHAT_INCOMING = 0, MD3_CHAT_OUTGOING = 1 };

/**
 * @enum md3_message_status
 * @brief Delivery confirmation state for chat messages.
 */
enum md3_message_status {
  MD3_MSG_PENDING = 0,
  MD3_MSG_SENT = 1,
  MD3_MSG_DELIVERED = 2,
  MD3_MSG_READ = 3
};

/**
 * @struct md3_chat_reaction
 * @brief Emoji reaction chip attached to chat bubble.
 */
struct md3_chat_reaction {
  char emoji[16]; /**< emoji[16] field. */
  int count;      /**< count field. */
};

/**
 * @struct md3_chat_bubble
 * @brief Material 3 Chat Bubble component wrapping ui_chat_bubble_base.
 */
struct md3_chat_bubble {
  struct ui_chat_bubble_base *base;         /**< base field. */
  struct ui_arena *arena;                   /**< arena field. */
  enum md3_chat_bubble_direction direction; /**< direction field. */
  char message_text[512];                   /**< message_text[512] field. */
  char timestamp[32];                       /**< timestamp[32] field. */
  enum md3_message_status status;           /**< status field. */
  struct md3_chat_reaction reactions[8];    /**< reactions[8] field. */
  size_t reaction_count;                    /**< reaction_count field. */
  int is_expressive;                        /**< is_expressive field. */
};

/**
 * @brief Creates a Material 3 Chat Bubble.
 *
 * @param engine Pointer to ui_engine instance.
 * @param direction Incoming or outgoing direction.
 * @param out_bubble Pointer to receive allocated chat bubble.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_chat_bubble_create(
    struct ui_engine *engine, enum md3_chat_bubble_direction direction,
    struct md3_chat_bubble **out_bubble);

/**
 * @brief Destroys a Material 3 Chat Bubble.
 *
 * @param bubble Bubble instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_chat_bubble_destroy(struct md3_chat_bubble *bubble);

/**
 * @brief Sets message text content, timestamp, and status.
 *
 * @param bubble Bubble instance.
 * @param text Message body string.
 * @param timestamp Localized time string.
 * @param status Message delivery status.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_chat_bubble_set_message(
    struct md3_chat_bubble *bubble, const char *text, const char *timestamp,
    enum md3_message_status status);

/**
 * @brief Adds an emoji reaction pill to the chat bubble.
 *
 * @param bubble Bubble instance.
 * @param emoji UTF-8 emoji string.
 * @param count Count of users reacting with this emoji.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_chat_bubble_add_reaction(
    struct md3_chat_bubble *bubble, const char *emoji, int count);

/**
 * @brief Enables or disables Expressive bouncy spring slide-in animations.
 *
 * @param bubble Bubble instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_chat_bubble_set_expressive(struct md3_chat_bubble *bubble, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_CHAT_BUBBLE_H */
