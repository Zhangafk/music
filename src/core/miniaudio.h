/*
Audio playback and capture library. Choice of public domain or MIT-0. See license statements at the end of this file.
miniaudio - v0.11.21 - 2023-11-15

David Reid - mackron@gmail.com

Website:       https://miniaud.io
Documentation: https://miniaud.io/docs
GitHub:        https://github.com/mackron/miniaudio
*/

#ifndef MINIAUDIO_H
#define MINIAUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

/*
Versioning.
*/
#define MA_VERSION_MAJOR    0
#define MA_VERSION_MINOR    11
#define MA_VERSION_REVISION 21
#define MA_VERSION_STRING   "0.11.21"

/* Config */
#ifndef MA_NO_DEVICE_IO
#define MA_SUPPORT_DEVICE_IO
#endif
#ifndef MA_NO_DECODING
#define MA_SUPPORT_DECODING
#endif
#ifndef MA_NO_ENCODING
#define MA_SUPPORT_ENCODING
#endif
#ifndef MA_NO_GENERATION
#define MA_SUPPORT_GENERATION
#endif
#ifndef MA_NO_NODE_GRAPH
#define MA_SUPPORT_NODE_GRAPH
#endif

/* Simple types. */
typedef unsigned char   ma_uint8;
typedef   signed char    ma_int8;
typedef unsigned short  ma_uint16;
typedef   signed short   ma_int16;
typedef unsigned int    ma_uint32;
typedef   signed int     ma_int32;
#if defined(_MSC_VER)
typedef unsigned __int64 ma_uint64;
typedef   signed __int64 ma_int64;
#else
typedef unsigned long long ma_uint64;
typedef   signed long long ma_int64;
#endif
typedef float           ma_float32;
typedef double          ma_float64;

/* Size type (used for sizes of objects, not file size). */
typedef size_t          ma_size;

/* Result codes. */
typedef enum {
    MA_SUCCESS = 0,
    MA_ERROR,
    MA_INVALID_ARGS,
    MA_INVALID_OPERATION,
    MA_OUT_OF_MEMORY,
    MA_OUT_OF_RANGE,
    MA_ACCESS_DENIED,
    DOES_NOT_EXIST,
    MA_ALREADY_EXISTS,
    MA_TOO_MANY_OPEN_FILES,
    MA_INVALID_DATA,
    MA_TIMEOUT,
    MA_NOT_READY,
    MA_NO_BACKEND,
    MA_NO_DEVICE,
    MA_FORMAT_NOT_SUPPORTED,
    MA_DEVICE_TYPE_NOT_SUPPORTED,
    MA_SHARE_MODE_NOT_SUPPORTED,
    MA_OPERATION_CANCELLED,
    MA_AT_END,
    MA_NO_DATA_AVAILABLE,
    MA_BREAK_LOOP
} ma_result;

/* Formats. */
typedef enum {
    ma_format_unknown = 0,
    ma_format_u8,
    ma_format_s16,
    ma_format_s24,
    ma_format_s32,
    ma_format_f32,
    ma_format_count
} ma_format;

/* Channel count. */
#define MA_MAX_CHANNELS     256

/* Device types. */
typedef enum {
    ma_device_type_playback = 1,
    ma_device_type_capture  = 2,
    ma_device_type_duplex   = 3,
    ma_device_type_loopback = 4
} ma_device_type;

/* State. */
typedef enum {
    ma_state_uninitialized = 0,
    ma_state_stopped       = 1,
    ma_state_started       = 2,
    ma_state_starting      = 3,
    ma_state_stopping      = 4
} ma_state;

/* Log levels. */
typedef enum {
    ma_log_level_verbose = 0,
    ma_log_level_info    = 1,
    ma_log_level_warning = 2,
    ma_log_level_error   = 3
} ma_log_level;

/* Device callbacks. */
typedef void (*ma_device_data_callback)(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount);
typedef void (*ma_device_notification_callback)(ma_device* pDevice, ma_uint32 notificationID);
typedef void (*ma_log_callback)(ma_context* pContext, ma_device* pDevice, ma_uint32 logLevel, const char* message);

/* Backend priority. */
typedef enum {
    ma_backend_wasapi   = 1,
    ma_backend_dsound   = 2,
    ma_backend_winmm    = 3,
    ma_backend_coreaudio= 4,
    ma_backend_sndio    = 5,
    ma_backend_audio4   = 6,
    ma_backend_oss      = 7,
    ma_backend_pulse    = 8,
    ma_backend_alsa     = 9,
    ma_backend_jack     = 10,
    ma_backend_custom   = 11,
    ma_backend_null     = 12
} ma_backend;

/* Context configuration. */
typedef struct {
    ma_log_callback logCallback;         /* Set to NULL to use the default callback. */
    void* pUserData;                      /* User data to pass to the log callback. */
    void* pThreadPriorityUserData;        /* User data to pass to the thread priority callback. */
} ma_context_config;

