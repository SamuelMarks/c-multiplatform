/**
 * @file md3_banner.c
 * @brief Implementation of Material 3 Banner component wrapping ui_banner_base.
 */

/* clang-format off */
#include "material3/md3_banner.h"
#include "material3/md3_overlay_menus_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Mock for ui_banner_base_create.
 * @param out Output banner pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_banner_base_create(struct ui_banner_base **out) {
  if (g_md3_overlay_menus_mock_fail == 14) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_banner_base_create(out);
}

/**
 * @brief Mock for ui_banner_base_destroy.
 * @param b Banner pointer.
 * @return ui_error_t result code.
 */
static ui_error_t mock_banner_base_destroy(struct ui_banner_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_overlay_menus_mock_fail == 15) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_banner_base_destroy)(b));
}

/**
 * @brief Mock for ui_banner_base_set_text.
 * @param b Banner pointer.
 * @param t Text string.
 * @return ui_error_t result code.
 */
static ui_error_t mock_banner_base_set_text(struct ui_banner_base *b,
                                            const char *t) {
  if (g_md3_overlay_menus_mock_fail == 16) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_banner_base_set_text(b, t);
}

/**
 * @brief Mock for ui_banner_base_set_open.
 * @param b Banner pointer.
 * @param o Open state.
 * @return ui_error_t result code.
 */
static ui_error_t mock_banner_base_set_open(struct ui_banner_base *b, int o) {
  if (g_md3_overlay_menus_mock_fail == 17) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_banner_base_set_open(b, o);
}
/** @cond */
#undef ui_banner_base_create
#define ui_banner_base_create mock_banner_base_create
#undef ui_banner_base_destroy
#define ui_banner_base_destroy mock_banner_base_destroy
#undef ui_banner_base_set_text
#define ui_banner_base_set_text mock_banner_base_set_text
#undef ui_banner_base_set_open
#define ui_banner_base_set_open mock_banner_base_set_open
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* Banner Implementation                                                     */
/* ========================================================================= */

/** @brief md3_banner_create function. */
ui_error_t md3_banner_create(struct ui_engine *engine,
                             struct md3_banner **out_banner) {
  struct md3_banner *b;
  ui_error_t rc;

  if (!engine || !out_banner) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  b = (struct md3_banner *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_banner));
  if (!b) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  memset(b, 0, sizeof(struct md3_banner));
  b->is_open = 1;
  b->is_dismissible = 1;

  rc = ui_banner_base_create(&b->base);
  if (rc != UI_ERROR_NONE) {
    md3_banner_destroy(b);
    return rc;
  }

  *out_banner = b;
  return UI_ERROR_NONE;
}

/** @brief md3_banner_destroy function. */
ui_error_t md3_banner_destroy(struct md3_banner *banner) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!banner) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (banner->base) {
    rc = ui_error_coalesce_destroy(rc, ui_banner_base_destroy(banner->base));
  }

  C_MULTIPLATFORM_FREE(banner);
  return rc;
}

/** @brief md3_banner_set_text function. */
ui_error_t md3_banner_set_text(struct md3_banner *banner, const char *text) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!banner || !text) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_banner_base_set_text(banner->base, text);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(banner->message, sizeof(banner->message), text, _TRUNCATE);
#else
  strncpy(banner->message, text, sizeof(banner->message) - 1);
  banner->message[sizeof(banner->message) - 1] = '\0';
#endif

  return UI_ERROR_NONE;
}

/** @brief md3_banner_set_action function. */
ui_error_t md3_banner_set_action(struct md3_banner *banner, int action_index,
                                 const char *label) {
  if (!banner || !label || (action_index != 0 && action_index != 1)) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (action_index == 0) {
#if defined(_MSC_VER)
    strncpy_s(banner->action_primary, sizeof(banner->action_primary), label,
              _TRUNCATE);
#else
    strncpy(banner->action_primary, label, sizeof(banner->action_primary) - 1);
    banner->action_primary[sizeof(banner->action_primary) - 1] = '\0';
#endif
  } else {
#if defined(_MSC_VER)
    strncpy_s(banner->action_secondary, sizeof(banner->action_secondary), label,
              _TRUNCATE);
#else
    strncpy(banner->action_secondary, label,
            sizeof(banner->action_secondary) - 1);
    banner->action_secondary[sizeof(banner->action_secondary) - 1] = '\0';
#endif
  }

  return UI_ERROR_NONE;
}

/** @brief md3_banner_set_open function. */
ui_error_t md3_banner_set_open(struct md3_banner *banner, int is_open) {
  int normalized = 0;
  ui_error_t rc = UI_ERROR_NONE;

  if (!banner) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  normalized = (is_open != 0);
  rc = ui_banner_base_set_open(banner->base, normalized);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  banner->is_open = normalized;

  return UI_ERROR_NONE;
}

/** @brief md3_banner_is_open function. */
ui_error_t md3_banner_is_open(const struct md3_banner *banner,
                              int *out_is_open) {
  if (!banner || !out_is_open) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_is_open = banner->is_open;
  return UI_ERROR_NONE;
}

/* ========================================================================= */
