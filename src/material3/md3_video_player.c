/**
 * @file md3_video_player.c
 * @brief Implementation of Material 3 Media Video Player component wrapping
 * ui_video_player_base.
 */

/* clang-format off */
#include "material3/md3_video_player.h"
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
 * @brief Mock for ui_video_player_base_init.
 * @param b Video player base pointer.
 * @param c Component pointer.
 * @param u URL or path string.
 * @return ui_error_t result code.
 */
static ui_error_t mock_video_player_base_init(struct ui_video_player_base *b,
                                              struct ui_component *c,
                                              struct ui_av_sync *u) {
  if (g_md3_media_workspace_mock_fail == 13) {
    return UI_ERROR_UNKNOWN;
  }
  return ui_video_player_base_init(b, c, u);
}
/** @cond */
#undef ui_video_player_base_init
#define ui_video_player_base_init mock_video_player_base_init
/** @endcond */
#endif /* UI_TEST_MOCK_ALLOC */

/* ========================================================================= */
/* md3_video_player                                                          */
/* ========================================================================= */

/** @brief md3_video_player_create function. */
ui_error_t md3_video_player_create(struct ui_engine *engine,
                                   struct md3_video_player **out_player) {
  struct md3_video_player *vp;
  ui_error_t rc;

  if (engine == NULL || out_player == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  vp = (struct md3_video_player *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct md3_video_player));
  if (vp == NULL) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(vp, 0, sizeof(struct md3_video_player));

  rc = ui_video_player_base_init(&vp->base, &vp->comp, NULL);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(vp);
    return rc;
  }

  vp->playback_speed = 1.0f;
  vp->is_expressive = 0;

  *out_player = vp;
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_destroy function. */
ui_error_t md3_video_player_destroy(struct md3_video_player *player) {
  if (player == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(player);
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_play function. */
ui_error_t md3_video_player_play(struct md3_video_player *player) {
  if (player == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  player->base.is_playing = 1;
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_pause function. */
ui_error_t md3_video_player_pause(struct md3_video_player *player) {
  if (player == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  player->base.is_playing = 0;
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_seek function. */
ui_error_t md3_video_player_seek(struct md3_video_player *player,
                                 float time_seconds) {
  if (player == NULL || time_seconds < 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_video_player_base_seek(&player->base, time_seconds);
}

/** @brief md3_video_player_set_volume function. */
ui_error_t md3_video_player_set_volume(struct md3_video_player *player,
                                       float volume) {
  if (player == NULL || volume < 0.0f || volume > 1.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_video_player_base_set_volume(&player->base, volume);
}

/** @brief md3_video_player_set_playback_speed function. */
ui_error_t md3_video_player_set_playback_speed(struct md3_video_player *player,
                                               float speed) {
  if (player == NULL || speed <= 0.0f) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  player->playback_speed = speed;
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_set_fullscreen function. */
ui_error_t md3_video_player_set_fullscreen(struct md3_video_player *player,
                                           int fullscreen) {
  if (player == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  player->base.is_fullscreen = fullscreen ? 1 : 0;
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_get_playback_direction function. */
ui_error_t
md3_video_player_get_playback_direction(const struct md3_video_player *player,
                                        int *out_is_ltr) {
  if (player == NULL || out_is_ltr == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_is_ltr = 1;
  return UI_ERROR_NONE;
}

/** @brief md3_video_player_set_expressive function. */
ui_error_t md3_video_player_set_expressive(struct md3_video_player *player,
                                           int enabled) {
  if (player == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  player->is_expressive = enabled ? 1 : 0;
  return UI_ERROR_NONE;
}
