# Vendored libva (VA-API) public headers + dlopen shim

This directory lets the Bazel-built FFmpeg compile its VAAPI hardware
decode support (`libavutil/hwcontext_vaapi.c`, `libavcodec/vaapi_*.c`)
on Linux **without** a hard link-time or load-time dependency on
`libva.so.2` / `libva-drm.so.2`, which are not installed on every
distribution the emulator runs on.

## Contents

* `include/va/*.h`: unmodified public headers from the libva release
  below. `va/va_drm.h` is `va/drm/va_drm.h` from the source tree (the
  location it is installed to). `va/va_version.h` was generated from
  `va/va_version.h.in` with `VA_API_VERSION = 1.23.0`.
* `va_shim.c`: defines every `va*` entry point FFmpeg references and
  forwards it to `dlopen("libva.so.2")` / `dlopen("libva-drm.so.2")`.
  When the libraries are missing, `vaGetDisplayDRM()` returns `NULL` and
  `vaInitialize()` returns `VA_STATUS_ERROR_UNIMPLEMENTED`, so
  `av_hwdevice_ctx_create(AV_HWDEVICE_TYPE_VAAPI)` fails cleanly and
  callers fall back to software decoding.
* `LICENSE`: libva's `COPYING` (MIT).

## Provenance

* Project: https://github.com/intel/libva
* Version: libva 2.23.0 (VA-API 1.23.0), tag `2.23.0`
* Source: https://github.com/intel/libva/archive/refs/tags/2.23.0.tar.gz
  (sha256 `b10aceb30e93ddf13b2030eb70079574ba437be9b3b76065caf28a72c07e23e7`)
* License: MIT (see `LICENSE`)

The shim only calls functions that exist in every libva 2.x, so it is
compatible with older runtime libraries too.