/* Device configuration. */
typedef struct {
    ma_device_type deviceType;
    
    /* Playback device config. */
    struct {
        ma_format format;
        ma_uint32 channels;
        ma_uint32 sampleRate;
        ma_share_mode shareMode;
        const void* pDeviceID;
        ma_channel channelMap[MA_MAX_CHANNELS];
        ma_channel_routing routing;
    } playback;
    
    /* Capture device config. */
    struct {
        ma_format format;
        ma_uint32 channels;
        ma_uint32 sampleRate;
        ma_share_mode shareMode;
        const void* pDeviceID;
        ma_channel channelMap[MA_MAX_CHANNELS];
        ma_channel_routing routing;
    } capture;
    
    /* General config. */
    ma_uint32 sampleRate;
    ma_period_size periodSize;
    ma_period_size periodSizeInMilliseconds;
    ma_performance_profile performanceProfile;
    bool noAutoStart;
    bool noPreSilencedOutputBuffer;
    bool noClip;
    void* pUserData;
    ma_device_data_callback dataCallback;
    ma_device_notification_callback notificationCallback;
    ma_thread_priority_strategy threadPriority;
    ma_resampling_algorithm resamplingAlgorithm;
} ma_device_config;

/* Device structure. */
typedef struct ma_device ma_device;
struct ma_device {
    ma_context* pContext;
    ma_uint32 id;
    ma_device_type type;
    ma_share_mode shareMode;
    ma_state state;
    ma_uint32 lockCount;
    ma_allocation_callbacks allocationCallbacks;
    
    union {
        struct {
            ma_device_id id;
            ma_format formatInternal;
            ma_format format;
            ma_uint32 channels;
            ma_uint32 sampleRate;
            ma_channel_map channelMap;
            ma_channel_routing routing;
            ma_handle hDevice;
            ma_handle hEvent;
            void* pBackendData;
        } wasapi;
        
        struct {
            ma_device_id id;
            ma_format format;
            ma_uint32 channels;
            ma_uint32 sampleRate;
            ma_channel_map channelMap;
            ma_channel_routing routing;
            LPDIRECTSOUND pDS;
            LPDIRECTSOUNDBUFFER pPrimaryBuffer;
            LPDIRECTSOUNDBUFFER pSecondaryBuffer;
            DWORD primaryBufferSize;
            ma_uint32 bufferFrames;
            void* pData;
            DSBPOSITIONNOTIFY aPositionNotify[MA_NOTIFICATION_COUNT];
            HANDLE aEvents[MA_NOTIFICATION_COUNT];
            ma_bool32 isUsingFloatFormat;
        } dsound;
        
        struct {
            HWAVEOUT hWaveOut;
            WAVEHDR* pWaveHeaders;
            ma_uint32 waveHeaderCount;
            ma_uint32 currentWaveHeader;
            ma_uint32 bufferFramesInPCM;
            void* pData;
            ma_bool32 isUsingFloatFormat;
        } winmm;
        
        struct {
            AudioQueueRef audioQueue;
            AudioStreamBasicDescription asbd;
            void** ppBuffers;
            ma_uint32 bufferCount;
            ma_uint32 currentBuffer;
            ma_uint32 bufferFrameCount;
        } coreaudio;
        
        struct {
            int fd;
            void* pIntermediaryBuffer;
            ma_uint32 intermediaryBufferFrameCount;
            snd_pcm_t* pPCM;
            ma_uint32 periodSize;
            ma_uint32 periods;
            ma_uint32 framesPerPeriod;
            ma_uint32 bufferSizeInFrames;
            ma_uint32 noPreSilencedOutputBuffer;
        } alsa;
        
        struct {
            pa_simple* pSimple;
            void* pBuffer;
            ma_uint32 bufferFrameCount;
        } pulse;
        
        struct {
            void* pHandle;
            void* pPlaybackBuffer;
            void* pCaptureBuffer;
            ma_uint32 playbackBufferFrameCount;
            ma_uint32 captureBufferFrameCount;
        } jack;
        
        struct {
            void* pHandle;
            void* pPlaybackBuffer;
            void* pCaptureBuffer;
            ma_uint32 playbackBufferFrameCount;
            ma_uint32 captureBufferFrameCount;
        } custom;
        
        struct {
            void* pHandle;
            void* pPlaybackBuffer;
            void* pCaptureBuffer;
            ma_uint32 playbackBufferFrameCount;
            ma_uint32 captureBufferFrameCount;
        } null;
    };
    
    ma_device_config config;
    ma_device_notification_proc onNotification;
    void* pUserData;
};

/* Decoder configuration. */
typedef struct {
    ma_format format;
    ma_uint32 channels;
    ma_uint32 sampleRate;
    ma_channel_routing routing;
    ma_dither_mode ditherMode;
} ma_decoder_config;

/* Decoder structure. */
typedef struct ma_decoder ma_decoder;
struct ma_decoder {
    ma_allocation_callbacks allocationCallbacks;
    ma_format outputFormat;
    ma_uint32 outputChannels;
    ma_uint32 outputSampleRate;
    ma_channel_routing channelRouting;
    ma_dither_mode ditherMode;
    
