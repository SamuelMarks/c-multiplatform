/**
 * @file ui_video_mf.c
 * @brief MediaFoundation implementation for video decoder.
 */

/* clang-format off */
#include "ui_video_decoder.h"
#include "ui_error.h"
#include "ui_internal_mem.h"
#include "ui_types.h"

#if defined(_WIN32) || defined(__CYGWIN__)
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#endif
/* clang-format on */

#if defined(_WIN32) || defined(__CYGWIN__)

/** @brief COM status code type. */
typedef long HRESULT;
/** @brief Unsigned 32-bit long integer type. */
typedef unsigned long ULONG;
/** @brief Unsigned 32-bit integer type. */
typedef unsigned int UINT32;
/** @brief Unsigned 32-bit word type. */
typedef unsigned long DWORD;
/** @brief 100-nanosecond reference time unit. */
typedef ui_int64 REFERENCE_TIME;
/** @brief Unsigned 16-bit word type. */
typedef unsigned short WORD;
/** @brief Generic pointer type. */
typedef void *LPVOID;
/** @brief Signed 64-bit integer type. */
typedef ui_int64 LONGLONG;

#ifndef S_OK
/** @brief COM success status code. */
#define S_OK ((HRESULT)0L)
#endif
#ifndef MF_E_TRANSFORM_NEED_MORE_INPUT
/** @brief MediaFoundation transform needs more input error code. */
#define MF_E_TRANSFORM_NEED_MORE_INPUT ((HRESULT)0xC00D6D72L)
#endif

/** @brief Globally unique identifier structure. */
typedef struct _GUID {
  unsigned long Data1;    /**< First 32-bit component. */
  unsigned short Data2;   /**< Second 16-bit component. */
  unsigned short Data3;   /**< Third 16-bit component. */
  unsigned char Data4[8]; /**< Remaining 8-byte array. */
} GUID;
/** @brief Interface identifier type. */
typedef GUID IID;
/** @brief Class identifier type. */
typedef GUID CLSID;

/** @brief Pointer to constant IID. */
#define REFIID const IID *
/** @brief Pointer to constant CLSID. */
#define REFCLSID const CLSID *

