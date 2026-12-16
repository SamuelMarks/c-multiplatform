/**
 * @file ui_chat_bubble_base.c
 * @brief Implementation of ui_chat_bubble_base.c.
 */
/* clang-format off */
#include "ui_chat_bubble_base.h"
#include "ui_internal_mem.h"
#include "ui_arena.h"
#include "ui_error.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_chat_bubble_mock_fail = 0;

/**
 * @brief mock_chat_bubble_signal_destroy.
 * @param sig Parameter sig.
 * @return Return value.
 */
static ui_error_t mock_chat_bubble_signal_destroy(ui_signal_t *sig) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_chat_bubble_mock_fail == 1) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_signal_destroy)(sig));
}
#undef ui_signal_destroy
/** @cond */
#define ui_signal_destroy mock_chat_bubble_signal_destroy
/** @endcond */

/**
 * @brief Mock wrapper for ui_arena_alloc.
 * @param arena Arena handle.
 * @param size Allocation size.
 * @param align Alignment.
 * @param out_ptr Output pointer.
 * @return UI_ERROR_NONE or simulated OOM.
 */
static ui_error_t mock_cb_arena_alloc(struct ui_arena *arena, size_t size,
                                      size_t align, void **out_ptr) {
  void *dummy = C_MULTIPLATFORM_MALLOC(1);
  if (!dummy) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  C_MULTIPLATFORM_FREE(dummy);
  return (ui_arena_alloc)(arena, size, align, out_ptr);
}
/** @cond */
#define ui_arena_alloc mock_cb_arena_alloc
/** @endcond */

/**
 * @brief Mock wrapper for ui_signal_create.
 * @param arena Arena handle.
 * @param initial Initial payload.
 * @param type Payload type.
 * @param eq Equality function.
 * @param dtor Destructor function.
 * @param mode Threading mode.
 * @param out_sig Output signal pointer.
 * @return UI_ERROR_NONE or simulated OOM.
 */
static ui_error_t
mock_cb_signal_create(struct ui_arena *arena, union ui_signal_payload initial,
                      enum ui_signal_type type, ui_equality_fn eq,
                      ui_destructor_fn dtor, enum ui_signal_mode mode,
                      ui_signal_t **out_sig) {
  void *dummy = C_MULTIPLATFORM_MALLOC(1);
  if (!dummy) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  C_MULTIPLATFORM_FREE(dummy);
  return (ui_signal_create)(arena, initial, type, eq, dtor, mode, out_sig);
}
/** @cond */
#define ui_signal_create mock_cb_signal_create
/** @endcond */
#endif

/**
 * @struct ui_chat_bubble_base
 * @brief Internal representation of a chat bubble component.
 */
struct ui_chat_bubble_base {
  struct ui_arena *arena;              /**< Memory arena for allocations */
  struct ui_chat_bubble_config config; /**< Structural configuration */
  ui_signal_t
      *config_signal; /**< Signal dispatched when configuration changes */
};

/**
 * @brief int_equality.
 * @param a Parameter a.
 * @param b Parameter b.
 * @param out_equal Parameter out_equal.
 * @return Return value.
 */
static ui_error_t int_equality(union ui_signal_payload a,
                               union ui_signal_payload b,
                               ui_bool_t *out_equal) {
  *out_equal = (a.int_val == b.int_val) ? UI_TRUE : UI_FALSE;
  return UI_ERROR_NONE;
}

/**
 * @brief pack_config.
 * @param config Parameter config.
 * @param out_val Parameter out_val.
 * @return Return value.
 */
static ui_error_t pack_config(const struct ui_chat_bubble_config *config,
                              ui_int32 *out_val) {
  if ((int)config->tail_placement > (int)UI_CHAT_BUBBLE_TAIL_TOP_RIGHT ||
      (int)config->tail_placement < (int)UI_CHAT_BUBBLE_TAIL_NONE)
    return UI_ERROR_INVALID_ARGUMENT;

  if ((int)config->group_position > (int)UI_CHAT_BUBBLE_GROUP_LAST ||
      (int)config->group_position < (int)UI_CHAT_BUBBLE_GROUP_SINGLE)
    return UI_ERROR_INVALID_ARGUMENT;

  /* Pack tail placement and group position into a single 32-bit int */
  *out_val = ((ui_int32)config->tail_placement << 16) |
             (ui_int32)config->group_position;
  return UI_ERROR_NONE;
}

/* \brief ui_error
 */
/*
 * @brief ui_chat_bubble_base_create.
 * @param arena Parameter arena.
 * @param config Parameter config.
 * @param out_bubble Parameter out_bubble.
 * @return Return value.
 */
ui_error_t
ui_chat_bubble_base_create(struct ui_arena *arena,
                           const struct ui_chat_bubble_config *config,
                           struct ui_chat_bubble_base **out_bubble) {
  ui_error_t rc = UI_ERROR_NONE;
  void *ptr = NULL;
  struct ui_chat_bubble_base *bubble = NULL;
  ui_int32 packed = 0;
  union ui_signal_payload initial_payload;

  if (!arena || !config || !out_bubble) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_arena_alloc(arena, sizeof(struct ui_chat_bubble_base), 8, &ptr);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = pack_config(config, &packed);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  bubble = (struct ui_chat_bubble_base *)ptr;
  memset(bubble, 0, sizeof(*bubble));
  bubble->arena = arena;
  bubble->config = *config;

  memset(&initial_payload, 0, sizeof(initial_payload));
  initial_payload.int_val = packed;
  rc = ui_signal_create(arena, initial_payload, UI_SIGNAL_TYPE_INT32,
                        int_equality, NULL, UI_SIGNAL_MODE_SINGLE_THREADED,
                        &bubble->config_signal);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  *out_bubble = bubble;
  return UI_ERROR_NONE;
}

