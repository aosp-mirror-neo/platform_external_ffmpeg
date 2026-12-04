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
 * Verifies that the hardware decode backends the Android Emulator host
 * media stack expects on this platform are compiled in:
 *
 *   - the AVHWDeviceType is registered in libavutil (hwcontext_*.c linked),
 *   - the H.264 / HEVC / VP9 decoders advertise a matching hwaccel through
 *     avcodec_get_hw_config() (dxva2_*.c / vaapi_*.c / nvdec_*.c /
 *     videotoolbox*.c linked and CONFIG_*_HWACCEL set),
 *   - av_hwdevice_ctx_create() either succeeds or fails with a negative
 *     AVERROR. On machines without a GPU, driver, libva or CUDA runtime the
 *     creation must fail cleanly (never crash) so the emulator can fall back
 *     to software decoding.
 */

#include <stdio.h>
#include <string.h>

#include "libavcodec/avcodec.h"
#include "libavcodec/codec_id.h"
#include "libavutil/buffer.h"
#include "libavutil/error.h"
#include "libavutil/hwcontext.h"

#if defined(_M_X64) || defined(__x86_64__)
#define HWACCEL_TEST_X86_64 1
#else
#define HWACCEL_TEST_X86_64 0
#endif

static const enum AVHWDeviceType expected_types[] = {
#if defined(__APPLE__)
    AV_HWDEVICE_TYPE_VIDEOTOOLBOX,
#elif defined(_WIN32)
    AV_HWDEVICE_TYPE_D3D11VA,
    AV_HWDEVICE_TYPE_DXVA2,
#if HWACCEL_TEST_X86_64
    AV_HWDEVICE_TYPE_CUDA,
#endif
#elif defined(__linux__)
    AV_HWDEVICE_TYPE_VAAPI,
#if HWACCEL_TEST_X86_64
    AV_HWDEVICE_TYPE_CUDA,
#endif
#endif
    AV_HWDEVICE_TYPE_NONE,
};

static int device_type_registered(enum AVHWDeviceType type)
{
    enum AVHWDeviceType t = AV_HWDEVICE_TYPE_NONE;
    while ((t = av_hwdevice_iterate_types(t)) != AV_HWDEVICE_TYPE_NONE) {
        if (t == type)
            return 1;
    }
    return 0;
}

static int decoder_supports_device(const AVCodec *codec,
                                   enum AVHWDeviceType type)
{
    for (int i = 0;; i++) {
        const AVCodecHWConfig *cfg = avcodec_get_hw_config(codec, i);
        if (!cfg)
            return 0;
        if (cfg->device_type == type &&
            (cfg->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX))
            return 1;
    }
}

static int check_codec_hwaccels(const AVCodec *codec, const char *label)
{
    int failures = 0;

    if (!codec) {
        printf("FAIL: no decoder for %s\n", label);
        return 1;
    }

    for (int i = 0; expected_types[i] != AV_HWDEVICE_TYPE_NONE; i++) {
        enum AVHWDeviceType type = expected_types[i];
        const char *type_name = av_hwdevice_get_type_name(type);
        if (!decoder_supports_device(codec, type)) {
            printf("FAIL: %s decoder has no %s hwaccel\n", codec->name,
                   type_name);
            failures++;
        } else {
            printf("OK: %s decoder supports %s\n", codec->name, type_name);
        }
    }
    return failures;
}

static int check_decoder_hwaccels(enum AVCodecID id)
{
    return check_codec_hwaccels(avcodec_find_decoder(id), avcodec_get_name(id));
}

static int check_decoder_hwaccels_by_name(const char *name)
{
    return check_codec_hwaccels(avcodec_find_decoder_by_name(name), name);
}

static int check_device_creation(enum AVHWDeviceType type)
{
    const char *type_name = av_hwdevice_get_type_name(type);
    AVBufferRef *device_ref = NULL;
    int ret;

    if (!device_type_registered(type)) {
        printf("FAIL: %s is not a registered AVHWDeviceType\n", type_name);
        return 1;
    }

    ret = av_hwdevice_ctx_create(&device_ref, type, NULL, NULL, 0);
    if (ret == 0 && device_ref) {
        printf("OK: created %s device (hardware available)\n", type_name);
        av_buffer_unref(&device_ref);
        return 0;
    }
    if (ret < 0 && !device_ref) {
        printf("OK: %s device unavailable, failed cleanly: %s\n", type_name,
               av_err2str(ret));
        return 0;
    }
    printf("FAIL: av_hwdevice_ctx_create(%s) returned %d with ref %p\n",
           type_name, ret, (void *)device_ref);
    av_buffer_unref(&device_ref);
    return 1;
}

int main(void)
{
    int failures = 0;

    if (expected_types[0] == AV_HWDEVICE_TYPE_NONE) {
        printf("FAIL: no hardware decode backend expected on this platform\n");
        return 1;
    }

    failures += check_decoder_hwaccels(AV_CODEC_ID_H264);
    failures += check_decoder_hwaccels(AV_CODEC_ID_HEVC);
    failures += check_decoder_hwaccels(AV_CODEC_ID_VP9);
    failures += check_decoder_hwaccels_by_name("av1");

    for (int i = 0; expected_types[i] != AV_HWDEVICE_TYPE_NONE; i++)
        failures += check_device_creation(expected_types[i]);

#if defined(__linux__)
    /*
     * The emulator maps VAAPI surfaces to AV_PIX_FMT_DRM_PRIME
     * (av_hwframe_map) for zero-copy import into the GPU renderer; that
     * needs hwcontext_drm.c (CONFIG_LIBDRM) on every Linux target.
     */
    if (!device_type_registered(AV_HWDEVICE_TYPE_DRM)) {
        printf("FAIL: drm is not a registered AVHWDeviceType\n");
        failures++;
    } else {
        printf("OK: drm hwcontext registered\n");
    }
#endif

    return failures ? 1 : 0;
}
