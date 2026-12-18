/**
 * @file md3_avatar.c
 * @brief Implementation of Material 3 Avatar and Avatar Group components
 * wrapping ui_avatar_base and ui_avatar_group_base.
 */

/* clang-format off */
#include "material3/md3_avatar.h"
#include "material3/md3_containment_internal.h"
#include "ui_engine.h"
#include "ui_internal_mem.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
/** @brief Mock wrapper for ui_avatar_base_create. */
static ui_error_t mock_avatar_base_create(struct ui_avatar_base **out) {
  if (g_md3_containment_mock_fail == 11)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_base_create)(out);
}
/** @brief Mock wrapper for ui_avatar_base_destroy. */
static ui_error_t mock_avatar_base_destroy(struct ui_avatar_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 12) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_avatar_base_destroy)(b));
}
/** @brief Mock wrapper for ui_avatar_base_set_name. */
static ui_error_t mock_avatar_base_set_name(struct ui_avatar_base *b,
                                            const char *n) {
  if (g_md3_containment_mock_fail == 13)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_base_set_name)(b, n);
}
/** @brief Mock wrapper for ui_avatar_base_get_initials. */
static ui_error_t mock_avatar_base_get_initials(const struct ui_avatar_base *b,
                                                const char **i) {
  if (g_md3_containment_mock_fail == 32)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_base_get_initials)(b, i);
}
/** @brief Mock wrapper for ui_avatar_base_set_image_url. */
static ui_error_t mock_avatar_base_set_image_url(struct ui_avatar_base *b,
                                                 const char *u) {
  if (g_md3_containment_mock_fail == 14)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_base_set_image_url)(b, u);
}
/** @brief Mock wrapper for ui_avatar_group_base_create. */
static ui_error_t
mock_avatar_group_base_create(struct ui_avatar_group_base **out) {
  if (g_md3_containment_mock_fail == 15)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_group_base_create)(out);
}
/** @brief Mock wrapper for ui_avatar_group_base_destroy. */
static ui_error_t
mock_avatar_group_base_destroy(struct ui_avatar_group_base *b) {
  ui_error_t mock_rc = UI_ERROR_NONE;
  if (g_md3_containment_mock_fail == 16) {
    mock_rc = UI_ERROR_UNKNOWN;
  }
  return ui_error_coalesce_destroy(mock_rc, (ui_avatar_group_base_destroy)(b));
}
/** @brief Mock wrapper for ui_avatar_group_base_append_avatar. */
static ui_error_t
mock_avatar_group_base_append_avatar(struct ui_avatar_group_base *g,
                                     struct ui_avatar_base *a) {
  if (g_md3_containment_mock_fail == 17)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_group_base_append_avatar)(g, a);
}
/** @brief Mock wrapper for ui_avatar_group_base_set_max_avatars. */
static ui_error_t
mock_avatar_group_base_set_max_avatars(struct ui_avatar_group_base *g,
                                       unsigned int max_avatars) {
  if (g_md3_containment_mock_fail == 34)
    return UI_ERROR_UNKNOWN;
  return (ui_avatar_group_base_set_max_avatars)(g, max_avatars);
}
/** @cond */
#undef ui_avatar_base_create
#define ui_avatar_base_create mock_avatar_base_create
#undef ui_avatar_base_destroy
#define ui_avatar_base_destroy mock_avatar_base_destroy
#undef ui_avatar_base_set_name
#define ui_avatar_base_set_name mock_avatar_base_set_name
#undef ui_avatar_base_get_initials
#define ui_avatar_base_get_initials mock_avatar_base_get_initials
#undef ui_avatar_base_set_image_url
#define ui_avatar_base_set_image_url mock_avatar_base_set_image_url
#undef ui_avatar_group_base_create
#define ui_avatar_group_base_create mock_avatar_group_base_create
#undef ui_avatar_group_base_destroy
#define ui_avatar_group_base_destroy mock_avatar_group_base_destroy
#undef ui_avatar_group_base_append_avatar
#define ui_avatar_group_base_append_avatar mock_avatar_group_base_append_avatar
#undef ui_avatar_group_base_set_max_avatars
#define ui_avatar_group_base_set_max_avatars                                   \
  mock_avatar_group_base_set_max_avatars
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_avatar & md3_avatar_group                                             */
/* ========================================================================= */

