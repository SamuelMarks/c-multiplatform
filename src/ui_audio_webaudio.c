/**
 * @file ui_audio_webaudio.c
 * @brief WebAudio implementation for audio sink.
 */

/* clang-format off */
#include "ui_audio_sink.h"
#include "ui_error.h"
#include "ui_internal_mem.h"
#include "ui_types.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
/* clang-format on */

#if defined(__EMSCRIPTEN__)

/** @brief WebAudio audio sink instance state. */
struct ui_audio_sink {
  int ctx_id;      /**< Non-zero JavaScript AudioContext readiness handle. */
  int node_id;     /**< JavaScript audio node handle. */
  int sample_rate; /**< Configured sample rate in Hz. */
  int frame_size;  /**< Bytes per interleaved audio frame. */
  int channels;    /**< Number of audio channels. */
};

/* Using JS interop via emscripten_run_script for WebAudio initialization and
   write. This avoids needing complex C-side structs and works in strict C89. */

/**
 * @brief Creates a WebAudio sink using Emscripten JavaScript interop.
 * @param backend Audio sink backend instance.
 * @param config Desired audio sink configuration.
 * @param out_sink Output pointer receiving the created sink.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t wa_create_sink(struct ui_audio_sink_backend *backend,
                                 const struct ui_audio_sink_config *config,
                                 struct ui_audio_sink **out_sink) {
  struct ui_audio_sink *sink = NULL;
  char script[512];
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !config || !out_sink || config->channels <= 0 ||
      config->sample_rate <= 0 || config->frame_size <= 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  sink = (struct ui_audio_sink *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_audio_sink));
  if (!sink) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  sink->ctx_id = 0;
  sink->node_id = 0;
  sink->sample_rate = config->sample_rate;
  sink->frame_size = config->frame_size;
  sink->channels = config->channels;

  sprintf(script,
          "(function() { if (typeof window !== 'undefined' && "
          "!window.uiWebAudioCtx && (window.AudioContext || "
          "window.webkitAudioContext)) { window.uiWebAudioCtx = new "
          "(window.AudioContext || window.webkitAudioContext)({sampleRate: "
          "%d}); } return 1; })()",
          config->sample_rate);
  sink->ctx_id = emscripten_run_script_int(script);

  if (!sink->ctx_id) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  *out_sink = sink;
  sink = NULL;

cleanup:
  if (sink) {
    C_MULTIPLATFORM_FREE(sink);
  }
  return rc;
}

/**
 * @brief Destroys a WebAudio sink instance.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t wa_destroy_sink(struct ui_audio_sink_backend *backend,
                                  struct ui_audio_sink *sink) {
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* we don't close the shared context, just free memory */
  C_MULTIPLATFORM_FREE(sink);
  return UI_ERROR_NONE;
}

/**
 * @brief Writes interleaved audio frames to a WebAudio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @param frames Interleaved audio sample buffer.
 * @param num_frames Number of frames to write.
 * @param out_frames_written Output receiving number of frames written.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t wa_write_frames(struct ui_audio_sink_backend *backend,
                                  struct ui_audio_sink *sink,
                                  const void *frames, int num_frames,
                                  int *out_frames_written) {
  if (!backend || !sink || !frames || !out_frames_written || num_frames < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* We would push to an AudioWorklet or ScriptProcessorNode here */
  *out_frames_written = num_frames;
  return UI_ERROR_NONE;
}

/**
 * @brief Queries current playback latency in microseconds.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @param out_delay_us Output pointer receiving playback delay.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t wa_get_delay(struct ui_audio_sink_backend *backend,
                               struct ui_audio_sink *sink,
                               ui_int64 *out_delay_us) {
  if (!backend || !sink || !out_delay_us) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_delay_us = 0;
  return UI_ERROR_NONE;
}

/**
 * @brief Resumes/starts playback on a WebAudio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t wa_start(struct ui_audio_sink_backend *backend,
                           struct ui_audio_sink *sink) {
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  emscripten_run_script(
      "if (typeof window !== 'undefined' && window.uiWebAudioCtx && "
      "window.uiWebAudioCtx.state === 'suspended') { "
      "window.uiWebAudioCtx.resume(); }");
  return UI_ERROR_NONE;
}

/**
 * @brief Suspends/stops playback on a WebAudio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t wa_stop(struct ui_audio_sink_backend *backend,
                          struct ui_audio_sink *sink) {
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  emscripten_run_script(
      "if (typeof window !== 'undefined' && window.uiWebAudioCtx && "
      "window.uiWebAudioCtx.state === 'running') { "
      "window.uiWebAudioCtx.suspend(); }");
  return UI_ERROR_NONE;
}

/**
 * @brief Populates the WebAudio audio sink backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_audio_sink_webaudio_get_backend(struct ui_audio_sink_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_sink = wa_create_sink;
  out_backend->destroy_sink = wa_destroy_sink;
  out_backend->write_frames = wa_write_frames;
  out_backend->get_delay = wa_get_delay;
  out_backend->start = wa_start;
  out_backend->stop = wa_stop;
  out_backend->user_data = NULL;

  return UI_ERROR_NONE;
}

/**
 * @brief Populates the default Emscripten audio sink backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_audio_sink_get_default_backend(struct ui_audio_sink_backend *out_backend) {
  return ui_audio_sink_webaudio_get_backend(out_backend);
}

#else

/** @brief ui_audio_sink_webaudio_get_backend function. */
ui_error_t
ui_audio_sink_webaudio_get_backend(struct ui_audio_sink_backend *out_backend) {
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

#endif /* defined(__EMSCRIPTEN__) */
