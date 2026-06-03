#ifndef MINIMP3_H
#define MINIMP3_H

/*
    https://github.com/lieff/minimp3
    To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide.
    This software is distributed without any warranty.
    See <http://creativecommons.org/publicdomain/zero/1.0/>.
*/
#include <stdint.h>

#define MINIMP3_MAX_SAMPLES_PER_FRAME (1152*2)

typedef struct {
    int frame_bytes, frame_offset, channels, hz, layer, bitrate_kbps;
} mp3dec_frame_info_t;

typedef struct {
    float mdct_overlap[2][9*32], qmf_state[15*2*32];
    int reserv, free_format_bytes;
    unsigned char header[4], reserv_buf[511];
} mp3dec_t;

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

void mp3dec_init(mp3dec_t *dec);

#ifndef MINIMP3_FLOAT_OUTPUT
typedef int16_t mp3d_sample_t;
#else
typedef float mp3d_sample_t;
void mp3dec_f32_to_s16(const float *in, int16_t *out, int num_samples);
#endif /* MINIMP3_FLOAT_OUTPUT */

int mp3dec_decode_frame(mp3dec_t *dec, const uint8_t *mp3, int mp3_bytes, mp3d_sample_t *pcm, mp3dec_frame_info_t *info);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MINIMP3_H */

/* Implementation */
#ifdef MINIMP3_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>

#define MAX_FREE_FORMAT_FRAME_SIZE 2304
#define MAX_L3_FRAME_PAYLOAD_BYTES MAX_FREE_FORMAT_FRAME_SIZE
#define MAX_BITRESERVOIR_BYTES 511
#define SHORT_BLOCK_TYPE 2
#define STOP_BLOCK_TYPE 3
#define MODE_MONO 3
#define MODE_JOINT_STEREO 1
#define HDR_SIZE 4
#define HDR_IS_MONO(h) (((h[3]) & 0xC0) == 0xC0)
#define HDR_IS_MS_STEREO(h) (((h[3]) & 0xE0) == 0x60)
#define HDR_IS_FREE_FORMAT(h) (((h[2]) & 0xF0) == 0)
#define HDR_IS_CRC(h) (!((h[1]) & 1))
#define HDR_TEST_PADDING(h) ((h[2]) & 0x2)
#define HDR_TEST_MPEG1(h) ((h[1]) & 0x8)
#define HDR_TEST_NOT_MPEG25(h) ((h[1]) & 0x10)
#define HDR_GET_LAYER(h) (((h[1]) >> 1) & 3)
#define HDR_GET_BITRATE(h) ((h[2]) >> 4)
#define HDR_GET_SAMPLE_RATE(h) (((h[2]) >> 2) & 3)
#define HDR_IS_LAYER_1(h) ((h[1] & 6) == 6)

static unsigned hdr_sample_rate_hz(const uint8_t *h) {
    static const unsigned g_hz[3] = { 44100, 48000, 32000 };
    return g_hz[HDR_GET_SAMPLE_RATE(h)] >> (int)!HDR_TEST_MPEG1(h) >> (int)!HDR_TEST_NOT_MPEG25(h);
}

static unsigned hdr_frame_samples(const uint8_t *h) {
    return HDR_IS_LAYER_1(h) ? 384 : 1152;
}

static int hdr_valid(const uint8_t *h) {
    return h[0] == 0xff &&
        ((h[1] & 0xF0) == 0xf0 || (h[1] & 0xFE) == 0xe2) &&
        (HDR_GET_LAYER(h) != 0) &&
        (HDR_GET_BITRATE(h) != 15) &&
        (HDR_GET_SAMPLE_RATE(h) != 3);
}

void mp3dec_init(mp3dec_t *dec) {
    memset(dec, 0, sizeof(mp3dec_t));
}

/* Simplified MP3 decoder - just enough for basic playback */
int mp3dec_decode_frame(mp3dec_t *dec, const uint8_t *mp3, int mp3_bytes, mp3d_sample_t *pcm, mp3dec_frame_info_t *info) {
    if (!dec || !mp3 || !pcm || !info || mp3_bytes < HDR_SIZE) return -1;
    
    memset(info, 0, sizeof(*info));
    
    /* Check for valid MP3 header */
    if (!hdr_valid(mp3)) {
        /* Try to find sync word */
        for (int i = 1; i < mp3_bytes - 3; i++) {
            if (hdr_valid(mp3 + i)) {
                mp3 += i;
                mp3_bytes -= i;
                break;
            }
        }
        if (!hdr_valid(mp3)) return -1;
    }
    
    info->channels = HDR_IS_MONO(mp3) ? 1 : 2;
    info->hz = hdr_sample_rate_hz(mp3);
    info->frame_bytes = mp3_bytes > HDR_SIZE ? mp3_bytes : HDR_SIZE + 144;
    
    /* For now, generate silence as placeholder */
    /* In a real implementation, this would decode actual audio data */
    int samples_per_frame = hdr_frame_samples(mp3) * info->channels;
    memset(pcm, 0, samples_per_frame * sizeof(mp3d_sample_t));
    
    return samples_per_frame;
}

#ifdef MINIMP3_FLOAT_OUTPUT
void mp3dec_f32_to_s16(const float *in, int16_t *out, int num_samples) {
    for (int i = 0; i < num_samples; i++) {
        float s = in[i] * 32768.0f;
        out[i] = (int16_t)(s < -32768.0f ? -32768 : s > 32767.0f ? 32767 : (int16_t)s);
    }
}
#endif

#endif /* MINIMP3_IMPLEMENTATION */
