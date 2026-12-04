static const FFCodec * const codec_list[] = {
    &ff_gif_encoder,
    &ff_opus_encoder,
#if CONFIG_LIBX264_ENCODER
    &ff_libx264_encoder,
#endif
#if CONFIG_LIBVPX_VP8_ENCODER
    &ff_libvpx_vp8_encoder,
#endif
    &ff_libvpx_vp9_encoder,
#if CONFIG_LIBAOM_AV1_ENCODER
    &ff_libaom_av1_encoder,
#endif
#if CONFIG_H264_VAAPI_ENCODER
    &ff_h264_vaapi_encoder,
#endif
#if CONFIG_HEVC_VAAPI_ENCODER
    &ff_hevc_vaapi_encoder,
#endif
#if CONFIG_VP8_VAAPI_ENCODER
    &ff_vp8_vaapi_encoder,
#endif
#if CONFIG_VP9_VAAPI_ENCODER
    &ff_vp9_vaapi_encoder,
#endif
#if CONFIG_AV1_VAAPI_ENCODER
    &ff_av1_vaapi_encoder,
#endif
#if CONFIG_H264_NVENC_ENCODER
    &ff_h264_nvenc_encoder,
#endif
#if CONFIG_HEVC_NVENC_ENCODER
    &ff_hevc_nvenc_encoder,
#endif
#if CONFIG_AV1_NVENC_ENCODER
    &ff_av1_nvenc_encoder,
#endif
#if CONFIG_H264_VIDEOTOOLBOX_ENCODER
    &ff_h264_videotoolbox_encoder,
#endif
#if CONFIG_HEVC_VIDEOTOOLBOX_ENCODER
    &ff_hevc_videotoolbox_encoder,
#endif
#if CONFIG_H264_MF_ENCODER
    &ff_h264_mf_encoder,
#endif
#if CONFIG_HEVC_MF_ENCODER
    &ff_hevc_mf_encoder,
#endif
#if CONFIG_AV1_MF_ENCODER
    &ff_av1_mf_encoder,
#endif
    &ff_gif_decoder,
    &ff_h264_decoder,
    &ff_hevc_decoder,
#if CONFIG_MPEG4_DECODER
    &ff_mpeg4_decoder,
#endif
    &ff_opus_decoder,
    &ff_vp8_decoder,
    &ff_vp9_decoder,
    &ff_libvpx_vp9_decoder,
    &ff_libdav1d_decoder,
    &ff_av1_decoder,
    NULL };