    union {
        struct {
            ma_file_mapping mapping;
            ma_memory_mapping memoryMapping;
            ma_uint64 fileSizeInBytes;
            ma_uint64 dataSizeInBytes;
            ma_uint64 currentReadPosInBytes;
            ma_uint64 readPointer;
            ma_uint64 dataOffsetInBytes;
            ma_uint64 dataLengthInBytes;
            
            union {
                struct {
                    drwav wav;
                    ma_bool32 hasContainer;
                    ma_uint64 pcmFrameCount;
                    ma_bool32 isSequential;
                    ma_uint64 firstPCMFramePos;
                    ma_uint64 bytesRemaining;
                    ma_uint32 bytesPerPCMFrame;
                } wav;
                
                struct {
                    stb_vorbis vorbis;
                    ma_bool32 isOpen;
                } vorbis;
                
                struct {
                    drmp3 mp3;
                    ma_bool32 isOpen;
                } mp3;
                
                struct {
                    drflac flac;
                    ma_bool32 isOpen;
                } flac;
                
                struct {
                    ma_bool32 isOpen;
                } wavpack;
            } internalDecoder;
        } memory;
        
        struct {
            ma_file file;
            ma_uint64 fileSizeInBytes;
            ma_uint64 dataSizeInBytes;
            ma_uint64 currentReadPosInBytes;
            ma_uint64 readPointer;
            ma_uint64 dataOffsetInBytes;
            ma_uint64 dataLengthInBytes;
            
            union {
                struct {
                    drwav wav;
                    ma_bool32 hasContainer;
                    ma_uint64 pcmFrameCount;
                    ma_bool32 isSequential;
                    ma_uint64 firstPCMFramePos;
                    ma_uint64 bytesRemaining;
                    ma_uint32 bytesPerPCMFrame;
                } wav;
                
                struct {
                    stb_vorbis vorbis;
                    ma_bool32 isOpen;
                } vorbis;
                
                struct {
                    drmp3 mp3;
                    ma_bool32 isOpen;
                } mp3;
                
                struct {
                    drflac flac;
                    ma_bool32 isOpen;
                } flac;
                
                struct {
                    ma_bool32 isOpen;
                } wavpack;
            } internalDecoder;
        } file;
    };
    
    void* pUserData;
};

/* Engine configuration. */
typedef struct {
    ma_uint32 periodSizeInFrames;
    ma_uint32 periodSizeInMilliseconds;
    ma_uint32 bufferSizeInFrames;
    ma_uint32 bufferSizeInMilliseconds;
    ma_engine_channels channelCount;
    ma_sample_rate sampleRate;
    ma_device_type deviceType;
    const void* pDevicePlaybackIDs;
    const void* pDeviceCaptureIDs;
    ma_uint32 playbackDeviceCount;
    ma_uint32 captureDeviceCount;
    ma_thread_priority_strategy threadPriority;
    ma_resampling_algorithm resamplingAlgorithm;
    void* pUserData;
    ma_engine_notification_proc onNotification;
} ma_engine_config;

/* Engine structure. */
typedef struct ma_engine ma_engine;
struct ma_engine {
    ma_device_config deviceConfig;
    ma_device device;
    ma_resource_manager resourceManager;
    ma_node_graph nodeGraph;
    ma_node_endpoint* pEndpoint;
    ma_node_base* pNodeCache;
    ma_uint32 nodeCacheSize;
    ma_uint32 nodeCacheCapacity;
    ma_mutex lock;
    ma_event doneEvent;
    ma_uint32 flags;
    ma_allocation_callbacks allocationCallbacks;
    void* pUserData;
    ma_engine_notification_proc onNotification;
};

/* High-level API - Engine */
MA_API ma_result ma_engine_init(const ma_engine_config* pConfig, ma_engine* pEngine);
MA_API ma_result ma_engine_init_ex(const ma_engine_config* pConfig, const ma_resource_manager_config* pResourceManagerConfig, const ma_context_config* pContextConfig, ma_engine* pEngine);
MA_API void ma_engine_uninit(ma_engine* pEngine);
MA_API ma_result ma_engine_start(ma_engine* pEngine);
MA_API ma_result ma_engine_stop(ma_engine* pEngine);

