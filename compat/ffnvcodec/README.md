# Vendored nv-codec-headers (ffnvcodec)

Header-only, MIT licensed definitions of the NVIDIA CUDA driver and
NVDEC (nvcuvid) APIs, as consumed by FFmpeg (`CONFIG_FFNVCODEC`).
FFmpeg never links against the NVIDIA libraries: `dynlink_loader.h`
`dlopen()`s `libcuda.so.1` / `libnvcuvid.so.1` (`nvcuda.dll` /
`nvcuvid.dll` on Windows) at runtime, so when no NVIDIA driver is
installed `av_hwdevice_ctx_create(AV_HWDEVICE_TYPE_CUDA)` fails cleanly.

## Contents

* `include/ffnvcodec/*.h`: unmodified headers from the release below.
* `LICENSE`: the MIT notice that each header carries.

## Provenance

* Project: https://github.com/FFmpeg/nv-codec-headers
  (mirror of https://git.videolan.org/git/ffmpeg/nv-codec-headers.git)
* Version: n12.1.14.0 (Video Codec SDK 12.1; needs driver >= 530 on Linux / >= 531 on Windows)
* Source: https://github.com/FFmpeg/nv-codec-headers/archive/refs/tags/n12.1.14.0.tar.gz
  (sha256 `2fefaa227d2a3b4170797796425a59d1dd2ed5fd231db9b4244468ba327acd0b`)
* License: MIT (see `LICENSE`)