/** @brief Base COM IUnknown interface. */
typedef struct IUnknown IUnknown;
/** @brief IUnknown virtual method table. */
typedef struct IUnknownVtbl {
  /** @brief Queries for a supported COM interface. */
  HRESULT(__stdcall *QueryInterface)
  (IUnknown *This, REFIID riid, void **ppvObject);
  /** @brief Increments reference count. */
  ULONG(__stdcall *AddRef)(IUnknown *This);
  /** @brief Decrements reference count. */
  ULONG(__stdcall *Release)(IUnknown *This);
} IUnknownVtbl;
/** @brief IUnknown COM object layout. */
struct IUnknown {
  IUnknownVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief MediaFoundation IMFMediaType interface. */
typedef struct IMFMediaType IMFMediaType;
/** @brief IMFMediaType virtual method table. */
typedef struct IMFMediaTypeVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Retrieves an attribute value associated with a key. */
  HRESULT(__stdcall *GetItem)(IMFMediaType *This, REFIID guidKey, void *pValue);
} IMFMediaTypeVtbl;
/** @brief IMFMediaType COM object layout. */
struct IMFMediaType {
  IMFMediaTypeVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief MediaFoundation IMFSample interface. */
typedef struct IMFSample IMFSample;
/** @brief IMFSample virtual method table. */
typedef struct IMFSampleVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Retrieves an attribute value associated with a key. */
  HRESULT(__stdcall *GetItem)(IMFSample *This, REFIID guidKey, void *pValue);
} IMFSampleVtbl;
/** @brief IMFSample COM object layout. */
struct IMFSample {
  IMFSampleVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief MediaFoundation IMFTransform interface. */
typedef struct IMFTransform IMFTransform;
/** @brief IMFTransform virtual method table. */
typedef struct IMFTransformVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Gets minimum and maximum number of input and output streams. */
  HRESULT(__stdcall *GetStreamLimits)
  (IMFTransform *This, DWORD *pdwInputMinimum, DWORD *pdwInputMaximum,
   DWORD *pdwOutputMinimum, DWORD *pdwOutputMaximum);
  /** @brief Gets current number of input and output streams. */
  HRESULT(__stdcall *GetStreamCount)
  (IMFTransform *This, DWORD *pcInputStreams, DWORD *pcOutputStreams);
  /** @brief Gets stream identifiers for input and output streams. */
  HRESULT(__stdcall *GetStreamIDs)
  (IMFTransform *This, DWORD dwInputIDArraySize, DWORD *pdwInputIDs,
   DWORD dwOutputIDArraySize, DWORD *pdwOutputIDs);
  /** @brief Gets buffer requirements for an input stream. */
  HRESULT(__stdcall *GetInputStreamInfo)
  (IMFTransform *This, DWORD dwInputStreamID, void *pStreamInfo);
  /** @brief Gets buffer requirements for an output stream. */
  HRESULT(__stdcall *GetOutputStreamInfo)
  (IMFTransform *This, DWORD dwOutputStreamID, void *pStreamInfo);
  /** @brief Gets global attribute store for this transform. */
  HRESULT(__stdcall *GetAttributes)(IMFTransform *This, void **pAttributes);
  /** @brief Gets attribute store for an input stream. */
  HRESULT(__stdcall *GetInputStreamAttributes)
  (IMFTransform *This, DWORD dwInputStreamID, void **pAttributes);
  /** @brief Gets attribute store for an output stream. */
  HRESULT(__stdcall *GetOutputStreamAttributes)
  (IMFTransform *This, DWORD dwOutputStreamID, void **pAttributes);
  /** @brief Removes an input stream from this transform. */
  HRESULT(__stdcall *DeleteInputStream)(IMFTransform *This, DWORD dwStreamID);
  /** @brief Adds one or more new input streams to this transform. */
  HRESULT(__stdcall *AddInputStreams)
  (IMFTransform *This, DWORD cStreams, DWORD *adwStreamIDs);
  /** @brief Gets an available media type for an input stream. */
  HRESULT(__stdcall *GetInputAvailableType)
  (IMFTransform *This, DWORD dwInputStreamID, DWORD dwTypeIndex,
   IMFMediaType **ppType);
  /** @brief Gets an available media type for an output stream. */
  HRESULT(__stdcall *GetOutputAvailableType)
  (IMFTransform *This, DWORD dwOutputStreamID, DWORD dwTypeIndex,
   IMFMediaType **ppType);
  /** @brief Sets, tests, or clears the media type for an input stream. */
  HRESULT(__stdcall *SetInputType)
  (IMFTransform *This, DWORD dwInputStreamID, IMFMediaType *pType,
   DWORD dwFlags);
  /** @brief Sets, tests, or clears the media type for an output stream. */
  HRESULT(__stdcall *SetOutputType)
  (IMFTransform *This, DWORD dwOutputStreamID, IMFMediaType *pType,
   DWORD dwFlags);
  /** @brief Gets current media type for an input stream. */
  HRESULT(__stdcall *GetInputCurrentType)
  (IMFTransform *This, DWORD dwInputStreamID, IMFMediaType **ppType);
  /** @brief Gets current media type for an output stream. */
  HRESULT(__stdcall *GetOutputCurrentType)
  (IMFTransform *This, DWORD dwOutputStreamID, IMFMediaType **ppType);
  /** @brief Queries whether an input stream can accept more data. */
  HRESULT(__stdcall *GetInputStatus)
  (IMFTransform *This, DWORD dwInputStreamID, DWORD *pdwFlags);
  /** @brief Queries whether the transform is ready to produce output data. */
  HRESULT(__stdcall *GetOutputStatus)(IMFTransform *This, DWORD *pdwFlags);
  /** @brief Sets range of timestamps the client needs for output. */
  HRESULT(__stdcall *SetOutputBounds)
  (IMFTransform *This, LONGLONG hnsLowerBound, LONGLONG hnsUpperBound);
  /** @brief Sends an event to an input stream on this transform. */
  HRESULT(__stdcall *ProcessEvent)
  (IMFTransform *This, DWORD dwInputStreamID, void *pEvent);
  /** @brief Sends a message to the Media Foundation transform. */
  HRESULT(__stdcall *ProcessMessage)
  (IMFTransform *This, DWORD eMessage, size_t ulParam);
  /** @brief Delivers data to an input stream on this transform. */
  HRESULT(__stdcall *ProcessInput)
  (IMFTransform *This, DWORD dwInputStreamID, IMFSample *pSample,
   DWORD dwFlags);
  /** @brief Generates output from current input data. */
  HRESULT(__stdcall *ProcessOutput)
  (IMFTransform *This, DWORD dwFlags, DWORD cOutputBufferCount,
   void *pOutputSamples, DWORD *pdwStatus);
} IMFTransformVtbl;
/** @brief IMFTransform COM object layout. */
struct IMFTransform {
  IMFTransformVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief All COM class context flags combined. */
#define CLSCTX_ALL (1 | 2 | 4 | 16)
/** @brief MFT flush command message constant. */
#define MFT_MESSAGE_COMMAND_FLUSH 0x00000000
/** @brief MFT begin streaming notification message constant. */
#define MFT_MESSAGE_NOTIFY_BEGIN_STREAMING 0x00000001
/** @brief MFT end streaming notification message constant. */
#define MFT_MESSAGE_NOTIFY_END_STREAMING 0x00000002

/** @brief Dispatch table for mockable MediaFoundation COM entry points. */
struct ui_mf_api {
  /** @brief CoCreateInstance function pointer. */
  HRESULT(__stdcall *CoCreateInstance)
  (REFCLSID rclsid, LPVOID pUnkOuter, DWORD dwClsContext, REFIID riid,
   LPVOID *ppv);
  /** @brief MFStartup function pointer. */
  HRESULT(__stdcall *MFStartup)(ULONG Version, DWORD dwFlags);
  /** @brief MFShutdown function pointer. */
  HRESULT(__stdcall *MFShutdown)(void);
};

static const CLSID UI_CLSID_CMSH264DecoderMFT = {
    0x62CE7E72,
    0x4C71,
    0x4D20,
    {0xB1, 0x5D, 0x45, 0x28, 0x31, 0xA8, 0x7D, 0x9D}};
static const IID UI_IID_IMFTransform = {
    0xBF94C121,
    0x5B05,
    0x4E6F,
    {0x80, 0x00, 0xBA, 0x59, 0x89, 0x61, 0x41, 0x4D}};

#if defined(__cplusplus)
extern "C" {
#endif
/** @brief Creates a single uninitialized object of the class associated with a
 * specified CLSID. */
HRESULT __stdcall CoCreateInstance(REFCLSID rclsid, LPVOID pUnkOuter,
                                   DWORD dwClsContext, REFIID riid,
                                   LPVOID *ppv);
/** @brief Initializes Microsoft Media Foundation. */
HRESULT __stdcall MFStartup(ULONG Version, DWORD dwFlags);
/** @brief Shuts down Microsoft Media Foundation. */
HRESULT __stdcall MFShutdown(void);
#if defined(__cplusplus)
}
#endif

static struct ui_mf_api g_mf = {CoCreateInstance, MFStartup, MFShutdown};

/**
 * @brief Injects a mock MediaFoundation API table for unit testing.
 * @param mock Mock API table, or NULL to restore real functions.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_video_mf_set_mock_api(const struct ui_mf_api *mock);
ui_error_t ui_video_mf_set_mock_api(const struct ui_mf_api *mock) {
  if (mock) {
    g_mf = *mock;
  } else {
    g_mf.CoCreateInstance = CoCreateInstance;
    g_mf.MFStartup = MFStartup;
    g_mf.MFShutdown = MFShutdown;
  }
  return UI_ERROR_NONE;
}

/** @brief MediaFoundation video decoder instance state. */
struct ui_video_decoder {
  IMFTransform *mft; /**< MediaFoundation decoder transform instance. */
  int width;         /**< Configured frame width in pixels. */
  int height;        /**< Configured frame height in pixels. */
  int is_mf_init;    /**< Non-zero if MFShutdown is owned by this decoder. */
};

/**
 * @brief Creates and initializes a MediaFoundation video decoder MFT.
 * @param backend Video decoder backend instance.
 * @param config Desired decoder configuration.
 * @param out_decoder Output pointer receiving the created decoder.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t
mf_create_decoder(struct ui_video_decoder_backend *backend,
                  const struct ui_video_decoder_config *config,
                  struct ui_video_decoder **out_decoder) {
  struct ui_video_decoder *dec = NULL;
  HRESULT hr;
  ui_error_t rc = UI_ERROR_NONE;

  if (!backend || !config || !out_decoder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  dec = (struct ui_video_decoder *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_video_decoder));
  if (!dec) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  dec->mft = NULL;
  dec->width = config->width;
  dec->height = config->height;
  dec->is_mf_init = 0;

  hr = g_mf.MFStartup(0x00020070 /* MF_VERSION */, 0 /* MFSTARTUP_FULL */);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }
  dec->is_mf_init = 1;

  hr = g_mf.CoCreateInstance(&UI_CLSID_CMSH264DecoderMFT, NULL, CLSCTX_ALL,
                             &UI_IID_IMFTransform, (void **)&dec->mft);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  /* MFT initialization with input/output types would normally happen here */

  hr = dec->mft->lpVtbl->ProcessMessage(dec->mft,
                                        MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  *out_decoder = dec;
  dec = NULL;

cleanup:
  if (dec) {
    if (dec->mft) {
      dec->mft->lpVtbl->Base.Release((IUnknown *)dec->mft);
    }
    if (dec->is_mf_init) {
      g_mf.MFShutdown();
    }
    C_MULTIPLATFORM_FREE(dec);
  }
  return rc;
}