/** @brief md3_avatar_create function. */
ui_error_t md3_avatar_create(struct ui_engine *engine, enum ui_avatar_type type,
                             struct md3_avatar **out_avatar) {
  struct md3_avatar *av;
  ui_error_t rc;

  if (!engine || !out_avatar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  av = (struct md3_avatar *)C_MULTIPLATFORM_MALLOC(sizeof(struct md3_avatar));
  if (!av) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(av, 0, sizeof(struct md3_avatar));

  rc = ui_avatar_base_create(&av->base);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(av);
    return rc;
  }

  av->type = type;
  av->size_dp = 40.0f;
  av->name[0] = '\0';
  av->initials[0] = '\0';
  av->image_url[0] = '\0';

  *out_avatar = av;
  return UI_ERROR_NONE;
}

/** @brief md3_avatar_destroy function. */
ui_error_t md3_avatar_destroy(struct md3_avatar *avatar) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!avatar) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_error_coalesce_destroy(rc, ui_avatar_base_destroy(avatar->base));
  C_MULTIPLATFORM_FREE(avatar);
  return rc;
}

/** @brief md3_avatar_set_name function. */
ui_error_t md3_avatar_set_name(struct md3_avatar *avatar, const char *name) {
  const char *inits = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!avatar || !name) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_avatar_base_set_name(avatar->base, name);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  rc = ui_avatar_base_get_initials(avatar->base, &inits);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(avatar->name, sizeof(avatar->name), name, _TRUNCATE);
  strncpy_s(avatar->initials, sizeof(avatar->initials), inits, _TRUNCATE);
#else
  strncpy(avatar->name, name, sizeof(avatar->name) - 1);
  avatar->name[sizeof(avatar->name) - 1] = '\0';
  strncpy(avatar->initials, inits, sizeof(avatar->initials) - 1);
  avatar->initials[sizeof(avatar->initials) - 1] = 0;
#endif
  return UI_ERROR_NONE;
}

/** @brief md3_avatar_set_image_url function. */
ui_error_t md3_avatar_set_image_url(struct md3_avatar *avatar,
                                    const char *image_url) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!avatar || !image_url) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_avatar_base_set_image_url(avatar->base, image_url);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

#if defined(_MSC_VER)
  strncpy_s(avatar->image_url, sizeof(avatar->image_url), image_url, _TRUNCATE);
#else
  strncpy(avatar->image_url, image_url, sizeof(avatar->image_url) - 1);
  avatar->image_url[sizeof(avatar->image_url) - 1] = '\0';
#endif
  avatar->type = UI_AVATAR_TYPE_IMAGE;

  return UI_ERROR_NONE;
}

/** @brief md3_avatar_group_create function. */
ui_error_t md3_avatar_group_create(struct ui_engine *engine, int max_visible,
                                   struct md3_avatar_group **out_group) {
  struct md3_avatar_group *grp = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!engine || !out_group || max_visible < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  grp = (struct md3_avatar_group *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_avatar_group));
  if (!grp) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(grp, 0, sizeof(struct md3_avatar_group));

  rc = ui_avatar_group_base_create(&grp->base);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  grp->max_visible = max_visible;
  grp->avatar_count = 0;

  rc = ui_avatar_group_base_set_max_avatars(grp->base,
                                            (unsigned int)max_visible);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  *out_group = grp;
  grp = NULL;

cleanup:
  if (grp) {
    md3_avatar_group_destroy(grp);
  }
  return rc;
}

/** @brief md3_avatar_group_destroy function. */
ui_error_t md3_avatar_group_destroy(struct md3_avatar_group *group) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!group) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (group->base) {
    rc = ui_error_coalesce_destroy(rc,
                                   ui_avatar_group_base_destroy(group->base));
  }
  C_MULTIPLATFORM_FREE(group);
  return rc;
}

/** @brief md3_avatar_group_append function. */
ui_error_t md3_avatar_group_append(struct md3_avatar_group *group,
                                   struct md3_avatar *avatar) {
  ui_error_t rc = UI_ERROR_NONE;

  if (!group || !avatar || !avatar->base) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (group->avatar_count >=
      sizeof(group->avatars) / sizeof(group->avatars[0])) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = ui_avatar_group_base_append_avatar(group->base, avatar->base);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  group->avatars[group->avatar_count++] = avatar;

  return UI_ERROR_NONE;
}
