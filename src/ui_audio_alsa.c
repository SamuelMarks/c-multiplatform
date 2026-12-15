/**
 * @file ui_audio_alsa.c
 * @brief ALSA implementation for audio sink.
 */

/* clang-format off */
#include "ui_audio_sink.h"
#include "ui_error.h"
#include "ui_internal_mem.h"
#include "ui_types.h"

#if defined(__linux__) && !defined(__ANDROID__)
#include <dlfcn.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#endif
/* clang-format on */

#if defined(__linux__) && !defined(__ANDROID__)

/** @brief ALSA playback stream direction constant. */
#define SND_PCM_STREAM_PLAYBACK 0
/** @brief ALSA interleaved read/write access mode constant. */
#define SND_PCM_ACCESS_RW_INTERLEAVED 3
/** @brief ALSA signed 16-bit little-endian PCM format constant. */
#define SND_PCM_FORMAT_S16_LE 2
/** @brief ALSA signed 32-bit little-endian PCM format constant. */
#define SND_PCM_FORMAT_S32_LE 10
/** @brief ALSA 32-bit IEEE float little-endian PCM format constant. */
#define SND_PCM_FORMAT_FLOAT_LE 14

/** @brief Dynamically loaded ALSA libasound function table. */
struct ui_alsa_api {
  /** @brief Opens an ALSA PCM device. */
  int (*snd_pcm_open)(void **pcm, const char *name, int stream, int mode);
  /** @brief Allocates an ALSA hardware parameter container. */
  int (*snd_pcm_hw_params_malloc)(void **params);
  /** @brief Fills hardware parameter container with full configuration space.
   */
  int (*snd_pcm_hw_params_any)(void *pcm, void *params);
  /** @brief Restricts configuration space to a single access type. */
  int (*snd_pcm_hw_params_set_access)(void *pcm, void *params, int access);
  /** @brief Restricts configuration space to a single sample format. */
  int (*snd_pcm_hw_params_set_format)(void *pcm, void *params, int format);
  /** @brief Restricts configuration space to a rate nearest target. */
  int (*snd_pcm_hw_params_set_rate_near)(void *pcm, void *params,
                                         unsigned int *val, int *dir);
  /** @brief Restricts configuration space to a fixed channel count. */
  int (*snd_pcm_hw_params_set_channels)(void *pcm, void *params,
                                        unsigned int val);
  /** @brief Installs one PCM hardware configuration from space. */
  int (*snd_pcm_hw_params)(void *pcm, void *params);
  /** @brief Frees a previously allocated hardware parameter container. */
  void (*snd_pcm_hw_params_free)(void *params);
  /** @brief Prepares PCM for use. */
  int (*snd_pcm_prepare)(void *pcm);
  /** @brief Writes interleaved frames to a PCM. */
  long (*snd_pcm_writei)(void *pcm, const void *buffer, unsigned long size);
  /** @brief Recovers stream state from an error or suspend. */
  int (*snd_pcm_recover)(void *pcm, int err, int silent);
  /** @brief Obtains delay for a running PCM handle. */
  int (*snd_pcm_delay)(void *pcm, long *delayp);
  /** @brief Stops a PCM dropping pending frames. */
  int (*snd_pcm_drop)(void *pcm);
  /** @brief Closes a PCM handle. */
  int (*snd_pcm_close)(void *pcm);
  /** @brief Returns error message for an ALSA error code. */
  const char *(*snd_strerror)(int errnum);
};

static struct ui_alsa_api g_alsa = {0};
static int g_alsa_loaded = 0;
static void *g_alsa_handle = NULL;

/**
 * @brief Dynamically loads libasound symbols into the global ALSA dispatch
 * table.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNSUPPORTED if unavailable.
 */
