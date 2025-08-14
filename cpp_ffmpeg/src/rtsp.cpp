#include <thread>
#include <chrono>

#include "rtsp.hpp"

RTSP::RTSP(std::string rtsp_url) {
    this->rtsp_url = rtsp_url;
    this->set_log_level();
    this->is_stop = false;

    // 1. 注册所有组件（ffmpeg 4.x 以下需要，5.x 不需要）
    avformat_network_init();

    // 2. 打开RTSP流
    AVDictionary* options = nullptr;
    av_dict_set(&options, "output_format", "101", 0);
    av_dict_set(&options, "rtsp_flags", "prefer_tcp", 0);
    av_dict_set(&options, "rtsp_transport", "tcp", 0); // TCP模式更稳定
    av_dict_set(&options, "stimeout", "2000000", 0);   // 超时时间 2秒（微秒）

    if (avformat_open_input(&fmt_ctx, rtsp_url.c_str(), nullptr, &options) != 0) {
        logger->error("无法打开RTSP流: {}", rtsp_url);
        return;
    }

    // 3. 获取流信息
    if (avformat_find_stream_info(fmt_ctx, nullptr) < 0) {
        logger->error("无法获取流信息");
        return;
    }

    // 4. 查找视频流索引
    for (unsigned int i = 0; i < fmt_ctx->nb_streams; i++) {
        if (fmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            video_stream_index = i;
            break;
        }
    }
    if (video_stream_index == -1) {
        logger->error("未找到视频流");
        return;
    }

    // 5. 查找解码器
    codecpar = fmt_ctx->streams[video_stream_index]->codecpar;
    // codec = avcodec_find_decoder(codecpar->codec_id); // 改成 const AVCodec*
    codec = avcodec_find_decoder_by_name("h264_bm");
    if (!codec) {
        logger->error("找不到解码器，需要的解码器");
        return;
    }

    // 6. 创建解码器上下文
    codec_ctx = avcodec_alloc_context3(codec);
    if (!codec_ctx) {
        logger->error("无法分配解码器上下文");
        return;
    }
    avcodec_parameters_to_context(codec_ctx, codecpar);

    // 7. 打开解码器
    if (avcodec_open2(codec_ctx, codec, nullptr) < 0) {
        logger->error("无法打开解码器");
        return;
    }

    // 8. 创建SwsContext（用于像素格式转换成RGB）
    sws_ctx = sws_getContext(
        codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
        codec_ctx->width, codec_ctx->height, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, nullptr, nullptr, nullptr
    );
    // 转换到BGR24（OpenCV默认格式）
    // sws_ctx = sws_getContext(
    //     codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
    //     codec_ctx->width, codec_ctx->height, AV_PIX_FMT_BGR24,
    //     SWS_BILINEAR, nullptr, nullptr, nullptr
    // );

    // 9. 分配帧和缓冲区
    frame = av_frame_alloc();
    frame_rgb = av_frame_alloc();
    frame_bgr = av_frame_alloc();
    int num_bytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24, codec_ctx->width, codec_ctx->height, 1);
    uint8_t* buffer = (uint8_t*)av_malloc(num_bytes * sizeof(uint8_t));
    av_image_fill_arrays(frame_rgb->data, frame_rgb->linesize, buffer, AV_PIX_FMT_RGB24,
                         codec_ctx->width, codec_ctx->height, 1);
    av_image_fill_arrays(frame_bgr->data, frame_bgr->linesize, buffer, AV_PIX_FMT_RGB24,
                         codec_ctx->width, codec_ctx->height, 1);
    pkt = av_packet_alloc();
    logger->info("开始接收视频帧...");
    pthread_create(&this->thread_handler, NULL, RTSP::thread_func, this);
}

RTSP::~RTSP() {
    logger->info("rtsp 析构函数执行");
    av_packet_free(&pkt);
    av_frame_free(&frame);
    av_frame_free(&frame_bgr);
    av_free(buffer);
    sws_freeContext(sws_ctx);
    avcodec_free_context(&codec_ctx);
    avformat_close_input(&fmt_ctx);
    avformat_network_deinit();
}

void RTSP::set_log_level() {
    auto path = std::getenv("LOG_DEVEL");
    const char* level_str = std::getenv("LOG_DEVEL");
    if (level_str) {
        spdlog::set_level(spdlog::level::from_str(level_str));
    } else {
        spdlog::set_level(spdlog::level::from_str("debug"));
    }
    logger = spdlog::default_logger_raw();
}

void RTSP::get_frame() {
    if (av_read_frame(fmt_ctx, pkt) < 0) {
        logger->error("读取RTSP数据结束或出错");
    }
    if (pkt->stream_index == video_stream_index) {
        // 发送压缩数据到解码器
        if (avcodec_send_packet(codec_ctx, pkt) == 0) {
            // 从解码器获取解码后的帧
            while (avcodec_receive_frame(codec_ctx, frame) == 0) {
                // 转换成RGB格式
                sws_scale(sws_ctx, frame->data, frame->linesize, 0, codec_ctx->height,
                          frame_rgb->data, frame_rgb->linesize);
                // 输出帧信息
                logger->debug("输出帧: {}x{} PTS: {}", codec_ctx->width, codec_ctx->height, frame->pts);
                // TODO: 这里可以把 frame_rgb->data[0] 转成 OpenCV Mat 或保存为图片
            }
        }
    }
    av_packet_unref(pkt);
}

void* RTSP::thread_func(void* arg) {
    RTSP* rtsp = static_cast<RTSP*>(arg);
    rtsp->run();
    return NULL;
}

void * RTSP::run() {
    // while (!this->is_stop) {
    // }
    logger->info("RTSP::run 退出");
    return NULL;
}

bool RTSP::stop() {
    logger->info("RTSP::stop 接收到退出请求");
    this->is_stop = true;
    pthread_join(this->thread_handler, NULL);
    return true;
}

bool RTSP::is_empty() {
    return false;
}

// // RUST FFI
// RTSP *create_rtsp(const char* rtsp_url) {
//     return new RTSP(rtsp_url);
// }

// void stop_rtsp(RTSP *rtsp) {
//     rtsp->stop();
// }

// CppCvMat get_rtsp_frame(RTSP *rtsp) {
//     return rtsp->get_frame();
// }

// // 释放图像内存
// void free_cvmat(CppCvMat *mat) {
//     if (mat && mat->data)
//     {
//         delete static_cast<std::vector<uint8_t>*>(mat->buffer_ptr); // 释放 vector 内存
//         // delete[] mat->data; // 释放 vector 内存
//         mat->buffer_ptr = nullptr;
//         mat->data = nullptr;
//     }
// }