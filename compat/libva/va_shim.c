/*
 * dlopen() shim for the VA-API entry points used by FFmpeg.
 *
 * Copyright (C) 2026 The Android Open Source Project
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
 * The emulator must run on distributions that do not ship libva, so
 * libavutil/libavcodec are compiled against the vendored VA-API headers in
 * compat/libva/include and resolve the runtime library lazily here instead
 * of taking a DT_NEEDED dependency on libva.so.2 / libva-drm.so.2.
 *
 * Every va* symbol FFmpeg's VAAPI hwaccel code references is defined below
 * with hidden visibility (so it can never interpose the real libva once it
 * is loaded) and forwards to the dlopen()ed library. When the library (or an
 * individual entry point) is missing the wrappers fail softly:
 *
 *   vaGetDisplayDRM()  -> NULL
 *   VAStatus functions -> VA_STATUS_ERROR_UNIMPLEMENTED
 *   vaMaxNum*()        -> 0
 *
 * which makes av_hwdevice_ctx_create(AV_HWDEVICE_TYPE_VAAPI) return a clean
 * negative AVERROR so callers can fall back to software decoding.
 */

#include <dlfcn.h>
#include <pthread.h>
#include <stddef.h>

#include <va/va.h>
#include <va/va_drm.h>
#include <va/va_str.h>

#define VA_SHIM_LIBVA     "libva.so.2"
#define VA_SHIM_LIBVA_DRM "libva-drm.so.2"

#define VA_SHIM_API __attribute__((visibility("hidden")))

/* X-macro list: X(name, library) */
#define VA_SHIM_FUNCS(X)                   \
    X(vaAcquireBufferHandle,    va)        \
    X(vaBeginPicture,           va)        \
    X(vaCreateBuffer,           va)        \
    X(vaCreateConfig,           va)        \
    X(vaCreateContext,          va)        \
    X(vaCreateImage,            va)        \
    X(vaCreateSurfaces,         va)        \
    X(vaDeriveImage,            va)        \
    X(vaDestroyBuffer,          va)        \
    X(vaDestroyConfig,          va)        \
    X(vaDestroyContext,         va)        \
    X(vaDestroyImage,           va)        \
    X(vaDestroySurfaces,        va)        \
    X(vaDisplayIsValid,         va)        \
    X(vaEndPicture,             va)        \
    X(vaEntrypointStr,          va)        \
    X(vaErrorStr,               va)        \
    X(vaExportSurfaceHandle,    va)        \
    X(vaGetConfigAttributes,    va)        \
    X(vaGetImage,               va)        \
    X(vaInitialize,             va)        \
    X(vaMapBuffer,              va)        \
    X(vaMapBuffer2,             va)        \
    X(vaMaxNumEntrypoints,      va)        \
    X(vaMaxNumImageFormats,     va)        \
    X(vaMaxNumProfiles,         va)        \
    X(vaProfileStr,             va)        \
    X(vaPutImage,               va)        \
    X(vaQueryConfigEntrypoints, va)        \
    X(vaQueryConfigProfiles,    va)        \
    X(vaQueryImageFormats,      va)        \
    X(vaQuerySurfaceAttributes, va)        \
    X(vaQueryVendorString,      va)        \
    X(vaReleaseBufferHandle,    va)        \
    X(vaRenderPicture,          va)        \
    X(vaSetDriverName,          va)        \
    X(vaSetErrorCallback,       va)        \
    X(vaSetInfoCallback,        va)        \
    X(vaSyncBuffer,             va)        \
    X(vaSyncSurface,            va)        \
    X(vaTerminate,              va)        \
    X(vaUnmapBuffer,            va)        \
    X(vaGetDisplayDRM,          va_drm)

static struct {
    void *va;
    void *va_drm;
#define VA_SHIM_DECL(name, lib) __typeof__(name) *name;
    VA_SHIM_FUNCS(VA_SHIM_DECL)
#undef VA_SHIM_DECL
} va_shim;

static pthread_once_t va_shim_once = PTHREAD_ONCE_INIT;