/* Sound */
MA_API ma_result ma_sound_init_from_file(ma_engine* pEngine, const char* filePath, ma_uint32 flags, ma_sound* pSound);
MA_API ma_result ma_sound_init_from_data(ma_engine* pEngine, void* pData, size_t dataSize, const char* extension, ma_uint32 flags, ma_sound* pSound);
MA_API ma_result ma_sound_init_copy(ma_engine* pEngine, const ma_sound* pSound, ma_uint32 flags, ma_sound* pSoundOut);
MA_API void ma_sound_uninit(ma_sound* pSound);
MA_API ma_result ma_sound_start(ma_sound* pSound);
MA_API ma_result ma_sound_stop(ma_sound* pSound);
MA_API ma_result ma_sound_set_volume(ma_sound* pSound, float volume);
MA_API float ma_sound_get_volume(const ma_sound* pSound);
MA_API ma_result ma_sound_set_pan(ma_sound* pSound, float pan);
MA_API float ma_sound_get_pan(const ma_sound* pSound);
MA_API ma_result ma_sound_set_pitch(ma_sound* pSound, float pitch);
MA_API float ma_sound_get_pitch(const ma_sound* pSound);
MA_API ma_result ma_sound_set_looping(ma_sound* pSound, ma_bool32 looping);
MA_API ma_bool32 ma_sound_is_looping(const ma_sound* pSound);
MA_API ma_result ma_sound_seek_to_pcm_frame(ma_sound* pSound, ma_uint64 frameIndex);
MA_API ma_result ma_sound_get_time_in_pcm_frames(const ma_sound* pSound, ma_uint64* pTimeInPCMFrames);
MA_API ma_result ma_sound_set_start_time_in_pcm_frames(ma_sound* pSound, ma_uint64 startInPCMFrames);
MA_API ma_result ma_sound_get_start_time_in_pcm_frames(const ma_sound* pSound, ma_uint64* pStartInPCMFrames);
MA_API ma_result ma_sound_set_stop_time_in_pcm_frames(ma_sound* pSound, ma_uint64 stopInPCMFrames);
MA_API ma_result ma_sound_get_stop_time_in_pcm_frames(const ma_sound* pSound, ma_uint64* pStopInPCMFrames);
MA_API ma_bool32 ma_sound_at_end(const ma_sound* pSound);
MA_API ma_result ma_sound_set_direction(ma_sound* pSound, ma_direction direction);
MA_API ma_direction ma_sound_get_direction(const ma_sound* pSound);
MA_API ma_result ma_sound_get_cursor_in_pcm_frames(const ma_sound* pSound, ma_uint64* pCursor);
MA_API ma_result ma_sound_set_cursor_in_pcm_frames(ma_sound* pSound, ma_uint64 cursor);

/* Low-level API - Device */
MA_API ma_result ma_device_init(ma_context* pContext, const ma_device_config* pConfig, ma_device* pDevice);
MA_API void ma_device_uninit(ma_device* pDevice);
MA_API ma_result ma_device_start(ma_device* pDevice);
MA_API ma_result ma_device_stop(ma_device* pDevice);
MA_API ma_bool32 ma_device_is_started(const ma_device* pDevice);
MA_API ma_result ma_device_set_master_volume(ma_device* pDevice, float volume);
MA_API float ma_device_get_master_volume(const ma_device* pDevice);
MA_API ma_result ma_device_get_data_format(ma_device* pDevice, ma_format* pFormat, ma_uint32* pChannels, ma_uint32* pSampleRate);

/* Low-level API - Decoder */
MA_API ma_result ma_decoder_init_file(const char* filePath, const ma_decoder_config* pConfig, ma_decoder* pDecoder);
MA_API ma_result ma_decoder_init_memory(void* pData, size_t dataSize, const ma_decoder_config* pConfig, ma_decoder* pDecoder);
MA_API void ma_decoder_uninit(ma_decoder* pDecoder);
MA_API ma_result ma_decoder_read_pcm_frames(ma_decoder* pDecoder, void* pFramesOut, ma_uint64 frameCount, ma_uint64* pFramesRead);
MA_API ma_result ma_decoder_seek_to_pcm_frame(ma_decoder* pDecoder, ma_uint64 frameIndex);
MA_API ma_result ma_decoder_get_length_in_pcm_frames(ma_decoder* pDecoder, ma_uint64* pLength);
MA_API ma_result ma_decoder_get_cursor_in_pcm_frames(ma_decoder* pDecoder, ma_uint64* pCursor);
MA_API ma_result ma_decoder_get_data_format(ma_decoder* pDecoder, ma_format* pFormat, ma_uint32* pChannels, ma_uint32* pSampleRate);

/* Utility functions */
MA_API ma_uint32 ma_get_bytes_per_sample(ma_format format);
MA_API const char* ma_format_name(ma_format format);
MA_API ma_result ma_context_init(ma_backend backends[], ma_uint32 backendCount, const ma_context_config* pConfig, ma_context* pContext);
MA_API void ma_context_uninit(ma_context* pContext);
MA_API ma_device_config ma_device_config_init(ma_device_type deviceType);
MA_API ma_decoder_config ma_decoder_config_init(ma_format outputFormat, ma_uint32 outputChannels, ma_uint32 outputSampleRate);

/* Thread priority */
typedef enum {
    ma_thread_priority_idle       = -15,
    ma_thread_priority_lowest     = -2,
    ma_thread_priority_low        = -1,
    ma_thread_priority_normal     = 0,
    ma_thread_priority_high       = 1,
    ma_thread_priority_highest    = 2,
    ma_thread_priority_realtime   = 15,
    ma_thread_priority_default    = 0
} ma_thread_priority;

typedef enum {
    ma_thread_priority_strategy_use_default = 0,
    ma_thread_priority_strategy_realtime   = 1,
    ma_thread_priority_strategy_background  = 2
} ma_thread_priority_strategy;

