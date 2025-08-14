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
#include "rtsp.hpp"

int main() {
    const char* rtsp_url = "rtsp://admin:ChinaSafety516@192.168.222.63:554/h265/ch1/main/av_stream";
    RTSP rtsp = RTSP("rtsp://admin:ChinaSafety516@192.168.222.63:554/h264/ch1/main/av_stream");
    int cnt = 0;
    while (true) {
        rtsp.get_frame();
        cnt++;
    }

    return 0;
}
