#ifndef CPP_FFMEPG_RTSP_H
#define CPP_FFMEPG_RTSP_H

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>  // 新增，提供 av_image_get_buffer_size 和 av_image_fill_arrays
}

#include <iostream>
#include <cstring> // memcpy
#include <cstdlib>

#include "spdlog/spdlog.h"


class RTSP
{

public:
    RTSP(std::string rtsp_url);

    ~RTSP();

    void get_frame();

    bool is_empty();

    bool stop();

    void set_log_level();

private:
    spdlog::logger *logger;
    std::string rtsp_url;
    pthread_t thread_handler;
    bool is_stop;
    void * run();
    static void* thread_func(void* arg);
    // ffmpeg
    AVFormatContext* fmt_ctx = nullptr;
    int video_stream_index = -1;  // 视频流索引
    AVCodecParameters* codecpar = nullptr;
    const AVCodec* codec = nullptr;  // 解码器
    AVCodecContext* codec_ctx = nullptr;  // 解码器上下文
    SwsContext* sws_ctx = nullptr;  // 像素格式转换
    AVFrame* frame = nullptr;  // 帧
    AVFrame* frame_rgb = nullptr;  // 帧
    AVFrame* frame_bgr = nullptr;  // 帧
    uint8_t* buffer = nullptr;
    AVPacket* pkt = nullptr;  // 未解码帧数据
};

static void* run();

// #ifdef __cplusplus
// extern "C"
// {
// #endif

//     RTSP *create_rtsp(const char* rtsp_url);

//     void stop_rtsp(RTSP *rtsp);

//     CppCvMat get_rtsp_frame(RTSP *rtsp);

//     // 释放图像内存
//     void free_cvmat(CppCvMat *mat);

// #ifdef __cplusplus
// }
// #endif

#endif // CPP_FFMEPG_RTSP_H