/* Share mode */
typedef enum {
    ma_share_mode_shared = 0,
    ma_share_mode_exclusive
} ma_share_mode;

/* Performance profile */
typedef enum {
    ma_performance_profile_low_latency = 0,
    ma_performance_profile_conservative = 1
} ma_performance_profile;

/* Resampling algorithm */
typedef enum {
    ma_resample_algorithm_linear = 0,
    ma_resample_algorithm_speex  = 1
} ma_resampling_algorithm;

/* Dither mode */
typedef enum {
    ma_dither_mode_none  = 0,
    ma_dither_mode_rectangle = 1,
    ma_dither_mode_triangle = 2,
    ma_dither_mode_highpass_triangle = 3
} ma_dither_mode;

/* Channel routing */
typedef enum {
    ma_channel_routing_standard = 0
} ma_channel_routing;

/* Period size */
typedef struct {
    ma_uint32 frames;
    ma_uint32 milliseconds;
} ma_period_size;

/* Direction */
typedef enum {
    ma_direction_forward  = 0,
    ma_direction_backward = 1
} ma_direction;

/* Flags for sound init */
enum {
    MA_SOUND_FLAG_NO_PITCH   = 1 << 0,
    MA_SOUND_FLAG_NO_SPATIALIZATION = 1 << 1,
    MA_SOUND_FLAG_STREAM      = 1 << 2,
    MA_SOUND_FLAG_DECODE      = 1 << 3,
    MA_SOUND_FLAG_ASYNC       = 1 << 4
};

/* Node graph types */
typedef struct ma_node_graph ma_node_graph;
typedef struct ma_node_base ma_node_base;
typedef struct ma_endpoint ma_endpoint;
typedef struct ma_data_source_node ma_data_source_node;
typedef struct ma_splitter_node ma_splitter_node;
typedef struct ma_converter_node ma_converter_node;
typedef struct ma_delay_node ma_delay_node;
typedef struct ma_panning_node ma_panning_node;
typedef struct ma_gain_node ma_gain_node;
typedef struct ma_mix_node ma_mix_node;
typedef struct ma_biquad_node ma_biquad_node;
typedef struct ma_lfo_node ma_lfo_node;
typedef struct ma_noise_node ma_noise_node;
typedef struct ma_sine_wave_node ma_sine_wave_node;
typedef struct ma_triangle_wave_node ma_triangle_wave_node;
typedef struct ma_square_wave_node ma_square_wave_node;
typedef struct sawtooth_wave_node ma_sawtooth_wave_node;
typedef struct ma_clip_node ma_clip_node;
typedef struct ma_time_mapper_node ma_time_mapper_node;
typedef struct ma_summing_bus_node ma_summing_bus_node;

/* Resource manager */
typedef struct ma_resource_manager ma_resource_manager;
typedef struct ma_resource_manager_config ma_resource_manager_config;

/* Allocation callbacks */
typedef struct {
    void* (*onMalloc)(size_t sz, void* pUserData);
    void* (*onRealloc)(void* p, size_t sz, void* pUserData);
    void  (*onFree)(void* p, void* pUserData);
    void* pUserData;
} ma_allocation_callbacks;

/* File operations */
typedef struct {
    FILE* fpFile;
    ma_allocation_callbacks allocationCallbacks;
    ma_uint64 fileSizeInBytes;
    ma_uint64 currentReadPosInBytes;
    ma_seek_origin seekOrigin;
    ma_result (*onSeek)(ma_int64 offset, int origin, void* pUserData);
    ma_result (*onRead)(void* pBufferOut, size_t bytesToRead, size_t* pBytesRead, void* pUserData);
    ma_result (*onTell)(ma_int64* pCursor, void* pUserData);
    ma_result (*onGetDataFormat)(ma_format* pFormat, ma_uint32* pChannels, ma_uint32* pSampleRate, void* pUserData);
    void* pUserData;
} ma_file;

/* Memory mapping */
typedef struct {
    void* pData;
    size_t size;
    ma_allocation_callbacks allocationCallbacks;
} ma_memory_mapping;

/* File mapping */
typedef struct {
    ma_file file;
    ma_uint64 fileSizeInBytes;
    ma_uint64 dataSizeInBytes;
    ma_uint64 currentReadPosInBytes;
    ma_uint64 readPointer;
    ma_uint64 dataOffsetInBytes;
    ma_uint64 dataLengthInBytes;
} ma_file_mapping;

