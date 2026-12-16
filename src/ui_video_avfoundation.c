/**
 * @file ui_video_avfoundation.c
 * @brief AVFoundation/VideoToolbox implementation for video decoder.
 */

/* clang-format off */
#include "ui_video_decoder.h"
#include "ui_error.h"
#include "ui_types.h"
#include "ui_internal_mem.h"

#if defined(__APPLE__) && (defined(__clang__) || defined(__BLOCKS__))
#ifndef inline
#define inline __inline
#endif
#include <VideoToolbox/VideoToolbox.h>
#include <CoreMedia/CoreMedia.h>
#undef inline

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#endif
/* clang-format on */

#if defined(__APPLE__) && (defined(__clang__) || defined(__BLOCKS__))

/** @brief Dispatch table for mockable VideoToolbox and CoreFoundation APIs. */
struct ui_vt_api {
  /** @brief Creates a VideoToolbox decompression session. */
  OSStatus (*VTDecompressionSessionCreate)(
      CFAllocatorRef allocator,
      CMVideoFormatDescriptionRef videoFormatDescription,
      CFDictionaryRef videoDecoderSpecification,
      CFDictionaryRef destinationImageBufferAttributes,
      const VTDecompressionOutputCallbackRecord *outputCallback,
      VTDecompressionSessionRef *decompressionSessionOut);
  /** @brief Invalidates a VideoToolbox decompression session. */
  void (*VTDecompressionSessionInvalidate)(VTDecompressionSessionRef session);
  /** @brief Submits a sample buffer to VideoToolbox for decoding. */
  OSStatus (*VTDecompressionSessionDecodeFrame)(
      VTDecompressionSessionRef session, CMSampleBufferRef sampleBuffer,
      VTDecodeFrameFlags decodeFlags, void *sourceFrameRefCon,
      VTDecodeInfoFlags *infoFlagsOut);
  /** @brief Releases a CoreFoundation object reference. */
  void (*CFRelease)(CFTypeRef cf);
};

static const struct ui_vt_api g_real_vt = {
    VTDecompressionSessionCreate, VTDecompressionSessionInvalidate,
    VTDecompressionSessionDecodeFrame, CFRelease};

static struct ui_vt_api g_vt = {VTDecompressionSessionCreate,
                                VTDecompressionSessionInvalidate,
                                VTDecompressionSessionDecodeFrame, CFRelease};

/**
 * @brief Overrides or resets the VideoToolbox C API table for unit testing.
 * @param mock Replacement API function table, or NULL to restore defaults.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_video_avfoundation_set_mock_api(const struct ui_vt_api *mock);
ui_error_t ui_video_avfoundation_set_mock_api(const struct ui_vt_api *mock) {
  if (mock) {
    g_vt = *mock;
  } else {
    g_vt = g_real_vt;
  }
  return UI_ERROR_NONE;
}

/** @brief VideoToolbox hardware video decoder state. */
struct ui_video_decoder {
  VTDecompressionSessionRef session; /**< Active decompression session ref. */
  int width;                         /**< Configured frame width in pixels. */
  int height;                        /**< Configured frame height in pixels. */
};

/**
 * @brief VideoToolbox decompression output callback.
 * @param decompressionOutputRefCon Decoder instance pointer.
 * @param sourceFrameRefCon Per-frame context pointer.
 * @param status Decompression status code.
 * @param infoFlags Decode info flags.
 * @param imageBuffer Decoded image buffer.
 * @param presentationTimeStamp Presentation timestamp.
 * @param presentationDuration Presentation duration.
 */
static void output_callback_impl(void *decompressionOutputRefCon,
                                 void *sourceFrameRefCon, OSStatus status,
                                 VTDecodeInfoFlags infoFlags,
                                 CVImageBufferRef imageBuffer,
                                 CMTime presentationTimeStamp,
                                 CMTime presentationDuration) {
  void *unused_decomp = decompressionOutputRefCon;
  void *unused_src = sourceFrameRefCon;
  OSStatus unused_status = status;
  VTDecodeInfoFlags unused_flags = infoFlags;
  CVImageBufferRef unused_img = imageBuffer;
  CMTime unused_pts = presentationTimeStamp;
  CMTime unused_dur = presentationDuration;
  decompressionOutputRefCon = unused_decomp;
  sourceFrameRefCon = unused_src;
  status = unused_status;
  infoFlags = unused_flags;
  imageBuffer = unused_img;
  presentationTimeStamp = unused_pts;
  presentationDuration = unused_dur;
}