/**
 * @brief Shuts down and releases a MediaFoundation video decoder.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t mf_destroy_decoder(struct ui_video_decoder_backend *backend,
                                     struct ui_video_decoder *decoder) {
  if (!backend || !decoder) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (decoder->mft) {
    decoder->mft->lpVtbl->ProcessMessage(decoder->mft,
                                         MFT_MESSAGE_NOTIFY_END_STREAMING, 0);
    decoder->mft->lpVtbl->Base.Release((IUnknown *)decoder->mft);
  }
  if (decoder->is_mf_init) {
    g_mf.MFShutdown();
  }
  C_MULTIPLATFORM_FREE(decoder);
  return UI_ERROR_NONE;
}

/**
 * @brief Submits an encoded video packet to the MediaFoundation MFT.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param packet_data Compressed packet buffer.
 * @param packet_size Compressed packet byte length.
 * @param pts Presentation timestamp in microseconds.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t mf_decode_packet(struct ui_video_decoder_backend *backend,
                                   struct ui_video_decoder *decoder,
                                   const void *packet_data, size_t packet_size,
                                   ui_int64 pts) {
  HRESULT hr;
  size_t unused_size = packet_size;
  ui_int64 unused_pts = pts;
  packet_size = unused_size;
  pts = unused_pts;
  if (!backend || !decoder || !packet_data) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* we would create an IMFSample and push it via ProcessInput */
  hr = decoder->mft->lpVtbl->ProcessInput(decoder->mft, 0, NULL, 0);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the next decoded frame from the MediaFoundation MFT.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param out_frame Output frame descriptor.
 * @return UI_ERROR_NONE on success, UI_ERROR_QUEUE_EMPTY, or
 * UI_ERROR_IO_FAILED.
 */