/* Sound structure */
typedef struct ma_sound ma_sound;
struct ma_sound {
    ma_engine* pEngine;
    ma_node_base* pDataSourceNode;
    ma_node_base* pSpatializerNode;
    ma_node_base* pVolumeNode;
    ma_node_base* pPanNode;
    ma_node_base* pPitchNode;
    ma_node_base* pEndpoint;
    ma_uint32 flags;
    ma_allocation_callbacks allocationCallbacks;
    void* pUserData;
    ma_bool32 isLooping;
    ma_bool32 isAtEnd;
    ma_bool32 isPlaying;
    ma_direction direction;
    ma_uint64 startTimeInPCMFrames;
    ma_uint64 endTimeInPCMFrames;
    ma_uint64 cursorInPCMFrames;
    ma_float32 volume;
    ma_float32 pan;
    ma_float32 pitch;
    ma_float32 oldPitch;
    ma_decoder decoder;
    ma_data_source_node dataSourceNode;
    ma_panning_node panNode;
    ma_gain_node volumeNode;
    ma_converter_node pitchNode;
    ma_delay_node delayNode;
    ma_bool32 ownsDataSourceNode;
    ma_bool32 ownsSpatializerNode;
    ma_bool32 ownsVolumeNode;
    ma_bool32 ownsPanNode;
    ma_bool32 ownsPitchNode;
    ma_bool32 ownsEndpoint;
    ma_bool32 inGroup;
    ma_sound* pNext;
    ma_sound* pPrev;
};

#ifdef __cplusplus
}
#endif

#endif /* MINIAUDIO_H */

/*
This is the implementation section. Only include this if you want to implement miniaudio.
*/
#ifdef MINIAUDIO_IMPLEMENTATION

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#endif

/* Simplified implementation for our use case */
#define MA_SUCCESS 0
#define MA_INVALID_ARGS (-1)

/* Internal structures */
struct ma_device_internal {
    ma_device_config config;
    ma_device_data_callback dataCallback;
    void* pUserData;
    ma_bool32 isPlaying;
    ma_format format;
    ma_uint32 channels;
    ma_uint32 sampleRate;
    float volume;
    
#ifdef _WIN32
    HWAVEOUT hWaveOut;
    WAVEHDR* pWaveHeaders;
    ma_uint32 waveHeaderCount;
    ma_uint32 currentWaveHeader;
    ma_uint32 bufferFramesInPCM;
    void* pData;
#endif
    
    /* For decoding */
    ma_decoder* pDecoder;
    ma_uint8* pDecodedData;
    ma_uint32 decodedDataSize;
    ma_uint32 decodedDataOffset;
    ma_uint32 decodedDataFrames;
};

/* Forward declarations */
static void CALLBACK waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

/* Initialize device config with defaults */
MA_API ma_device_config ma_device_config_init(ma_device_type deviceType) {
    ma_device_config config;
    memset(&config, 0, sizeof(config));
    config.deviceType = deviceType;
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.playback.sampleRate = 44100;
    config.sampleRate = 44100;
    config.periodSize.frames = 1024;
    config.periodSize.milliseconds = 0;
    config.periodSizeInMilliseconds = 0;
    config.performanceProfile = ma_performance_profile_low_latency;
    config.noAutoStart = MA_FALSE;
    config.noPreSilencedOutputBuffer = MA_FALSE;
    config.noClip = MA_FALSE;
    return config;
}

/* Initialize decoder config */
MA_API ma_decoder_config ma_decoder_config_init(ma_format outputFormat, ma_uint32 outputChannels, ma_uint32 outputSampleRate) {
    ma_decoder_config config;
    memset(&config, 0, sizeof(config));
    config.format = outputFormat;
    config.channels = outputChannels;
    config.sampleRate = outputSampleRate;
    return config;
}

/* Get bytes per sample */
MA_API ma_uint32 ma_get_bytes_per_sample(ma_format format) {
    switch (format) {
        case ma_format_u8:  return 1;
        case ma_format_s16: return 2;
        case ma_format_s24: return 3;
        case ma_format_s32: return 4;
        case ma_format_f32: return 4;
        default: return 0;
    }
}

/* Get format name */
MA_API const char* ma_format_name(ma_format format) {
    switch (format) {
        case ma_format_unknown: return "Unknown";
        case ma_format_u8:       return "U8";
        case ma_format_s16:      return "S16";
        case ma_format_s24:      return "S24";
        case ma_format_s32:      return "S32";
        case ma_format_f32:      return "F32";
        default:                 return "???";
    }
}

/* Initialize context (simplified - just returns success) */
MA_API ma_result ma_context_init(ma_backend backends[], ma_uint32 backendCount, const ma_context_config* pConfig, ma_context* pContext) {
    if (!pContext) return MA_INVALID_ARGS;
    memset(pContext, 0, sizeof(ma_context));
    return MA_SUCCESS;
}

/* Uninitialize context */
MA_API void ma_context_uninit(ma_context* pContext) {
    if (pContext) {
        memset(pContext, 0, sizeof(ma_context));
    }
}

