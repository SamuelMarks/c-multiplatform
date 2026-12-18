/**
 * @file md3_avatar.h
 * @brief Material 3 Avatar and Avatar Group components wrapping ui_avatar_base
 * and ui_avatar_group_base.
 */

#ifndef MATERIAL3_MD3_AVATAR_H
#define MATERIAL3_MD3_AVATAR_H

/* clang-format off */
#include "ui_avatar_base.h"
#include "ui_avatar_group_base.h"
#include "ui_error.h"
#include "ui_types.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_avatar & md3_avatar_group                                             */
/* ========================================================================= */

/**
 * @struct md3_avatar
 * @brief Material 3 Avatar component.
 */
struct md3_avatar {
  struct ui_avatar_base *base; /**< base field. */
  enum ui_avatar_type type;    /**< type field. */
  float size_dp;               /**< size_dp field. */
  char name[64];               /**< name[64] field. */
  char initials[8];            /**< initials[8] field. */
  char image_url[256];         /**< image_url[256] field. */
};

/**
 * @struct md3_avatar_group
 * @brief Material 3 Avatar Group container.
 */
struct md3_avatar_group {
  struct ui_avatar_group_base *base; /**< base field. */
  int max_visible;                   /**< max_visible field. */
  struct md3_avatar *avatars[32];    /**< avatars[32] field. */
  size_t avatar_count;               /**< avatar_count field. */
};

/**
 * @brief Creates a Material 3 Avatar component.
 *
 * @param engine The UI engine context.
 * @param type Initial avatar display type.
 * @param out_avatar Pointer to receive the allocated avatar.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_avatar_create(struct ui_engine *engine, enum ui_avatar_type type,
                  struct md3_avatar **out_avatar);

/**
 * @brief Destroys a Material 3 Avatar component.
 *
 * @param avatar The avatar to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_avatar_destroy(struct md3_avatar *avatar);

/**
 * @brief Sets person name on avatar to generate initials.
 *
 * @param avatar The avatar.
 * @param name Full person name.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_avatar_set_name(struct md3_avatar *avatar, const char *name);

/**
 * @brief Sets image URL on avatar.
 *
 * @param avatar The avatar.
 * @param image_url Image resource URL.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_avatar_set_image_url(struct md3_avatar *avatar, const char *image_url);

/**
 * @brief Creates a Material 3 Avatar Group.
 *
 * @param engine The UI engine context.
 * @param max_visible Max number of avatars before "+N" overflow badge.
 * @param out_group Pointer to receive the allocated avatar group.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_avatar_group_create(struct ui_engine *engine, int max_visible,
                        struct md3_avatar_group **out_group);

/**
 * @brief Destroys a Material 3 Avatar Group.
 *
 * @param group The avatar group to destroy.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_avatar_group_destroy(struct md3_avatar_group *group);

/**
 * @brief Appends an avatar into the avatar group.
 *
 * @param group The avatar group.
 * @param avatar The avatar to append.
 * @return UI_ERROR_NONE on success.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_avatar_group_append(
    struct md3_avatar_group *group, struct md3_avatar *avatar);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_AVATAR_H */
