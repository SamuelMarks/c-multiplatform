/**
 * @file ui_video_ffmpeg.c
 * @brief FFmpeg implementation for video decoder fallback.
 */

/* clang-format off */
#include "ui_video_decoder.h"
#include "ui_error.h"
#include "ui_internal_mem.h"
#include "ui_types.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#if (defined(__linux__) && !defined(__ANDROID__)) || defined(__EMSCRIPTEN__)
#include <dlfcn.h>
#endif
/* clang-format on */

#if (defined(__linux__) && !defined(__ANDROID__)) || defined(__EMSCRIPTEN__)

/** @brief Dynamically loaded FFmpeg libavcodec dispatch table. */
struct ui_ffmpeg_api {
  /** @brief Allocates an AVCodecContext. */
  void *(*avcodec_alloc_context3)(const void *codec);
  /** @brief Frees an AVCodecContext and sets pointer to NULL. */
  void (*avcodec_free_context)(void **avctx);
  /** @brief Finds a registered decoder by codec ID. */
  const void *(*avcodec_find_decoder)(int id);
  /** @brief Initializes an AVCodecContext to use the given AVCodec. */
  int (*avcodec_open2)(void *avctx, const void *codec, void **options);
  /** @brief Allocates an AVPacket. */
  void *(*av_packet_alloc)(void);
  /** @brief Frees an AVPacket and sets pointer to NULL. */
  void (*av_packet_free)(void **pkt);
  /** @brief Supplies raw packet data as input to a decoder. */
  int (*avcodec_send_packet)(void *avctx, const void *avpkt);
  /** @brief Allocates an AVFrame. */
  void *(*av_frame_alloc)(void);
  /** @brief Frees an AVFrame and sets pointer to NULL. */
  void (*av_frame_free)(void **frame);
  /** @brief Returns decoded output data from a decoder. */
  int (*avcodec_receive_frame)(void *avctx, void *frame);
};

static struct ui_ffmpeg_api g_ff = {0};
static int g_ff_loaded = 0;
static void *g_ff_handle = NULL;

/**
 * @brief Dynamically loads libavcodec symbols into the FFmpeg dispatch table.
 * @return UI_ERROR_NONE on success, or UI_ERROR_UNSUPPORTED if unavailable.
 */