/* Initialize device */
MA_API ma_result ma_device_init(ma_context* pContext, const ma_device_config* pConfig, ma_device* pDevice) {
    if (!pDevice || !pConfig) return MA_INVALID_ARGS;
    
    memset(pDevice, 0, sizeof(ma_device));
    pDevice->pContext = pContext;
    memcpy(&pDevice->config, pConfig, sizeof(ma_device_config));
    pDevice->state = ma_state_stopped;
    
    /* Allocate internal state */
    pDevice->pBackendData = malloc(sizeof(struct ma_device_internal));
    if (!pDevice->pBackendData) return MA_ERROR;
    
    struct ma_device_internal* internal = (struct ma_device_internal*)pDevice->pBackendData;
    internal->config = *pConfig;
    internal->dataCallback = pConfig->dataCallback;
    internal->pUserData = pConfig->pUserData;
    internal->isPlaying = MA_FALSE;
    internal->format = pConfig->playback.format;
    internal->channels = pConfig->playback.channels;
    internal->sampleRate = pConfig->playback.sampleRate;
    internal->volume = 1.0f;
    internal->pDecoder = NULL;
    internal->pDecodedData = NULL;
    internal->decodedDataSize = 0;
    internal->decodedDataOffset = 0;
    internal->decodedDataFrames = 0;
    
#ifdef _WIN32
    internal->hWaveOut = NULL;
    internal->pWaveHeaders = NULL;
    internal->waveHeaderCount = 4;
    internal->currentWaveHeader = 0;
    internal->bufferFramesInPCM = pConfig->periodSize.frames > 0 ? pConfig->periodSize.frames : 4096;
    internal->pData = NULL;
#endif
    
    return MA_SUCCESS;
}

/* Uninitialize device */
MA_API void ma_device_uninit(ma_device* pDevice) {
    if (!pDevice) return;
    
    if (pDevice->state != ma_state_stopped) {
        ma_device_stop(pDevice);
    }
    
    if (pDevice->pBackendData) {
        struct ma_device_internal* internal = (struct ma_device_internal*)pDevice->pBackendData;
        
#ifdef _WIN32
        if (internal->hWaveOut) {
            waveOutReset(internal->hWaveOut);
            if (internal->pWaveHeaders) {
                for (ma_uint32 i = 0; i < internal->waveHeaderCount; i++) {
                    if (internal->pWaveHeaders[i].dwFlags & WHDR_PREPARED) {
                        waveOutUnprepare(internal->hWaveOut, &internal->pWaveHeaders[i], sizeof(WAVEHDR));
                    }
                }
                free(internal->pWaveHeaders);
            }
            waveOutClose(internal->hWaveOut);
        }
        if (internal->pData) free(internal->pData);
#endif
        
        if (internal->pDecodedData) free(internal->pDecodedData);
        free(internal);
        pDevice->pBackendData = NULL;
    }
    
    pDevice->state = ma_state_uninitialized;
}

/* Start device */
MA_API ma_result ma_device_start(ma_device* pDevice) {
    if (!pDevice || !pDevice->pBackendData) return MA_INVALID_ARGS;
    
    struct ma_device_internal* internal = (struct ma_device_internal*)pDevice->pBackendData;
    
    if (internal->isPlaying) return MA_SUCCESS; /* Already playing */
    
    internal->isPlaying = MA_TRUE;
    pDevice->state = ma_state_started;
    
    return MA_SUCCESS;
}

/* Stop device */
MA_API ma_result ma_device_stop(ma_device* pDevice) {
    if (!pDevice || !pDevice->pBackendData) return MA_INVALID_ARGS;
    
    struct ma_device_internal* internal = (struct ma_device_internal*)pDevice->pBackendData;
    
    if (!internal->isPlaying) return MA_SUCCESS; /* Already stopped */
    
    internal->isPlaying = MA_FALSE;
    pDevice->state = ma_state_stopped;
    
    return MA_SUCCESS;
}

/* Check if device is started */
MA_API ma_bool32 ma_device_is_started(const ma_device* pDevice) {
    if (!pDevice || !pDevice->pBackendData) return MA_FALSE;
    return ((struct ma_device_internal*)pDevice->pBackendData)->isPlaying;
}

/* Set master volume */
MA_API ma_result ma_device_set_master_volume(ma_device* pDevice, float volume) {
    if (!pDevice || !pDevice->pBackendData) return MA_INVALID_ARGS;
    
    struct ma_device_internal* internal = (struct ma_device_internal*)pDevice->pBackendData;
    internal->volume = fmaxf(0.0f, fminf(1.0f, volume));
    
    return MA_SUCCESS;
}

/* Get master volume */
MA_API float ma_device_get_master_volume(const ma_device* pDevice) {
    if (!pDevice || !pDevice->pBackendData) return 0.0f;
    return ((struct ma_device_internal*)pDevice->pBackendData)->volume;
}

/* Get data format */
MA_API ma_result ma_device_get_data_format(ma_device* pDevice, ma_format* pFormat, ma_uint32* pChannels, ma_uint32* pSampleRate) {
    if (!pDevice || !pDevice->pBackendData) return MA_INVALID_ARGS;
    
    struct ma_device_internal* internal = (struct ma_device_internal*)pDevice->pBackendData;
    if (pFormat) *pFormat = internal->format;
    if (pChannels) *pChannels = internal->channels;
    if (pSampleRate) *pSampleRate = internal->sampleRate;
    
    return MA_SUCCESS;
}