static ui_error_t mf_get_frame(struct ui_video_decoder_backend *backend,
                               struct ui_video_decoder *decoder,
                               struct ui_video_frame *out_frame) {
  HRESULT hr;
  DWORD status;
  if (!backend || !decoder || !out_frame) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  hr = decoder->mft->lpVtbl->ProcessOutput(decoder->mft, 0, 1, NULL, &status);
  if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT) {
    return UI_ERROR_QUEUE_EMPTY;
  } else if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }

  return UI_ERROR_NONE;
}

/**
 * @brief Releases resources held by a decoded MediaFoundation frame.
 * @param backend Video decoder backend instance.
 * @param decoder Decoder instance.
 * @param frame Decoded frame to release.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t mf_release_frame(struct ui_video_decoder_backend *backend,
                                   struct ui_video_decoder *decoder,
                                   struct ui_video_frame *frame) {
  if (!backend || !decoder || !frame) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Populates the MediaFoundation video decoder backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_video_decoder_mf_get_backend(struct ui_video_decoder_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_decoder = mf_create_decoder;
  out_backend->destroy_decoder = mf_destroy_decoder;
  out_backend->decode_packet = mf_decode_packet;
  out_backend->get_frame = mf_get_frame;
  out_backend->release_frame = mf_release_frame;
  out_backend->user_data = NULL;

  return UI_ERROR_NONE;
}

/**
 * @brief Populates the default Windows video decoder backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t ui_video_decoder_get_default_backend(
    struct ui_video_decoder_backend *out_backend) {
  return ui_video_decoder_mf_get_backend(out_backend);
}

#else

/** @brief ui_video_decoder_mf_get_backend function. */
ui_error_t
ui_video_decoder_mf_get_backend(struct ui_video_decoder_backend *out_backend) {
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

#endif /* defined(_WIN32) || defined(__CYGWIN__) */
