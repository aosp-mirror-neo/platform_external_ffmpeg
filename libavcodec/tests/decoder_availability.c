/*
 * Copyright 2026 The Android Open Source Project
 *
 * This file is part of FFmpeg.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

/*
 * Verifies that the native video decoders the Android Emulator host media
 * stack relies on (H.264, HEVC, VP8, VP9) are compiled in on this platform
 * and can be opened. Opening the context runs the per-arch DSP init
 * (x86 SIMD / aarch64 NEON), so a missing *_init.c source shows up here
 * instead of at emulator runtime.
 */

#include <stdio.h>
#include <string.h>

#include "config_components.h"
#include "libavcodec/avcodec.h"
#include "libavcodec/codec_id.h"

static int check_open(const AVCodec *codec)
{
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    int ret;

    if (!ctx) {
        printf("FAIL: cannot allocate context for %s\n", codec->name);
        return 1;
    }
    ret = avcodec_open2(ctx, codec, NULL);
    avcodec_free_context(&ctx);
    if (ret < 0) {
        printf("FAIL: avcodec_open2 failed for %s (%d)\n", codec->name, ret);
        return 1;
    }
    return 0;
}

static int check_open_encoder(const AVCodec *codec)
{
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    int ret;

    if (!ctx) {
        printf("FAIL: cannot allocate encoder context for %s\n", codec->name);
        return 1;
    }
    ctx->width = 64;
    ctx->height = 64;
    ctx->pix_fmt = AV_PIX_FMT_YUV420P;
    ctx->time_base = (AVRational){1, 30};
    ctx->framerate = (AVRational){30, 1};
    ctx->bit_rate = 200000;
    ret = avcodec_open2(ctx, codec, NULL);
    avcodec_free_context(&ctx);
    if (ret < 0) {
        printf("FAIL: avcodec_open2 failed for encoder %s (%d)\n", codec->name, ret);
        return 1;
    }
    return 0;
}

static int check_encoder(enum AVCodecID id, const char *expected_name)
{
    const AVCodec *codec = avcodec_find_encoder(id);

    if (!codec) {
        printf("FAIL: no encoder for %s\n", avcodec_get_name(id));
        return 1;
    }
    if (strcmp(codec->name, expected_name) != 0) {
        printf("FAIL: expected default encoder '%s' for %s, got '%s'\n",
               expected_name, avcodec_get_name(id), codec->name);
        return 1;
    }
    if (check_open_encoder(codec) != 0)
        return 1;

    printf("OK encoder: %s -> %s\n", avcodec_get_name(id), codec->name);
    return 0;
}

static int check_encoder_registered(const char *name, enum AVCodecID expected_id)
{
    const AVCodec *codec = avcodec_find_encoder_by_name(name);

    if (!codec) {
        printf("FAIL: no encoder named '%s'\n", name);
        return 1;
    }
    if (codec->id != expected_id) {
        printf("FAIL: encoder '%s' has id %d, expected %d\n",
               name, codec->id, expected_id);
        return 1;
    }
    printf("OK encoder registered: %s (id %s)\n",
           codec->name, avcodec_get_name(expected_id));
    return 0;
}

static int check_decoder(enum AVCodecID id, const char* expected_name)
{
    const AVCodec *codec = avcodec_find_decoder(id);

    if (!codec) {
        printf("FAIL: no decoder for %s\n", avcodec_get_name(id));
        return 1;
    }
    if (strcmp(codec->name, expected_name) != 0) {
        printf("FAIL: expected default decoder '%s' for %s, got '%s'\n",
               expected_name, avcodec_get_name(id), codec->name);
        return 1;
    }
    if (check_open(codec) != 0)
        return 1;

    printf("OK: %s -> %s\n", avcodec_get_name(id), codec->name);
    return 0;
}

static int check_decoder_by_name(const char *name, enum AVCodecID expected_id)
{
    const AVCodec *codec = avcodec_find_decoder_by_name(name);

    if (!codec) {
        printf("FAIL: no decoder named '%s'\n", name);
        return 1;
    }
    if (codec->id != expected_id) {
        printf("FAIL: decoder '%s' has id %d, expected %d\n",
               name, codec->id, expected_id);
        return 1;
    }
    if (check_open(codec) != 0)
        return 1;

    printf("OK: %s (id %s)\n", codec->name, avcodec_get_name(expected_id));
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += check_decoder(AV_CODEC_ID_H264, "h264");
    failures += check_decoder(AV_CODEC_ID_HEVC, "hevc");
    failures += check_decoder(AV_CODEC_ID_VP8,  "vp8");
    failures += check_decoder(AV_CODEC_ID_VP9,  "vp9");
    failures += check_decoder(AV_CODEC_ID_AV1,  "libdav1d");
    failures += check_decoder_by_name("av1", AV_CODEC_ID_AV1);

#if CONFIG_LIBX264_ENCODER
    failures += check_encoder(AV_CODEC_ID_H264, "libx264");
#endif
    failures += check_encoder(AV_CODEC_ID_VP8,  "libvpx");
    failures += check_encoder(AV_CODEC_ID_VP9,  "libvpx-vp9");
    failures += check_encoder(AV_CODEC_ID_AV1,  "libaom-av1");

#if CONFIG_H264_VAAPI_ENCODER
    failures += check_encoder_registered("h264_vaapi", AV_CODEC_ID_H264);
#endif
#if CONFIG_HEVC_VAAPI_ENCODER
    failures += check_encoder_registered("hevc_vaapi", AV_CODEC_ID_HEVC);
#endif
#if CONFIG_VP8_VAAPI_ENCODER
    failures += check_encoder_registered("vp8_vaapi",  AV_CODEC_ID_VP8);
#endif
#if CONFIG_VP9_VAAPI_ENCODER
    failures += check_encoder_registered("vp9_vaapi",  AV_CODEC_ID_VP9);
#endif
#if CONFIG_AV1_VAAPI_ENCODER
    failures += check_encoder_registered("av1_vaapi",  AV_CODEC_ID_AV1);
#endif
#if CONFIG_H264_NVENC_ENCODER
    failures += check_encoder_registered("h264_nvenc", AV_CODEC_ID_H264);
#endif
#if CONFIG_HEVC_NVENC_ENCODER
    failures += check_encoder_registered("hevc_nvenc", AV_CODEC_ID_HEVC);
#endif
#if CONFIG_AV1_NVENC_ENCODER
    failures += check_encoder_registered("av1_nvenc",  AV_CODEC_ID_AV1);
#endif
#if CONFIG_H264_VIDEOTOOLBOX_ENCODER
    failures += check_encoder_registered("h264_videotoolbox", AV_CODEC_ID_H264);
#endif
#if CONFIG_HEVC_VIDEOTOOLBOX_ENCODER
    failures += check_encoder_registered("hevc_videotoolbox", AV_CODEC_ID_HEVC);
#endif
#if CONFIG_H264_MF_ENCODER
    failures += check_encoder_registered("h264_mf", AV_CODEC_ID_H264);
#endif
#if CONFIG_HEVC_MF_ENCODER
    failures += check_encoder_registered("hevc_mf", AV_CODEC_ID_HEVC);
#endif
#if CONFIG_AV1_MF_ENCODER
    failures += check_encoder_registered("av1_mf",  AV_CODEC_ID_AV1);
#endif

    return failures ? 1 : 0;
}
