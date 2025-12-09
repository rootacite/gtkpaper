//
// Created by acite on 7/26/24.
//

#ifndef GTK_CAIRO_LEARNING_AV_VIDEO_H
#define GTK_CAIRO_LEARNING_AV_VIDEO_H

#include <string>
#include <chrono>
#include <queue>
#include <unordered_map>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
}

#include <portaudio.h>
#include <portaudiocpp/PortAudioCpp.hxx>

class av_video {
    // Video Contexts
    AVStream* pv_stream = nullptr;
    AVPacket* p_packet = nullptr;
    AVFormatContext* p_format_context = nullptr;
    const AVCodec* pv_codec = nullptr;
    AVCodecContext* pv_codec_context = nullptr;
    SwsContext* pv_conv_context = nullptr;
    AVFrame* pv_decode_frame = nullptr;

    AVPixelFormat pv_src_pix_fmt = AV_PIX_FMT_NONE;

    pthread_t pt{};


protected:
    std::unique_ptr<std::byte[]> video_handler(int* ostream, uint32_t* size, int64_t* pts) const;

public:
    explicit av_video(const std::string& path);
    ~av_video();
    [[nodiscard]] int video_buffer_size() const;

    ///
    /// \param ostream out stream
    /// \param size size of the returned buffer
    /// \param pts time
    /// \return 0 for video, 1 for audio, -1 for EOF
    std::unique_ptr<std::byte[]> next(int* ostream, uint32_t* size, int64_t* pts);
    [[nodiscard]] bool seek(int64_t pts) const;
    [[nodiscard]] std::unordered_map<int64_t, std::unique_ptr<std::byte[]>> get_all(int n_threads) const;
public:
    int width;
    int height;
    int64_t length;
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    std::queue<std::unique_ptr<std::byte[]>> audio_buffer;
    PaStream* stream{};
    AVCodecContext* pa_codec_context = nullptr;
    bool exit_flag = false;

    bool success = false;
};


#endif //GTK_CAIRO_LEARNING_AV_VIDEO_H