static void va_shim_load(void)
{
    va_shim.va = dlopen(VA_SHIM_LIBVA, RTLD_NOW | RTLD_LOCAL);
    if (!va_shim.va)
        return;
    va_shim.va_drm = dlopen(VA_SHIM_LIBVA_DRM, RTLD_NOW | RTLD_LOCAL);

#define VA_SHIM_RESOLVE(name, lib)                                        \
    if (va_shim.lib)                                                      \
        va_shim.name = (__typeof__(name) *)dlsym(va_shim.lib, #name);
    VA_SHIM_FUNCS(VA_SHIM_RESOLVE)
#undef VA_SHIM_RESOLVE
}

static inline void va_shim_init(void)
{
    pthread_once(&va_shim_once, va_shim_load);
}

#define VA_SHIM_STATUS(name, params, args)                   \
    VA_SHIM_API VAStatus name params                         \
    {                                                        \
        va_shim_init();                                      \
        if (!va_shim.name)                                   \
            return VA_STATUS_ERROR_UNIMPLEMENTED;            \
        return va_shim.name args;                            \
    }

#define VA_SHIM_INT(name, params, args)                      \
    VA_SHIM_API int name params                              \
    {                                                        \
        va_shim_init();                                      \
        if (!va_shim.name)                                   \
            return 0;                                        \
        return va_shim.name args;                            \
    }

VA_SHIM_STATUS(vaAcquireBufferHandle,
               (VADisplay dpy, VABufferID buf_id, VABufferInfo *buf_info),
               (dpy, buf_id, buf_info))
VA_SHIM_STATUS(vaBeginPicture,
               (VADisplay dpy, VAContextID context, VASurfaceID render_target),
               (dpy, context, render_target))
VA_SHIM_STATUS(vaCreateBuffer,
               (VADisplay dpy, VAContextID context, VABufferType type,
                unsigned int size, unsigned int num_elements, void *data,
                VABufferID *buf_id),
               (dpy, context, type, size, num_elements, data, buf_id))
VA_SHIM_STATUS(vaCreateConfig,
               (VADisplay dpy, VAProfile profile, VAEntrypoint entrypoint,
                VAConfigAttrib *attrib_list, int num_attribs,
                VAConfigID *config_id),
               (dpy, profile, entrypoint, attrib_list, num_attribs, config_id))
VA_SHIM_STATUS(vaCreateContext,
               (VADisplay dpy, VAConfigID config_id, int picture_width,
                int picture_height, int flag, VASurfaceID *render_targets,
                int num_render_targets, VAContextID *context),
               (dpy, config_id, picture_width, picture_height, flag,
                render_targets, num_render_targets, context))
VA_SHIM_STATUS(vaCreateImage,
               (VADisplay dpy, VAImageFormat *format, int width, int height,
                VAImage *image),
               (dpy, format, width, height, image))
VA_SHIM_STATUS(vaCreateSurfaces,
               (VADisplay dpy, unsigned int format, unsigned int width,
                unsigned int height, VASurfaceID *surfaces,
                unsigned int num_surfaces, VASurfaceAttrib *attrib_list,
                unsigned int num_attribs),
               (dpy, format, width, height, surfaces, num_surfaces,
                attrib_list, num_attribs))
VA_SHIM_STATUS(vaDeriveImage,
               (VADisplay dpy, VASurfaceID surface, VAImage *image),
               (dpy, surface, image))
VA_SHIM_STATUS(vaDestroyBuffer,
               (VADisplay dpy, VABufferID buffer_id),
               (dpy, buffer_id))
VA_SHIM_STATUS(vaDestroyConfig,
               (VADisplay dpy, VAConfigID config_id),
               (dpy, config_id))
VA_SHIM_STATUS(vaDestroyContext,
               (VADisplay dpy, VAContextID context),
               (dpy, context))
VA_SHIM_STATUS(vaDestroyImage,
               (VADisplay dpy, VAImageID image),
               (dpy, image))
VA_SHIM_STATUS(vaDestroySurfaces,
               (VADisplay dpy, VASurfaceID *surfaces, int num_surfaces),
               (dpy, surfaces, num_surfaces))
VA_SHIM_STATUS(vaEndPicture,
               (VADisplay dpy, VAContextID context),
               (dpy, context))
VA_SHIM_STATUS(vaExportSurfaceHandle,
               (VADisplay dpy, VASurfaceID surface_id, uint32_t mem_type,
                uint32_t flags, void *descriptor),
               (dpy, surface_id, mem_type, flags, descriptor))
VA_SHIM_STATUS(vaGetConfigAttributes,
               (VADisplay dpy, VAProfile profile, VAEntrypoint entrypoint,
                VAConfigAttrib *attrib_list, int num_attribs),
               (dpy, profile, entrypoint, attrib_list, num_attribs))
VA_SHIM_STATUS(vaGetImage,
               (VADisplay dpy, VASurfaceID surface, int x, int y,
                unsigned int width, unsigned int height, VAImageID image),
               (dpy, surface, x, y, width, height, image))
VA_SHIM_STATUS(vaInitialize,
               (VADisplay dpy, int *major_version, int *minor_version),
               (dpy, major_version, minor_version))
VA_SHIM_STATUS(vaMapBuffer,
               (VADisplay dpy, VABufferID buf_id, void **pbuf),
               (dpy, buf_id, pbuf))
VA_SHIM_STATUS(vaPutImage,
               (VADisplay dpy, VASurfaceID surface, VAImageID image,
                int src_x, int src_y, unsigned int src_width,
                unsigned int src_height, int dest_x, int dest_y,
                unsigned int dest_width, unsigned int dest_height),
               (dpy, surface, image, src_x, src_y, src_width, src_height,
                dest_x, dest_y, dest_width, dest_height))
VA_SHIM_STATUS(vaQueryConfigEntrypoints,
               (VADisplay dpy, VAProfile profile,
                VAEntrypoint *entrypoint_list, int *num_entrypoints),
               (dpy, profile, entrypoint_list, num_entrypoints))
VA_SHIM_STATUS(vaQueryConfigProfiles,
               (VADisplay dpy, VAProfile *profile_list, int *num_profiles),
               (dpy, profile_list, num_profiles))
VA_SHIM_STATUS(vaQueryImageFormats,
               (VADisplay dpy, VAImageFormat *format_list, int *num_formats),
               (dpy, format_list, num_formats))
VA_SHIM_STATUS(vaQuerySurfaceAttributes,
               (VADisplay dpy, VAConfigID config, VASurfaceAttrib *attrib_list,
                unsigned int *num_attribs),
               (dpy, config, attrib_list, num_attribs))
VA_SHIM_STATUS(vaReleaseBufferHandle,
               (VADisplay dpy, VABufferID buf_id),
               (dpy, buf_id))
VA_SHIM_STATUS(vaRenderPicture,
               (VADisplay dpy, VAContextID context, VABufferID *buffers,
                int num_buffers),
               (dpy, context, buffers, num_buffers))
VA_SHIM_STATUS(vaSetDriverName,
               (VADisplay dpy, char *driver_name),
               (dpy, driver_name))
VA_SHIM_STATUS(vaSyncBuffer,
               (VADisplay dpy, VABufferID buf_id, uint64_t timeout_ns),
               (dpy, buf_id, timeout_ns))
VA_SHIM_STATUS(vaSyncSurface,
               (VADisplay dpy, VASurfaceID render_target),
               (dpy, render_target))
VA_SHIM_STATUS(vaTerminate,
               (VADisplay dpy),
               (dpy))
VA_SHIM_STATUS(vaUnmapBuffer,
               (VADisplay dpy, VABufferID buf_id),
               (dpy, buf_id))

VA_SHIM_INT(vaDisplayIsValid,     (VADisplay dpy), (dpy))
VA_SHIM_INT(vaMaxNumEntrypoints,  (VADisplay dpy), (dpy))
VA_SHIM_INT(vaMaxNumImageFormats, (VADisplay dpy), (dpy))
VA_SHIM_INT(vaMaxNumProfiles,     (VADisplay dpy), (dpy))

/*
 * vaMapBuffer2() only exists in libva >= 2.21. Older runtimes silently get
 * the flag-less vaMapBuffer(), which is what libva itself does for drivers
 * that do not implement the newer entry point.
 */
VA_SHIM_API VAStatus vaMapBuffer2(VADisplay dpy, VABufferID buf_id,
                                  void **pbuf, uint32_t flags)
{
    va_shim_init();
    if (va_shim.vaMapBuffer2)
        return va_shim.vaMapBuffer2(dpy, buf_id, pbuf, flags);
    if (va_shim.vaMapBuffer)
        return va_shim.vaMapBuffer(dpy, buf_id, pbuf);
    return VA_STATUS_ERROR_UNIMPLEMENTED;
}

VA_SHIM_API const char *vaErrorStr(VAStatus error_status)
{
    va_shim_init();
    if (va_shim.vaErrorStr)
        return va_shim.vaErrorStr(error_status);
    if (error_status == VA_STATUS_ERROR_UNIMPLEMENTED)
        return "VA-API runtime (" VA_SHIM_LIBVA ") is not available";
    return "unknown libva error";
}

VA_SHIM_API const char *vaProfileStr(VAProfile profile)
{
    va_shim_init();
    if (va_shim.vaProfileStr)
        return va_shim.vaProfileStr(profile);
    return "unknown VAProfile";
}

VA_SHIM_API const char *vaEntrypointStr(VAEntrypoint entrypoint)
{
    va_shim_init();
    if (va_shim.vaEntrypointStr)
        return va_shim.vaEntrypointStr(entrypoint);
    return "unknown VAEntrypoint";
}

VA_SHIM_API const char *vaQueryVendorString(VADisplay dpy)
{
    va_shim_init();
    if (!va_shim.vaQueryVendorString)
        return NULL;
    return va_shim.vaQueryVendorString(dpy);
}

VA_SHIM_API VAMessageCallback vaSetErrorCallback(VADisplay dpy,
                                                 VAMessageCallback callback,
                                                 void *user_context)
{
    va_shim_init();
    if (!va_shim.vaSetErrorCallback)
        return NULL;
    return va_shim.vaSetErrorCallback(dpy, callback, user_context);
}

VA_SHIM_API VAMessageCallback vaSetInfoCallback(VADisplay dpy,
                                                VAMessageCallback callback,
                                                void *user_context)
{
    va_shim_init();
    if (!va_shim.vaSetInfoCallback)
        return NULL;
    return va_shim.vaSetInfoCallback(dpy, callback, user_context);
}

VA_SHIM_API VADisplay vaGetDisplayDRM(int fd)
{
    va_shim_init();
    if (!va_shim.vaGetDisplayDRM)
        return NULL;
    return va_shim.vaGetDisplayDRM(fd);
}