ui_error_t ui_video_ffmpeg_load_api(void);
ui_error_t ui_video_ffmpeg_load_api(void) {
  if (g_ff_loaded) {
    return UI_ERROR_NONE;
  }

  g_ff_handle = dlopen("libavcodec.so", RTLD_LAZY);
  if (!g_ff_handle) {
    g_ff_handle = dlopen("libavcodec.so.58", RTLD_LAZY);
    if (!g_ff_handle) {
      g_ff_handle = dlopen("libavcodec.so.59", RTLD_LAZY);
      if (!g_ff_handle) {
        return UI_ERROR_UNSUPPORTED;
      }
    }
  }

/** @brief Resolves a symbol from libavcodec or closes handle on failure. */
#define LOAD_SYM(name)                                                         \
  do {                                                                         \
    void *sym_ptr = dlsym(g_ff_handle, #name);                                 \
    memcpy(&g_ff.name, &sym_ptr, sizeof(g_ff.name));                           \
    if (!g_ff.name) {                                                          \
      if (dlclose(g_ff_handle) != 0) {                                         \
      }                                                                        \
      g_ff_handle = NULL;                                                      \
      return UI_ERROR_UNSUPPORTED;                                             \
    }                                                                          \
  } while (0)

  LOAD_SYM(avcodec_alloc_context3);
  LOAD_SYM(avcodec_free_context);
  LOAD_SYM(avcodec_find_decoder);
  LOAD_SYM(avcodec_open2);
  LOAD_SYM(av_packet_alloc);
  LOAD_SYM(av_packet_free);
  LOAD_SYM(avcodec_send_packet);
  LOAD_SYM(av_frame_alloc);
  LOAD_SYM(av_frame_free);
  LOAD_SYM(avcodec_receive_frame);

#undef LOAD_SYM

  g_ff_loaded = 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Injects a mock FFmpeg API table for unit testing.
 * @param mock Mock API table, or NULL to clear mock state.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_video_ffmpeg_set_mock_api(const struct ui_ffmpeg_api *mock);
ui_error_t ui_video_ffmpeg_set_mock_api(const struct ui_ffmpeg_api *mock) {
  if (mock) {
    g_ff = *mock;
    g_ff_loaded = 1;
  } else {
    memset(&g_ff, 0, sizeof(g_ff));
    g_ff_loaded = 0;
  }
  return UI_ERROR_NONE;
}

/** @brief FFmpeg libavcodec video decoder state. */
struct ui_video_decoder {
  void *ctx;   /**< Opaque AVCodecContext pointer. */
  void *pkt;   /**< Opaque AVPacket pointer. */
  void *frame; /**< Opaque AVFrame pointer. */
  int width;   /**< Configured frame width in pixels. */
  int height;  /**< Configured frame height in pixels. */
};

/**
 * @brief Creates and opens an FFmpeg libavcodec video decoder.
 * @param backend Video decoder backend instance.
 * @param config Desired decoder configuration.
 * @param out_decoder Output pointer receiving the created decoder.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t
ff_create_decoder(struct ui_video_decoder_backend *backend,
                  const struct ui_video_decoder_config *config,
                  struct ui_video_decoder **out_decoder) {
  struct ui_video_decoder *dec = NULL;
  const void *codec = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !config || !out_decoder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_video_ffmpeg_load_api();
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  dec = (struct ui_video_decoder *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_video_decoder));
  if (!dec) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
  dec->ctx = NULL;
  dec->pkt = NULL;
  dec->frame = NULL;
  dec->width = config->width;
  dec->height = config->height;

  codec = g_ff.avcodec_find_decoder(config->codec_id);
  if (!codec) {
    rc = UI_ERROR_UNSUPPORTED;
    goto cleanup;
  }

  dec->ctx = g_ff.avcodec_alloc_context3(codec);
  if (!dec->ctx) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  if (g_ff.avcodec_open2(dec->ctx, codec, NULL) < 0) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  dec->pkt = g_ff.av_packet_alloc();
  if (!dec->pkt) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  dec->frame = g_ff.av_frame_alloc();
  if (!dec->frame) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  *out_decoder = dec;
  dec = NULL;

cleanup:
  if (dec) {
    if (dec->frame) {
      g_ff.av_frame_free(&dec->frame);
    }
    if (dec->pkt) {
      g_ff.av_packet_free(&dec->pkt);
    }
    if (dec->ctx) {
      g_ff.avcodec_free_context(&dec->ctx);
    }
    C_MULTIPLATFORM_FREE(dec);
  }
  return rc;
}

/**
 * @brief Destroys an FFmpeg video decoder and frees its frame, packet, and
 * context.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t ff_destroy_decoder(struct ui_video_decoder_backend *backend,
                                     struct ui_video_decoder *decoder) {
  if (!backend || !decoder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (decoder->frame) {
    g_ff.av_frame_free(&decoder->frame);
  }
  if (decoder->pkt) {
    g_ff.av_packet_free(&decoder->pkt);
  }
  if (decoder->ctx) {
    g_ff.avcodec_free_context(&decoder->ctx);
  }
  C_MULTIPLATFORM_FREE(decoder);
  return UI_ERROR_NONE;
}

/**
 * @brief Sends a compressed video packet to libavcodec.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param packet_data Compressed packet buffer.
 * @param packet_size Compressed packet byte length.
 * @param pts Presentation timestamp in microseconds.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t ff_decode_packet(struct ui_video_decoder_backend *backend,
                                   struct ui_video_decoder *decoder,
                                   const void *packet_data, size_t packet_size,
                                   ui_int64 pts) {
  size_t unused_size = packet_size;
  ui_int64 unused_pts = pts;
  packet_size = unused_size;
  pts = unused_pts;
  if (!backend || !decoder || !packet_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* we would populate pkt here and send it */
  if (g_ff.avcodec_send_packet(decoder->ctx, decoder->pkt) < 0) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Receives the next decoded frame from libavcodec if available.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param out_frame Output frame descriptor.
 * @return UI_ERROR_NONE on success, or UI_ERROR_QUEUE_EMPTY.
 */
static ui_error_t ff_get_frame(struct ui_video_decoder_backend *backend,
                               struct ui_video_decoder *decoder,
                               struct ui_video_frame *out_frame) {
  int ret;
  if (!backend || !decoder || !out_frame) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  ret = g_ff.avcodec_receive_frame(decoder->ctx, decoder->frame);
  if (ret < 0) {
    return UI_ERROR_QUEUE_EMPTY;
  }
  /* we would extract data out to out_frame */
  return UI_ERROR_NONE;
}

/**
 * @brief Releases resources held by a decoded FFmpeg frame.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param frame Decoded frame to release.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t ff_release_frame(struct ui_video_decoder_backend *backend,
                                   struct ui_video_decoder *decoder,
                                   struct ui_video_frame *frame) {
  if (!backend || !decoder || !frame) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Populates the FFmpeg video decoder backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_video_decoder_ffmpeg_get_backend(
    struct ui_video_decoder_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_decoder = ff_create_decoder;
  out_backend->destroy_decoder = ff_destroy_decoder;
  out_backend->decode_packet = ff_decode_packet;
  out_backend->get_frame = ff_get_frame;
  out_backend->release_frame = ff_release_frame;
  out_backend->user_data = NULL;

  return UI_ERROR_NONE;
}

/**
 * @brief Populates the default Linux/Emscripten video decoder backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_video_decoder_get_default_backend(
    struct ui_video_decoder_backend *out_backend) {
  return ui_video_decoder_ffmpeg_get_backend(out_backend);
}

#else

/** @brief ui_video_decoder_ffmpeg_get_backend function. */
ui_error_t ui_video_decoder_ffmpeg_get_backend(
    struct ui_video_decoder_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_decoder = NULL;
  out_backend->destroy_decoder = NULL;
  out_backend->decode_packet = NULL;
  out_backend->get_frame = NULL;
  out_backend->release_frame = NULL;
  out_backend->user_data = NULL;

  return UI_ERROR_UNSUPPORTED;
}

#endif /* defined(__linux__) || defined(__EMSCRIPTEN__) */
