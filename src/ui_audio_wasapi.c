/**
 * @file ui_audio_wasapi.c
 * @brief WASAPI implementation for audio sink.
 */

/* clang-format off */
#include "ui_audio_sink.h"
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

#ifndef S_OK
/** @brief COM success status code. */
#define S_OK ((HRESULT)0L)
#endif
#ifndef S_FALSE
/** @brief COM secondary success status code. */
#define S_FALSE ((HRESULT)1L)
#endif
#ifndef RPC_E_CHANGED_MODE
/** @brief COM apartment threading mode already set differently. */
#define RPC_E_CHANGED_MODE ((HRESULT)0x80010106L)
#endif
#ifndef AUDCLNT_E_DEVICE_INVALIDATED
/** @brief WASAPI device invalidated error code. */
#define AUDCLNT_E_DEVICE_INVALIDATED ((HRESULT)0x88890004L)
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

/** @brief WASAPI share mode enumeration. */
typedef enum _AUDCLNT_SHAREMODE {
  AUDCLNT_SHAREMODE_SHARED = 0,   /**< Shared audio device mode. */
  AUDCLNT_SHAREMODE_EXCLUSIVE = 1 /**< Exclusive audio device mode. */
} AUDCLNT_SHAREMODE;

/** @brief Base waveform audio format descriptor. */
typedef struct tWAVEFORMATEX {
  WORD wFormatTag;       /**< Waveform-audio format type. */
  WORD nChannels;        /**< Number of audio channels. */
  DWORD nSamplesPerSec;  /**< Sample rate in Hz. */
  DWORD nAvgBytesPerSec; /**< Average byte-transfer rate. */
  WORD nBlockAlign;      /**< Block alignment in bytes. */
  WORD wBitsPerSample;   /**< Bits per sample. */
  WORD cbSize;           /**< Extra format information size. */
} WAVEFORMATEX;

/** @brief Extensible waveform audio format descriptor. */
typedef struct tWAVEFORMATEXTENSIBLE {
  WAVEFORMATEX Format; /**< Base WAVEFORMATEX header. */
  /** @brief Sample precision union. */
  union {
    WORD wValidBitsPerSample; /**< Valid bits of precision. */
    WORD wSamplesPerBlock;    /**< Samples per compressed block. */
    WORD wReserved;           /**< Reserved field when zero. */
  } Samples;
  DWORD dwChannelMask; /**< Speaker position bitmask. */
  GUID SubFormat;      /**< Subformat GUID. */
} WAVEFORMATEXTENSIBLE;

/** @brief Extensible wave format tag constant. */
#define WAVE_FORMAT_EXTENSIBLE 0xFFFE
/** @brief Event callback stream flag constant. */
#define AUDCLNT_STREAMFLAGS_EVENTCALLBACK 0x00040000

/* COM interface forward declarations */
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