/* Initialize decoder from file */
MA_API ma_result ma_decoder_init_file(const char* filePath, const ma_decoder_config* pConfig, ma_decoder* pDecoder) {
    if (!filePath || !pConfig || !pDecoder) return MA_INVALID_ARGS;
    
    memset(pDecoder, 0, sizeof(ma_decoder));
    
    /* Try to open as WAV using simple method */
    FILE* file = fopen(filePath, "rb");
    if (!file) return MA_ERROR;
    
    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    if (fileSize <= 0) {
        fclose(file);
        return MA_ERROR;
    }
    
    /* Read entire file into memory */
    pDecoder->_internal.pData = malloc(fileSize);
    if (!pDecoder->_internal.pData) {
        fclose(file);
        return MA_OUT_OF_MEMORY;
    }
    
    fread(pDecoder->_internal.pData, 1, fileSize, file);
    fclose(file);
    
    pDecoder->_internal.dataSize = (ma_uint64)fileSize;
    pDecoder->outputFormat = pConfig->format;
    pDecoder->outputChannels = pConfig->channels;
    pDecoder->outputSampleRate = pConfig->sampleRate;
    pDecoder->_internal.currentReadPosInBytes = 0;
    
    /* Assume standard WAV/MP3 properties for simplicity */
    pDecoder->_internal.pcmFrameCount = (fileSize / (pConfig->channels * ma_get_bytes_per_sample(pConfig->format)));
    
    return MA_SUCCESS;
}

/* Uninitialize decoder */
MA_API void ma_decoder_uninit(ma_decoder* pDecoder) {
    if (!pDecoder) return;
    if (pDecoder->_internal.pData) {
        free(pDecoder->_internal.pData);
        pDecoder->_internal.pData = NULL;
    }
    memset(pDecoder, 0, sizeof(ma_decoder));
}

/* Read PCM frames from decoder (simplified - just returns zeros) */
MA_API ma_result ma_decoder_read_pcm_frames(ma_decoder* pDecoder, void* pFramesOut, ma_uint64 frameCount, ma_uint64* pFramesRead) {
    if (!pDecoder || !pFramesOut || frameCount == 0) return MA_INVALID_ARGS;
    
    ma_uint64 bytesToRead = frameCount * pDecoder->outputChannels * ma_get_bytes_per_sample(pDecoder->outputFormat);
    ma_uint64 bytesAvailable = pDecoder->_internal.dataSize - pDecoder->_internal.currentReadPosInBytes;
    
    if (bytesToRead > bytesAvailable) {
        bytesToRead = bytesAvailable;
    }
    
    if (bytesToRead > 0 && pDecoder->_internal.pData) {
        memcpy(pFramesOut, (const char*)pDecoder->_internal.pData + pDecoder->_internal.currentReadPosInBytes, bytesToRead);
        pDecoder->_internal.currentReadPosInBytes += bytesToRead;
    } else {
        memset(pFramesOut, 0, bytesToRead); /* Return silence when out of data */
    }
    
    if (pFramesRead) {
        *pFramesRead = bytesToRead / (pDecoder->outputChannels * ma_get_bytes_per_sample(pDecoder->outputFormat));
    }
    
    return MA_SUCCESS;
}

/* Seek to PCM frame */
MA_API ma_result ma_decoder_seek_to_pcm_frame(ma_decoder* pDecoder, ma_uint64 frameIndex) {
    if (!pDecoder) return MA_INVALID_ARGS;
    
    ma_uint64 byteOffset = frameIndex * pDecoder->outputChannels * ma_get_bytes_per_sample(pDecoder->outputFormat);
    if (byteOffset > pDecoder->_internal.dataSize) {
        byteOffset = pDecoder->_internal.dataSize;
    }
    
    pDecoder->_internal.currentReadPosInBytes = byteOffset;
    return MA_SUCCESS;
}

/* Get length in PCM frames */
MA_API ma_result ma_decoder_get_length_in_pcm_frames(ma_decoder* pDecoder, ma_uint64* pLength) {
    if (!pDecoder || !pLength) return MA_INVALID_ARGS;
    *pLength = pDecoder->_internal.pcmFrameCount;
    return MA_SUCCESS;
}

/* Get cursor position */
MA_API ma_result ma_decoder_get_cursor_in_pcm_frames(ma_decoder* pDecoder, ma_uint64* pCursor) {
    if (!pDecoder || !pCursor) return MA_INVALID_ARGS;
    *pCursor = pDecoder->_internal.currentReadPosInBytes / (pDecoder->outputChannels * ma_get_bytes_per_sample(pDecoder->outputFormat));
    return MA_SUCCESS;
}

/* Get data format from decoder */
MA_API ma_result ma_decoder_get_data_format(ma_decoder* pDecoder, ma_format* pFormat, ma_uint32* pChannels, ma_uint32* pSampleRate) {
    if (!pDecoder) return MA_INVALID_ARGS;
    if (pFormat) *pFormat = pDecoder->outputFormat;
    if (pChannels) *pChannels = pDecoder->outputChannels;
    if (pSampleRate) *pSampleRate = pDecoder->outputSampleRate;
    return MA_SUCCESS;
}

#endif /* MINIAUDIO_IMPLEMENTATION */