/*
 * @brief ui_chat_bubble_base_destroy.
 * @param bubble Parameter bubble.
 * @return Return value.
 */
ui_error_t ui_chat_bubble_base_destroy(struct ui_chat_bubble_base *bubble) {
  ui_error_t rc = UI_ERROR_NONE;
  if (!bubble)
    return UI_ERROR_INVALID_ARGUMENT;
  if (bubble->config_signal) {
    rc =
        ui_error_coalesce_destroy(rc, ui_signal_destroy(bubble->config_signal));
    bubble->config_signal = NULL;
  }
  return rc;
}

/* \brief ui_error
 */
/*
 * @brief ui_chat_bubble_base_set_config.
 * @param bubble Parameter bubble.
 * @param config Parameter config.
 * @return Return value.
 */
ui_error_t
ui_chat_bubble_base_set_config(struct ui_chat_bubble_base *bubble,
                               const struct ui_chat_bubble_config *config) {
  union ui_signal_payload payload;
  ui_int32 packed = 0;
  ui_error_t err;

  if (!bubble || !config)
    return UI_ERROR_INVALID_ARGUMENT;

  err = pack_config(config, &packed);
  if (err != UI_ERROR_NONE)
    return err;

  bubble->config = *config;
  memset(&payload, 0, sizeof(payload));
  payload.int_val = packed;
  return ui_signal_set(bubble->config_signal, payload);
}

/* \brief ui_error
 */
/*
 * @brief ui_chat_bubble_base_get_config_signal.
 * @param bubble Parameter bubble.
 * @param out_signal Parameter out_signal.
 * @return Return value.
 */
ui_error_t
ui_chat_bubble_base_get_config_signal(struct ui_chat_bubble_base *bubble,
                                      ui_signal_t **out_signal) {
  if (!bubble || !out_signal)
    return UI_ERROR_INVALID_ARGUMENT;
  *out_signal = bubble->config_signal;
  return UI_ERROR_NONE;
}

/* \brief ui_chat_bubble_base_calculate_text_bounds
 */
/*
 * @brief ui_chat_bubble_base_calculate_text_bounds.
 * @param bubble Parameter bubble.
 * @param raw_bounds Parameter raw_bounds.
 * @param out_text_bounds Parameter out_text_bounds.
 * @return Return value.
 */
ui_error_t ui_chat_bubble_base_calculate_text_bounds(
    const struct ui_chat_bubble_base *bubble,
    const struct ui_dom_rect *raw_bounds, struct ui_dom_rect *out_text_bounds) {

  /* Hardcoded assumption for standard tail geometry (e.g. 10px tail width) */
  const double tail_width = 10.0;
  const double standard_padding = 12.0;

  if (!bubble || !raw_bounds || !out_text_bounds) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Start with standard interior padding */
  *out_text_bounds = *raw_bounds;
  out_text_bounds->x += standard_padding;
  out_text_bounds->y += standard_padding;
  out_text_bounds->width -= (standard_padding * 2);
  out_text_bounds->height -= (standard_padding * 2);

  /* Adjust bounds based on tail placement to avoid text overlapping the tail */
  switch (bubble->config.tail_placement) {
  case UI_CHAT_BUBBLE_TAIL_BOTTOM_LEFT:
  case UI_CHAT_BUBBLE_TAIL_TOP_LEFT:
    out_text_bounds->x += tail_width;
    out_text_bounds->width -= tail_width;
    break;
  case UI_CHAT_BUBBLE_TAIL_BOTTOM_RIGHT:
  case UI_CHAT_BUBBLE_TAIL_TOP_RIGHT:
    out_text_bounds->width -= tail_width;
    break;
  case UI_CHAT_BUBBLE_TAIL_NONE:
  default:
    /* No geometric adjustment needed for missing tail */
    break;
  }

  /* Ensure we don't return negative dimensions if bounds were extremely small
   */
  if (out_text_bounds->width < 0.0)
    out_text_bounds->width = 0.0;
  if (out_text_bounds->height < 0.0)
    out_text_bounds->height = 0.0;

  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t ui_chat_bubble_base_mock_config(struct ui_chat_bubble_base *bubble,
                                           int tail_placement);
/**
 * @brief ui_chat_bubble_base_mock_config.
 * @param bubble Parameter bubble.
 * @param tail_placement Parameter tail_placement.
 * @return Return value.
 */
ui_error_t ui_chat_bubble_base_mock_config(struct ui_chat_bubble_base *bubble,
                                           int tail_placement) {
  if (!bubble) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  bubble->config.tail_placement =
      (enum ui_chat_bubble_tail_placement)tail_placement;
  return UI_ERROR_NONE;
}
#endif