/** @brief WASAPI IAudioRenderClient interface. */
typedef struct IAudioRenderClient IAudioRenderClient;
/** @brief IAudioRenderClient virtual method table. */
typedef struct IAudioRenderClientVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Retrieves pointer to next space in render endpoint buffer. */
  HRESULT(__stdcall *GetBuffer)
  (IAudioRenderClient *This, UINT32 NumFramesRequested, unsigned char **ppData);
  /** @brief Releases buffer space acquired by GetBuffer. */
  HRESULT(__stdcall *ReleaseBuffer)
  (IAudioRenderClient *This, UINT32 NumFramesWritten, DWORD dwFlags);
} IAudioRenderClientVtbl;
/** @brief IAudioRenderClient COM object layout. */
struct IAudioRenderClient {
  IAudioRenderClientVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief WASAPI IAudioClient interface. */
typedef struct IAudioClient IAudioClient;
/** @brief IAudioClient virtual method table. */
typedef struct IAudioClientVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Initializes the audio stream. */
  HRESULT(__stdcall *Initialize)
  (IAudioClient *This, AUDCLNT_SHAREMODE ShareMode, DWORD StreamFlags,
   REFERENCE_TIME hnsBufferDuration, REFERENCE_TIME hnsPeriodicity,
   const WAVEFORMATEX *pFormat, const GUID *AudioSessionGuid);
  /** @brief Retrieves maximum capacity of endpoint buffer. */
  HRESULT(__stdcall *GetBufferSize)
  (IAudioClient *This, UINT32 *pNumBufferFrames);
  /** @brief Retrieves maximum stream latency. */
  HRESULT(__stdcall *GetStreamLatency)
  (IAudioClient *This, REFERENCE_TIME *phnsLatency);
  /** @brief Retrieves number of frames of padding in endpoint buffer. */
  HRESULT(__stdcall *GetCurrentPadding)
  (IAudioClient *This, UINT32 *pNumPaddingFrames);
  /** @brief Checks whether audio stream format is supported. */
  HRESULT(__stdcall *IsFormatSupported)
  (IAudioClient *This, AUDCLNT_SHAREMODE ShareMode, const WAVEFORMATEX *pFormat,
   WAVEFORMATEX **ppClosestMatch);
  /** @brief Retrieves stream format used by audio engine. */
  HRESULT(__stdcall *GetMixFormat)
  (IAudioClient *This, WAVEFORMATEX **ppDeviceFormat);
  /** @brief Retrieves length of periodic interval separating processing passes.
   */
  HRESULT(__stdcall *GetDevicePeriod)
  (IAudioClient *This, REFERENCE_TIME *phnsDefaultDevicePeriod,
   REFERENCE_TIME *phnsMinimumDevicePeriod);
  /** @brief Starts the audio stream. */
  HRESULT(__stdcall *Start)(IAudioClient *This);
  /** @brief Stops the audio stream. */
  HRESULT(__stdcall *Stop)(IAudioClient *This);
  /** @brief Resets the audio stream. */
  HRESULT(__stdcall *Reset)(IAudioClient *This);
  /** @brief Sets event handle signaled when buffer is ready. */
  HRESULT(__stdcall *SetEventHandle)(IAudioClient *This, void *eventHandle);
  /** @brief Accesses additional services from audio client object. */
  HRESULT(__stdcall *GetService)(IAudioClient *This, REFIID riid, void **ppv);
} IAudioClientVtbl;
/** @brief IAudioClient COM object layout. */
struct IAudioClient {
  IAudioClientVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief Multimedia Device API IMMDevice interface. */
typedef struct IMMDevice IMMDevice;
/** @brief IMMDevice virtual method table. */
typedef struct IMMDeviceVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Creates a COM object with the specified interface. */
  HRESULT(__stdcall *Activate)
  (IMMDevice *This, REFIID iid, DWORD dwClsCtx, void *pActivationParams,
   void **ppInterface);
  /** @brief Retrieves an interface to the device's property store. */
  HRESULT(__stdcall *OpenPropertyStore)
  (IMMDevice *This, DWORD stgmAccess, void **ppProperties);
  /** @brief Retrieves an endpoint ID string identifying the device. */
  HRESULT(__stdcall *GetId)(IMMDevice *This, WORD **ppstrId);
  /** @brief Retrieves the current device state. */
  HRESULT(__stdcall *GetState)(IMMDevice *This, DWORD *pdwState);
} IMMDeviceVtbl;
/** @brief IMMDevice COM object layout. */
struct IMMDevice {
  IMMDeviceVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/** @brief Multimedia Device API IMMDeviceEnumerator interface. */
typedef struct IMMDeviceEnumerator IMMDeviceEnumerator;
/** @brief IMMDeviceEnumerator virtual method table. */
typedef struct IMMDeviceEnumeratorVtbl {
  IUnknownVtbl Base; /**< Base IUnknown methods. */
  /** @brief Generates a collection of audio endpoint devices. */
  HRESULT(__stdcall *EnumAudioEndpoints)
  (IMMDeviceEnumerator *This, DWORD dataFlow, DWORD dwStateMask,
   void **ppDevices);
  /** @brief Retrieves the default audio endpoint for the specified data-flow
   * direction and role. */
  HRESULT(__stdcall *GetDefaultAudioEndpoint)
  (IMMDeviceEnumerator *This, DWORD dataFlow, DWORD role,
   IMMDevice **ppEndpoint);
  /** @brief Retrieves an audio endpoint device identified by an endpoint ID
   * string. */
  HRESULT(__stdcall *GetDevice)
  (IMMDeviceEnumerator *This, const WORD *pwstrId, IMMDevice **ppDevice);
  /** @brief Registers a client's notification callback interface. */
  HRESULT(__stdcall *RegisterEndpointNotificationCallback)
  (IMMDeviceEnumerator *This, void *pClient);
  /** @brief Deletes the registration of a notification interface. */
  HRESULT(__stdcall *UnregisterEndpointNotificationCallback)
  (IMMDeviceEnumerator *This, void *pClient);
} IMMDeviceEnumeratorVtbl;
/** @brief IMMDeviceEnumerator COM object layout. */
struct IMMDeviceEnumerator {
  IMMDeviceEnumeratorVtbl *lpVtbl; /**< Pointer to virtual method table. */
};

/* eRender = 0, eConsole = 0 */
/** @brief All COM class context flags combined. */
#define CLSCTX_ALL (1 | 2 | 4 | 16)

#if defined(__cplusplus)
extern "C" {
#endif
/** @brief Creates a single uninitialized object of the class associated with a
 * specified CLSID. */
HRESULT __stdcall CoCreateInstance(REFCLSID rclsid, LPVOID pUnkOuter,
                                   DWORD dwClsContext, REFIID riid,
                                   LPVOID *ppv);
/** @brief Initializes the COM library for use by the calling thread. */
HRESULT __stdcall CoInitializeEx(LPVOID pvReserved, DWORD dwCoInit);
/** @brief Closes the COM library on the current thread. */
void __stdcall CoUninitialize(void);
/** @brief Frees a block of task memory previously allocated. */
void __stdcall CoTaskMemFree(LPVOID pv);
#if defined(__cplusplus)
}
#endif

static const CLSID UI_CLSID_MMDeviceEnumerator = {
    0xBCDE0395,
    0xE52F,
    0x467C,
    {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const IID UI_IID_IMMDeviceEnumerator = {
    0xA95664D2,
    0x9614,
    0x4F35,
    {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const IID UI_IID_IAudioClient = {
    0x1CB9AD4C,
    0xDBFA,
    0x4c32,
    {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const IID UI_IID_IAudioRenderClient = {
    0xF294ACFC,
    0x3146,
    0x4483,
    {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}};
static const GUID UI_KSDATAFORMAT_SUBTYPE_PCM = {
    0x00000001,
    0x0000,
    0x0010,
    {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
static const GUID UI_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT = {
    0x00000003,
    0x0000,
    0x0010,
    {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};

/** @brief Dispatch table for mockable WASAPI COM entry points. */
struct ui_wasapi_api {
  /** @brief CoCreateInstance function pointer. */
  HRESULT(__stdcall *CoCreateInstance)
  (REFCLSID rclsid, LPVOID pUnkOuter, DWORD dwClsContext, REFIID riid,
   LPVOID *ppv);
  /** @brief CoInitializeEx function pointer. */
  HRESULT(__stdcall *CoInitializeEx)(LPVOID pvReserved, DWORD dwCoInit);
  /** @brief CoUninitialize function pointer. */
  void(__stdcall *CoUninitialize)(void);
  /** @brief CoTaskMemFree function pointer. */
  void(__stdcall *CoTaskMemFree)(LPVOID pv);
};

static struct ui_wasapi_api g_wasapi = {CoCreateInstance, CoInitializeEx,
                                        CoUninitialize, CoTaskMemFree};

/**
 * @brief Injects a mock WASAPI COM API table for testing.
 * @param mock Mock API table, or NULL to restore real functions.
 * @return UI_ERROR_NONE.
 */
ui_error_t ui_audio_wasapi_set_mock_api(const struct ui_wasapi_api *mock);
ui_error_t ui_audio_wasapi_set_mock_api(const struct ui_wasapi_api *mock) {
  if (mock) {
    g_wasapi = *mock;
  } else {
    g_wasapi.CoCreateInstance = CoCreateInstance;
    g_wasapi.CoInitializeEx = CoInitializeEx;
    g_wasapi.CoUninitialize = CoUninitialize;
    g_wasapi.CoTaskMemFree = CoTaskMemFree;
  }
  return UI_ERROR_NONE;
}

/** @brief WASAPI audio sink instance state. */
struct ui_audio_sink {
  IMMDeviceEnumerator *enumerator;   /**< Multimedia device enumerator. */
  IMMDevice *device;                 /**< Default audio output endpoint. */
  IAudioClient *client;              /**< WASAPI audio client handle. */
  IAudioRenderClient *render_client; /**< WASAPI render client service. */
  UINT32 buffer_frame_count;         /**< Endpoint buffer capacity in frames. */
  int sample_rate;                   /**< Configured sample rate in Hz. */
  int frame_size;                    /**< Bytes per interleaved audio frame. */
  int is_co_init; /**< Non-zero if CoUninitialize is owned. */
};

/**
 * @brief Creates a new WASAPI audio sink.
 * @param backend Audio sink backend instance.
 * @param config Desired audio sink configuration.
 * @param out_sink Output pointer receiving the created sink.
 * @return UI_ERROR_NONE on success, or an error code on failure.
 */
static ui_error_t wasapi_create_sink(struct ui_audio_sink_backend *backend,
                                     const struct ui_audio_sink_config *config,
                                     struct ui_audio_sink **out_sink) {
  struct ui_audio_sink *sink = NULL;
  HRESULT hr;
  WAVEFORMATEXTENSIBLE wf;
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
  sink->enumerator = NULL;
  sink->device = NULL;
  sink->client = NULL;
  sink->render_client = NULL;
  sink->buffer_frame_count = 0;
  sink->sample_rate = config->sample_rate;
  sink->frame_size = config->frame_size;
  sink->is_co_init = 0;

  hr = g_wasapi.CoInitializeEx(NULL, 0); /* COINIT_MULTITHREADED */
  if (hr == S_OK || hr == S_FALSE) {
    sink->is_co_init = 1;
  } else if (hr == RPC_E_CHANGED_MODE) {
    sink->is_co_init = 0;
  } else {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  hr = g_wasapi.CoCreateInstance(&UI_CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                                 &UI_IID_IMMDeviceEnumerator,
                                 (void **)&sink->enumerator);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  hr = sink->enumerator->lpVtbl->GetDefaultAudioEndpoint(sink->enumerator, 0, 0,
                                                         &sink->device);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  hr = sink->device->lpVtbl->Activate(sink->device, &UI_IID_IAudioClient,
                                      CLSCTX_ALL, NULL, (void **)&sink->client);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  memset(&wf, 0, sizeof(wf));
  wf.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
  wf.Format.nChannels = (WORD)config->channels;
  wf.Format.nSamplesPerSec = (DWORD)config->sample_rate;
  wf.Format.wBitsPerSample =
      (WORD)((config->frame_size / config->channels) * 8);
  wf.Format.nBlockAlign = (WORD)config->frame_size;
  wf.Format.nAvgBytesPerSec = wf.Format.nSamplesPerSec * wf.Format.nBlockAlign;
  wf.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
  wf.Samples.wValidBitsPerSample = wf.Format.wBitsPerSample;
  wf.dwChannelMask =
      (config->channels == 2) ? 3 : 1; /* FRONT_LEFT | FRONT_RIGHT */

  if (wf.Format.wBitsPerSample == 32) {
    wf.SubFormat = UI_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
  } else {
    wf.SubFormat = UI_KSDATAFORMAT_SUBTYPE_PCM;
  }

  hr = sink->client->lpVtbl->Initialize(sink->client, AUDCLNT_SHAREMODE_SHARED,
                                        0, 10000000, 0, (WAVEFORMATEX *)&wf,
                                        NULL);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  hr = sink->client->lpVtbl->GetBufferSize(sink->client,
                                           &sink->buffer_frame_count);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  hr = sink->client->lpVtbl->GetService(
      sink->client, &UI_IID_IAudioRenderClient, (void **)&sink->render_client);
  if (hr != S_OK) {
    rc = UI_ERROR_IO_FAILED;
    goto cleanup;
  }

  *out_sink = sink;
  sink = NULL;

cleanup:
  if (sink) {
    if (sink->render_client) {
      sink->render_client->lpVtbl->Base.Release(
          (IUnknown *)sink->render_client);
    }
    if (sink->client) {
      sink->client->lpVtbl->Base.Release((IUnknown *)sink->client);
    }
    if (sink->device) {
      sink->device->lpVtbl->Base.Release((IUnknown *)sink->device);
    }
    if (sink->enumerator) {
      sink->enumerator->lpVtbl->Base.Release((IUnknown *)sink->enumerator);
    }
    if (sink->is_co_init) {
      g_wasapi.CoUninitialize();
    }
    C_MULTIPLATFORM_FREE(sink);
  }
  return rc;
}

/**
 * @brief Destroys a WASAPI audio sink and releases all owned COM interfaces.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink to destroy.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
static ui_error_t wasapi_destroy_sink(struct ui_audio_sink_backend *backend,
                                      struct ui_audio_sink *sink) {
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (sink->client) {
    sink->client->lpVtbl->Stop(sink->client);
  }
  if (sink->render_client) {
    sink->render_client->lpVtbl->Base.Release((IUnknown *)sink->render_client);
  }
  if (sink->client) {
    sink->client->lpVtbl->Base.Release((IUnknown *)sink->client);
  }
  if (sink->device) {
    sink->device->lpVtbl->Base.Release((IUnknown *)sink->device);
  }
  if (sink->enumerator) {
    sink->enumerator->lpVtbl->Base.Release((IUnknown *)sink->enumerator);
  }
  if (sink->is_co_init) {
    g_wasapi.CoUninitialize();
  }
  C_MULTIPLATFORM_FREE(sink);
  return UI_ERROR_NONE;
}

/**
 * @brief Writes interleaved audio frames to the WASAPI render buffer.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @param frames Interleaved audio sample buffer.
 * @param num_frames Number of frames requested to write.
 * @param out_frames_written Output receiving number of frames written.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t wasapi_write_frames(struct ui_audio_sink_backend *backend,
                                      struct ui_audio_sink *sink,
                                      const void *frames, int num_frames,
                                      int *out_frames_written) {
  HRESULT hr;
  UINT32 padding;
  UINT32 available;
  unsigned char *data;

  if (!backend || !sink || !frames || !out_frames_written || num_frames < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_frames_written = 0;
  if (num_frames == 0) {
    return UI_ERROR_NONE;
  }

  hr = sink->client->lpVtbl->GetCurrentPadding(sink->client, &padding);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }

  available = (sink->buffer_frame_count > padding)
                  ? (sink->buffer_frame_count - padding)
                  : 0;
  if (available == 0) {
    return UI_ERROR_NONE;
  }

  if ((UINT32)num_frames > available) {
    num_frames = (int)available;
  }

  hr = sink->render_client->lpVtbl->GetBuffer(sink->render_client,
                                              (UINT32)num_frames, &data);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }

  memcpy(data, frames, (size_t)num_frames * (size_t)sink->frame_size);

  hr = sink->render_client->lpVtbl->ReleaseBuffer(sink->render_client,
                                                  (UINT32)num_frames, 0);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }

  *out_frames_written = num_frames;
  return UI_ERROR_NONE;
}

/**
 * @brief Queries current playback latency in microseconds.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @param out_delay_us Output pointer receiving playback delay.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t wasapi_get_delay(struct ui_audio_sink_backend *backend,
                                   struct ui_audio_sink *sink,
                                   ui_int64 *out_delay_us) {
  HRESULT hr;
  UINT32 padding;
  if (!backend || !sink || !out_delay_us) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  hr = sink->client->lpVtbl->GetCurrentPadding(sink->client, &padding);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }

  if (sink->sample_rate > 0) {
    *out_delay_us = (ui_int64)padding * 1000000 / sink->sample_rate;
  } else {
    *out_delay_us = 0;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Starts playback on a WASAPI audio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t wasapi_start(struct ui_audio_sink_backend *backend,
                               struct ui_audio_sink *sink) {
  HRESULT hr;
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  hr = sink->client->lpVtbl->Start(sink->client);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Stops playback on a WASAPI audio sink.
 * @param backend Audio sink backend instance.
 * @param sink Audio sink handle.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t wasapi_stop(struct ui_audio_sink_backend *backend,
                              struct ui_audio_sink *sink) {
  HRESULT hr;
  if (!backend || !sink) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  hr = sink->client->lpVtbl->Stop(sink->client);
  if (hr != S_OK) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Populates the WASAPI audio sink backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_audio_sink_wasapi_get_backend(struct ui_audio_sink_backend *out_backend) {
  if (!out_backend) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  out_backend->create_sink = wasapi_create_sink;
  out_backend->destroy_sink = wasapi_destroy_sink;
  out_backend->write_frames = wasapi_write_frames;
  out_backend->get_delay = wasapi_get_delay;
  out_backend->start = wasapi_start;
  out_backend->stop = wasapi_stop;
  out_backend->user_data = NULL;

  return UI_ERROR_NONE;
}

/**
 * @brief Populates the default Windows audio sink backend vtable.
 * @param out_backend Output pointer receiving the backend vtable.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_audio_sink_get_default_backend(struct ui_audio_sink_backend *out_backend) {
  return ui_audio_sink_wasapi_get_backend(out_backend);
}

#else

/** @brief ui_audio_sink_wasapi_get_backend function. */
ui_error_t
ui_audio_sink_wasapi_get_backend(struct ui_audio_sink_backend *out_backend) {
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

#endif /* defined(_WIN32) || defined(__CYGWIN__) */