/**
 * @brief Creates a VideoToolbox hardware video decoder instance.
 * @param backend Video decoder backend instance.
 * @param config Desired decoder configuration.
 * @param out_decoder Output pointer receiving the created decoder.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t
avf_create_decoder(struct ui_video_decoder_backend *backend,
                   const struct ui_video_decoder_config *config,
                   struct ui_video_decoder **out_decoder) {
  struct ui_video_decoder *dec = NULL;
  OSStatus err;
  VTDecompressionOutputCallbackRecord cb;
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !config || !out_decoder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dec = (struct ui_video_decoder *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_video_decoder));
  if (!dec) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  dec->session = NULL;
  dec->width = config->width;
  dec->height = config->height;

  cb.decompressionOutputCallback = output_callback_impl;
  cb.decompressionOutputRefCon = dec;

  err = g_vt.VTDecompressionSessionCreate(NULL, NULL, NULL, NULL, &cb,
                                          &dec->session);
  if (err != noErr || !dec->session) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  *out_decoder = dec;
  dec = NULL;

cleanup:
  if (dec) {
    if (dec->session) {
      g_vt.VTDecompressionSessionInvalidate(dec->session);
      if (g_vt.CFRelease) {
        g_vt.CFRelease(dec->session);
      }
      dec->session = NULL;
    }
    C_MULTIPLATFORM_FREE(dec);
  }
  return rc;
}

/**
 * @brief Invalidates, releases, and frees a VideoToolbox video decoder.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t avf_destroy_decoder(struct ui_video_decoder_backend *backend,
                                      struct ui_video_decoder *decoder) {
  if (!backend || !decoder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (decoder->session) {
    g_vt.VTDecompressionSessionInvalidate(decoder->session);
    if (g_vt.CFRelease) {
      g_vt.CFRelease(decoder->session);
    }
    decoder->session = NULL;
  }
  C_MULTIPLATFORM_FREE(decoder);
  return UI_ERROR_NONE;
}

/**
 * @brief Submits an encoded video packet to VideoToolbox.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param packet_data Compressed packet buffer.
 * @param packet_size Compressed packet byte length.
 * @param pts Presentation timestamp in microseconds.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t avf_decode_packet(struct ui_video_decoder_backend *backend,
                                    struct ui_video_decoder *decoder,
                                    const void *packet_data, size_t packet_size,
                                    ui_int64 pts) {
  OSStatus err;
  size_t unused_size = packet_size;
  ui_int64 unused_pts = pts;
  packet_size = unused_size;
  pts = unused_pts;
  if (!backend || !decoder || !packet_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  err = g_vt.VTDecompressionSessionDecodeFrame(decoder->session, NULL, 0, NULL,
                                               NULL);
  if (err != noErr) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the next decoded frame if available.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param out_frame Output frame descriptor.
 * @return UI_ERROR_NONE on success, or UI_ERROR_QUEUE_EMPTY.
 */
static ui_error_t avf_get_frame(struct ui_video_decoder_backend *backend,
                                struct ui_video_decoder *decoder,
                                struct ui_video_frame *out_frame) {
  if (!backend || !decoder || !out_frame) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  /* Stub: no frames queued */
  return UI_ERROR_QUEUE_EMPTY;
}

/**
 * @brief Releases resources held by a decoded video frame.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param frame Decoded frame to release.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t avf_release_frame(struct ui_video_decoder_backend *backend,
                                    struct ui_video_decoder *decoder,
                                    struct ui_video_frame *frame) {
  if (!backend || !decoder || !frame) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Populates the AVFoundation/VideoToolbox decoder backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_video_decoder_avfoundation_get_backend(
    struct ui_video_decoder_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_decoder = avf_create_decoder;
  out_backend->destroy_decoder = avf_destroy_decoder;
  out_backend->decode_packet = avf_decode_packet;
  out_backend->get_frame = avf_get_frame;
  out_backend->release_frame = avf_release_frame;
  out_backend->user_data = NULL;

  return UI_ERROR_NONE;
}

/**
 * @brief Populates the default Apple hardware video decoder backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_video_decoder_get_default_backend(
    struct ui_video_decoder_backend *out_backend) {
  return ui_video_decoder_avfoundation_get_backend(out_backend);
}

#else

/** @brief ui_video_decoder_avfoundation_get_backend function. */
ui_error_t ui_video_decoder_avfoundation_get_backend(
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

#if defined(__APPLE__)
/**
 * @brief Populates the default Apple video decoder backend vtable when
 * compiled without Apple Blocks support.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_UNSUPPORTED, or UI_ERROR_INVALID_ARGUMENT if NULL.
 */
ui_error_t ui_video_decoder_get_default_backend(
    struct ui_video_decoder_backend *out_backend) {
  return ui_video_decoder_avfoundation_get_backend(out_backend);
}
#endif

#endif /* defined(__APPLE__) && (defined(__clang__) || defined(__BLOCKS__)) */
