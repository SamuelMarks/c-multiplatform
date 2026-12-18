/**
 * @file md3_video_player.h
 * @brief Material 3 Media Video Player component wrapping ui_video_player_base.
 */

#ifndef MATERIAL3_MD3_VIDEO_PLAYER_H
#define MATERIAL3_MD3_VIDEO_PLAYER_H

/* clang-format off */
#include "ui_component.h"
#include "ui_error.h"
#include "ui_types.h"
#include "ui_video_player_base.h"
#include <stddef.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct ui_engine;

/* ========================================================================= */
/* md3_video_player                                                          */
/* ========================================================================= */

/**
 * @struct md3_video_player
 * @brief Material 3 Video Player component wrapping ui_video_player_base.
 */
struct md3_video_player {
  struct ui_video_player_base base; /**< base field. */
  struct ui_component comp;         /**< comp field. */
  float playback_speed;             /**< playback_speed field. */
  int is_expressive;                /**< is_expressive field. */
};

/**
 * @brief Creates a Material 3 Video Player.
 *
 * @param engine Pointer to ui_engine instance.
 * @param out_player Pointer to receive allocated video player.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_video_player_create(
    struct ui_engine *engine, struct md3_video_player **out_player);

/**
 * @brief Destroys a Material 3 Video Player.
 *
 * @param player Video player instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_destroy(struct md3_video_player *player);

/**
 * @brief Starts video playback.
 *
 * @param player Video player instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_play(struct md3_video_player *player);

/**
 * @brief Pauses video playback.
 *
 * @param player Video player instance.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_pause(struct md3_video_player *player);

/**
 * @brief Seeks to an exact playback position in seconds.
 *
 * @param player Video player instance.
 * @param time_seconds Target timestamp in seconds.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_seek(struct md3_video_player *player, float time_seconds);

/**
 * @brief Sets playback volume level (0.0 to 1.0).
 *
 * @param player Video player instance.
 * @param volume Volume level.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_set_volume(struct md3_video_player *player, float volume);

/**
 * @brief Sets playback speed rate multiplier (0.5x, 1.0x, 1.5x, 2.0x).
 *
 * @param player Video player instance.
 * @param speed Playback speed multiplier.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_video_player_set_playback_speed(
    struct md3_video_player *player, float speed);

/**
 * @brief Sets fullscreen display mode.
 *
 * @param player Video player instance.
 * @param fullscreen 1 for fullscreen, 0 for inline.
 * @return UI_ERROR_NONE on success, or an error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t md3_video_player_set_fullscreen(
    struct md3_video_player *player, int fullscreen);

/**
 * @brief Asserts LTR playback transport direction invariant (no RTL mirroring).
 *
 * @param player Video player instance.
 * @param out_is_ltr Pointer to receive 1 indicating strictly LTR transport.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_get_playback_direction(const struct md3_video_player *player,
                                        int *out_is_ltr);

/**
 * @brief Enables or disables Expressive elastic scrubber animations.
 *
 * @param player Video player instance.
 * @param enabled 1 to enable Expressive features, 0 to disable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
md3_video_player_set_expressive(struct md3_video_player *player, int enabled);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MATERIAL3_MD3_VIDEO_PLAYER_H */