ui_error_t ui_audio_alsa_load_api(void);
ui_error_t ui_audio_alsa_load_api(void) {
  if (g_alsa_loaded) {
    return UI_ERROR_NONE;
  }

  g_alsa_handle = dlopen("libasound.so.2", RTLD_LAZY);
  if (!g_alsa_handle) {
    g_alsa_handle = dlopen("libasound.so", RTLD_LAZY);
    if (!g_alsa_handle) {
      return UI_ERROR_UNSUPPORTED;
    }
  }

/** @brief Resolves a symbol from libasound or closes handle on failure. */
#define LOAD_SYM(name)                                                         \
  do {                                                                         \
    void *sym_ptr = dlsym(g_alsa_handle, #name);                               \
    memcpy(&g_alsa.name, &sym_ptr, sizeof(g_alsa.name));                       \
    if (!g_alsa.name) {                                                        \
      if (dlclose(g_alsa_handle) != 0) {                                       \
      }                                                                        \
      g_alsa_handle = NULL;                                                    \
      return UI_ERROR_UNSUPPORTED;                                             \
    }                                                                          \
  } while (0)

  LOAD_SYM(snd_pcm_open);
  LOAD_SYM(snd_pcm_hw_params_malloc);
  LOAD_SYM(snd_pcm_hw_params_any);
  LOAD_SYM(snd_pcm_hw_params_set_access);
  LOAD_SYM(snd_pcm_hw_params_set_format);
  LOAD_SYM(snd_pcm_hw_params_set_rate_near);
  LOAD_SYM(snd_pcm_hw_params_set_channels);
  LOAD_SYM(snd_pcm_hw_params);
  LOAD_SYM(snd_pcm_hw_params_free);
  LOAD_SYM(snd_pcm_prepare);
  LOAD_SYM(snd_pcm_writei);
  LOAD_SYM(snd_pcm_recover);
  LOAD_SYM(snd_pcm_delay);
  LOAD_SYM(snd_pcm_drop);
  LOAD_SYM(snd_pcm_close);
  LOAD_SYM(snd_strerror);

#undef LOAD_SYM

  g_alsa_loaded = 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Injects a mock ALSA API table for unit testing.
 * @param mock Mock API table, or NULL to clear mock state.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_audio_alsa_set_mock_api(const struct ui_alsa_api *mock);
ui_error_t ui_audio_alsa_set_mock_api(const struct ui_alsa_api *mock) {
  if (mock) {
    g_alsa = *mock;
    g_alsa_loaded = 1;
  } else {
    memset(&g_alsa, 0, sizeof(g_alsa));
    g_alsa_loaded = 0;
  }
  return UI_ERROR_NONE;
}

/** @brief ALSA audio sink instance state. */
struct ui_audio_sink {
  void *pcm;       /**< Opaque ALSA snd_pcm_t handle. */
  int frame_size;  /**< Bytes per interleaved audio frame. */
  int sample_rate; /**< Configured sample rate in Hz. */
};

/**
 * @brief Creates and configures an ALSA PCM playback sink.
 * @param backend Audio sink backend instance.
 * @param config Desired audio sink configuration.
 * @param out_sink Output pointer receiving the created sink.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t alsa_create_sink(struct ui_audio_sink_backend *backend,
                                   const struct ui_audio_sink_config *config,
                                   struct ui_audio_sink **out_sink) {
  struct ui_audio_sink *sink = NULL;
  void *hwparams = NULL;
  int err;
  unsigned int rate;
  int format;
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !config || !out_sink || config->channels <= 0 ||
      config->sample_rate <= 0 || config->frame_size <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_audio_alsa_load_api();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  sink = (struct ui_audio_sink *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_audio_sink));
  if (!sink) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  sink->pcm = NULL;
  sink->frame_size = config->frame_size;
  sink->sample_rate = config->sample_rate;

  err = g_alsa.snd_pcm_open(&sink->pcm, "default", SND_PCM_STREAM_PLAYBACK, 0);
  if (err < 0 || !sink->pcm) {
    sink->pcm = NULL;
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  err = g_alsa.snd_pcm_hw_params_malloc(&hwparams);
  if (err < 0 || !hwparams) {
    hwparams = NULL;
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  err = g_alsa.snd_pcm_hw_params_any(sink->pcm, hwparams);
  if (err < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  err = g_alsa.snd_pcm_hw_params_set_access(sink->pcm, hwparams,
                                            SND_PCM_ACCESS_RW_INTERLEAVED);
  if (err < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  if (config->frame_size == config->channels * 2) {
    format = SND_PCM_FORMAT_S16_LE;
  } else if (config->frame_size == config->channels * 4) {
    format = SND_PCM_FORMAT_FLOAT_LE;
  } else {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  err = g_alsa.snd_pcm_hw_params_set_format(sink->pcm, hwparams, format);
  if (err < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  rate = (unsigned int)config->sample_rate;
  err = g_alsa.snd_pcm_hw_params_set_rate_near(sink->pcm, hwparams, &rate, 0);
  if (err < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  err = g_alsa.snd_pcm_hw_params_set_channels(sink->pcm, hwparams,
                                              (unsigned int)config->channels);
  if (err < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  err = g_alsa.snd_pcm_hw_params(sink->pcm, hwparams);
  if (err < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  *out_sink = sink;
  sink = NULL;

cleanup:
  if (hwparams) {
    g_alsa.snd_pcm_hw_params_free(hwparams);
  }
  if (sink) {
    if (sink->pcm) {
      g_alsa.snd_pcm_close(sink->pcm);
    }
    C_MULTIPLATFORM_FREE(sink);
  }
  return rc;
}

/**
 * @brief Destroys an ALSA audio sink and closes its PCM device.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t alsa_destroy_sink(struct ui_audio_sink_backend *backend,
                                    struct ui_audio_sink *sink) {
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (sink->pcm) {
    g_alsa.snd_pcm_drop(sink->pcm);
    g_alsa.snd_pcm_close(sink->pcm);
  }
  C_MULTIPLATFORM_FREE(sink);
  return UI_ERROR_NONE;
}

/**
 * @brief Writes interleaved audio frames to an ALSA PCM sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @param frames Interleaved audio sample buffer.
 * @param num_frames Number of frames to write.
 * @param out_frames_written Output receiving number of frames written.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t alsa_write_frames(struct ui_audio_sink_backend *backend,
                                    struct ui_audio_sink *sink,
                                    const void *frames, int num_frames,
                                    int *out_frames_written) {
  long res;
  if (!backend || !sink || !frames || !out_frames_written || num_frames < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  res = g_alsa.snd_pcm_writei(sink->pcm, frames, (unsigned long)num_frames);
  if (res == -32) { /* -EPIPE */
    res = g_alsa.snd_pcm_recover(sink->pcm, (int)res, 1);
    if (res >= 0) {
      res = g_alsa.snd_pcm_writei(sink->pcm, frames, (unsigned long)num_frames);
    }
  }

  if (res < 0) {
    *out_frames_written = 0;
    return UI_ERROR_IO_FAILED;
  }

  *out_frames_written = (int)res;
  return UI_ERROR_NONE;
}

