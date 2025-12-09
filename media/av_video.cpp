//
// Created by acite on 7/26/24.
//

#include <atomic>
#include "av_video.h"

#include <condition_variable>
#include <unordered_map>

#include <thread>
#include <future>
#include <vector>
#include <mutex>

#define CHECK(x) if(x!=0)return;

av_video::~av_video() {
    if(p_packet) av_packet_free(&p_packet);
    if(p_format_context) avformat_close_input(&p_format_context);
    if(pv_codec_context) avcodec_free_context(&pv_codec_context);
    if(pv_conv_context) sws_freeContext(pv_conv_context);
    if(pv_decode_frame) av_frame_free(&pv_decode_frame);

    if(pa_codec_context) avcodec_free_context(&pa_codec_context);
}

av_video::av_video(const std::string &path) {
    int err = 0;

    p_format_context = avformat_alloc_context();

    err = avformat_open_input(&p_format_context, path.c_str(), nullptr, nullptr);
    CHECK(err)
    err = avformat_find_stream_info(p_format_context, nullptr);
    CHECK(err)

    for (auto i = 0; i < p_format_context->nb_streams; i++)
    {
        if (p_format_context->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO)
        {
            pv_stream = p_format_context->streams[i]; //Video
        }
    }

    pv_codec = avcodec_find_decoder(pv_stream->codecpar->codec_id);
    pv_codec_context = avcodec_alloc_context3(pv_codec);
    avcodec_parameters_to_context(pv_codec_context, pv_stream->codecpar);
    avcodec_open2(pv_codec_context, pv_codec, nullptr);

    pv_conv_context = sws_getContext(pv_stream->codecpar->width, pv_stream->codecpar->height, pv_codec_context->pix_fmt,
                                     pv_stream->codecpar->width, pv_stream->codecpar->height, AV_PIX_FMT_BGRA,
                                     SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);

    p_packet = av_packet_alloc();

    height = pv_stream->codecpar->height;
    width = pv_stream->codecpar->width;
    length = static_cast<double>(pv_stream->duration) * av_q2d(pv_stream->time_base) * 1000.0;

    pv_decode_frame = av_frame_alloc();

    success = true;
}

int av_video::video_buffer_size() const {
    return height * pv_stream->codecpar->width * 4;
}

std::unique_ptr<std::byte[]> av_video::next(int* ostream, uint32_t* size, int64_t* pts) {
    int error = av_read_frame(p_format_context, p_packet);
    if (error == AVERROR_EOF) {*ostream = 2; return nullptr;}

    if (p_packet->stream_index == pv_stream->index) {
        auto r = video_handler(ostream, size, pts);
        return r == nullptr ? next(ostream, size, pts) : std::move(r);
    } else {
        av_packet_unref(p_packet);
        return next(ostream, size, pts);
    }
}

bool av_video::seek(int64_t pts) const {
    int64_t t = pts / (1000.0 * av_q2d(pv_stream->time_base));
    av_seek_frame(p_format_context, pv_stream->index, t, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(pv_codec_context);
    return false;
}

std::unique_ptr<std::byte[]> av_video::video_handler(int *ostream, uint32_t *size, int64_t *pts) const {
    avcodec_send_packet(pv_codec_context, p_packet);
    avcodec_receive_frame(pv_codec_context, pv_decode_frame);

    if(pv_decode_frame->data[0] == nullptr)
    {
        av_packet_unref(p_packet);
        av_frame_unref(pv_decode_frame);
        *ostream = 2;
        return nullptr;
    }

    double c = static_cast<double>(pv_decode_frame->pts) * av_q2d(pv_stream->time_base);
    if(c < 0) c = 0;

    std::unique_ptr<std::byte[]> lbuffer = std::make_unique<std::byte[]>(video_buffer_size() + pv_stream->codecpar->width * 4);

    uint8_t *data[AV_NUM_DATA_POINTERS] = {nullptr};
    int lines[AV_NUM_DATA_POINTERS] = {0};
    data[0] = reinterpret_cast<uint8_t*>(lbuffer.get());
    lines[0] = pv_stream->codecpar->width * 4;


    sws_scale(pv_conv_context, pv_decode_frame->data, pv_decode_frame->linesize,
              0, pv_codec_context->height, data, lines);


    av_packet_unref(p_packet);
    av_frame_unref(pv_decode_frame);
    *size = video_buffer_size();
    *pts = static_cast<int64_t>(c * 1000.0);
    *ostream = 0;

    return lbuffer;
}

///
/// @return map<int64_t, PTR> the key is pts, value is frame buffer
std::unordered_map<int64_t, std::unique_ptr<std::byte[]>> av_video::get_all(int n_threads) const {
    std::unordered_map<int64_t, std::unique_ptr<std::byte[]>> result_map;

    if (n_threads <= 1 || length <= 0) {
        n_threads = 1;
    }

    std::string file_path;
    if (p_format_context && p_format_context->url) {
        file_path = p_format_context->url;
    } else {
        return result_map;
    }

    double total_duration_ms = length;
    double chunk_size = total_duration_ms / n_threads;

    auto worker_task = [&](int thread_id, double start_ms, double end_ms) {
        std::unordered_map<int64_t, std::unique_ptr<std::byte[]>> local_map;

        av_video decoder(file_path);
        if (!decoder.success) return local_map;

        if (start_ms > 0) {
            decoder.seek(static_cast<int64_t>(start_ms));
        }

        int ostream = 0;
        uint32_t size = 0;
        int64_t pts = 0;

        while (true) {
            auto buffer = decoder.next(&ostream, &size, &pts);

            if (ostream == 2) break;

            if (buffer) {
                if (pts >= start_ms && (thread_id == n_threads - 1 || pts < end_ms)) {
                    local_map[pts] = std::move(buffer);
                }
                else if (thread_id != n_threads - 1 && pts >= end_ms) {
                    break;
                }

                else if (pts < start_ms) {
                    continue;
                }
            }
        }
        return local_map;
    };

    std::vector<std::future<std::unordered_map<int64_t, std::unique_ptr<std::byte[]>>>> futures;

    for (int i = 0; i < n_threads; ++i) {
        double start = i * chunk_size;
        double end = (i + 1) * chunk_size;

        if (i == n_threads - 1) end = total_duration_ms + 1000.0;

        futures.push_back(std::async(std::launch::async, worker_task, i, start, end));
    }

    for (auto &f : futures) {
        auto local_map = f.get();
        for (auto &pair : local_map) {
            result_map[pair.first] = std::move(pair.second);
        }
    }

    return result_map;
}