/**
 * @brief Queries current playback delay in microseconds from ALSA.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @param out_delay_us Output pointer receiving playback delay.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t alsa_get_delay(struct ui_audio_sink_backend *backend,
                                 struct ui_audio_sink *sink,
                                 ui_int64 *out_delay_us) {
  long delay_frames = 0;
  int err;
  if (!backend || !sink || !out_delay_us) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = g_alsa.snd_pcm_delay(sink->pcm, &delay_frames);
  if (err < 0) {
    return UI_ERROR_IO_FAILED;
  }

  if (delay_frames < 0) {
    delay_frames = 0;
  }

  if (sink->sample_rate > 0) {
    *out_delay_us = (ui_int64)delay_frames * 1000000 / sink->sample_rate;
  } else {
    *out_delay_us = 0;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Prepares/starts playback on an ALSA audio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t alsa_start(struct ui_audio_sink_backend *backend,
                             struct ui_audio_sink *sink) {
  int err;
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = g_alsa.snd_pcm_prepare(sink->pcm);
  if (err < 0) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Stops playback on an ALSA audio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t alsa_stop(struct ui_audio_sink_backend *backend,
                            struct ui_audio_sink *sink) {
  int err;
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = g_alsa.snd_pcm_drop(sink->pcm);
  if (err < 0) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Populates the ALSA audio sink backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_audio_sink_alsa_get_backend(struct ui_audio_sink_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_sink = alsa_create_sink;
  out_backend->destroy_sink = alsa_destroy_sink;
  out_backend->write_frames = alsa_write_frames;
  out_backend->get_delay = alsa_get_delay;
  out_backend->start = alsa_start;
  out_backend->stop = alsa_stop;
  out_backend->user_data = NULL;

  return UI_ERROR_NONE;
}

/**
 * @brief Populates the default Linux audio sink backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_audio_sink_get_default_backend(struct ui_audio_sink_backend *out_backend) {
  return ui_audio_sink_alsa_get_backend(out_backend);
}

#else

/** @brief ui_audio_sink_alsa_get_backend function. */
ui_error_t
ui_audio_sink_alsa_get_backend(struct ui_audio_sink_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_sink = NULL;
  out_backend->destroy_sink = NULL;
  out_backend->write_frames = NULL;
  out_backend->get_delay = NULL;
  out_backend->start = NULL;
  out_backend->stop = NULL;
  out_backend->user_data = NULL;

  return UI_ERROR_UNSUPPORTED;
}

#endif /* defined(__linux__) && !defined(__ANDROID__) */
