
#include "VideoDecoder.h"

#include <chrono>
#include <coroutine>
#include <exception>
#include <optional>
#include <utility>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/error.h>
#include <libswscale/swscale.h>
}

namespace {

    void reportStatus(const VideoDecoder::StatusCallback& statusCallback, const std::atomic<bool>& running,
                      const std::string& message) {
        if (statusCallback && running.load())
            statusCallback(message);
    }

    std::string ffmpegError(int error) {
        char errorBuffer[AV_ERROR_MAX_STRING_SIZE] = {};
        if (av_strerror(error, errorBuffer, sizeof(errorBuffer)) == 0)
            return errorBuffer;
        return "FFmpeg error " + std::to_string(error);
    }

    template <typename T>
    class Generator {
      public:
        struct promise_type;
        using Handle = std::coroutine_handle<promise_type>;

        struct promise_type {
            std::optional<T> current;
            std::exception_ptr exception;

            Generator get_return_object() { return Generator(Handle::from_promise(*this)); }
            std::suspend_always initial_suspend() noexcept { return {}; }
            std::suspend_always final_suspend() noexcept { return {}; }
            std::suspend_always yield_value(T value) {
                current.emplace(std::move(value));
                return {};
            }
            void return_void() noexcept {}
            void unhandled_exception() noexcept { exception = std::current_exception(); }
        };

        explicit Generator(Handle handle) : handle(handle) {}
        Generator(const Generator&) = delete;
        Generator& operator=(const Generator&) = delete;
        Generator(Generator&& other) noexcept : handle(std::exchange(other.handle, {})) {}

        ~Generator() {
            if (handle)
                handle.destroy();
        }

        T* next() {
            if (!handle || handle.done())
                return nullptr;

            handle.resume();
            if (handle.done()) {
                if (handle.promise().exception)
                    std::rethrow_exception(handle.promise().exception);
                return nullptr;
            }

            return &*handle.promise().current;
        }

      private:
        Handle handle;
    };

    struct DecoderResources {
        AVFormatContext* formatContext = nullptr;
        AVCodecContext* codecContext = nullptr;
        AVPacket* packet = nullptr;
        AVFrame* frame = nullptr;
        SwsContext* swsContext = nullptr;
        bool networkInitialized = false;

        ~DecoderResources() {
            if (packet)
                av_packet_free(&packet);
            if (frame)
                av_frame_free(&frame);
            if (swsContext)
                sws_freeContext(swsContext);
            if (codecContext)
                avcodec_free_context(&codecContext);
            if (formatContext)
                avformat_close_input(&formatContext);
            if (networkInitialized)
                avformat_network_deinit();
        }
    };

    Generator<VideoFrame> decodeFrames(const std::string& streamUrl, std::atomic<bool>& running,
                                       const VideoDecoder::StatusCallback& statusCallback) {
        DecoderResources resources;

        const int networkError = avformat_network_init();
        if (networkError < 0) {
            reportStatus(statusCallback, running, "Network initialization failed: " + ffmpegError(networkError));
            co_return;
        }
        resources.networkInitialized = true;

        resources.formatContext = avformat_alloc_context();
        if (!resources.formatContext) {
            reportStatus(statusCallback, running, "Failed to allocate FFmpeg format context");
            co_return;
        }

        resources.formatContext->interrupt_callback.callback = [](void* opaque) -> int {
            return static_cast<const std::atomic<bool>*>(opaque)->load() ? 0 : 1;
        };
        resources.formatContext->interrupt_callback.opaque = &running;

        const int openError = avformat_open_input(&resources.formatContext, streamUrl.c_str(), nullptr, nullptr);
        if (openError < 0) {
            reportStatus(statusCallback, running, "Stream unavailable: " + ffmpegError(openError) + " (retrying...)");
            co_return;
        }

        const int streamInfoError = avformat_find_stream_info(resources.formatContext, nullptr);
        if (streamInfoError < 0) {
            reportStatus(statusCallback, running,
                         "Failed to read stream information: " + ffmpegError(streamInfoError) + " (retrying...)");
            co_return;
        }

        const int videoStream = av_find_best_stream(resources.formatContext, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        if (videoStream < 0) {
            reportStatus(statusCallback, running,
                         "No video stream found: " + ffmpegError(videoStream) + " (retrying...)");
            co_return;
        }

        const AVCodecParameters* codecParams = resources.formatContext->streams[videoStream]->codecpar;
        const AVCodec* codec = avcodec_find_decoder(codecParams->codec_id);
        if (!codec) {
            reportStatus(statusCallback, running, "Unsupported or unavailable video codec (retrying...)");
            co_return;
        }

        resources.codecContext = avcodec_alloc_context3(codec);
        if (!resources.codecContext) {
            reportStatus(statusCallback, running, "Failed to allocate video decoder context (retrying...)");
            co_return;
        }

        const int parametersError = avcodec_parameters_to_context(resources.codecContext, codecParams);
        if (parametersError < 0) {
            reportStatus(statusCallback, running,
                         "Failed to configure video decoder: " + ffmpegError(parametersError) + " (retrying...)");
            co_return;
        }

        const int decoderOpenError = avcodec_open2(resources.codecContext, codec, nullptr);
        if (decoderOpenError < 0) {
            reportStatus(statusCallback, running,
                         "Failed to open video decoder: " + ffmpegError(decoderOpenError) + " (retrying...)");
            co_return;
        }

        resources.packet = av_packet_alloc();
        resources.frame = av_frame_alloc();
        if (!resources.packet || !resources.frame) {
            reportStatus(statusCallback, running, "Failed to allocate FFmpeg packet/frame buffers");
            co_return;
        }

        bool hasReportedFrame = false;
        while (running) {
            const int readError = av_read_frame(resources.formatContext, resources.packet);
            if (readError < 0) {
                if (readError != AVERROR_EOF) {
                    reportStatus(statusCallback, running,
                                 "Stream read error: " + ffmpegError(readError) + " (retrying...)");
                } else {
                    reportStatus(statusCallback, running, "Stream ended (retrying...)");
                }
                break;
            }

            if (resources.packet->stream_index == videoStream) {
                const int sendError = avcodec_send_packet(resources.codecContext, resources.packet);
                if (sendError < 0) {
                    if (sendError != AVERROR(EAGAIN) && sendError != AVERROR_EOF)
                        reportStatus(statusCallback, running,
                                     "Video packet decode error: " + ffmpegError(sendError) + " (retrying...)");
                } else {
                    while (running) {
                        const int receiveError = avcodec_receive_frame(resources.codecContext, resources.frame);
                        if (receiveError < 0) {
                            if (receiveError != AVERROR(EAGAIN) && receiveError != AVERROR_EOF) {
                                reportStatus(statusCallback, running,
                                             "Video decode error: " + ffmpegError(receiveError) + " (retrying...)");
                            }
                            break;
                        }

                        const int width = resources.frame->width;
                        const int height = resources.frame->height;

                        if (width <= 0 || height <= 0) {
                            av_frame_unref(resources.frame);
                            reportStatus(statusCallback, running, "Video decoder returned invalid frame dimensions");
                            break;
                        }

                        resources.swsContext = sws_getCachedContext(
                            resources.swsContext, width, height, static_cast<AVPixelFormat>(resources.frame->format),
                            width, height, AV_PIX_FMT_RGBA, SWS_BILINEAR, nullptr, nullptr, nullptr);
                        if (!resources.swsContext) {
                            av_frame_unref(resources.frame);
                            reportStatus(statusCallback, running, "Failed to initialize video pixel conversion");
                            break;
                        }

                        VideoFrame output;
                        output.width = width;
                        output.height = height;
                        output.rgba.resize(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);

                        uint8_t* destData[4] = {output.rgba.data(), nullptr, nullptr, nullptr};
                        int destLinesize[4] = {width * 4, 0, 0, 0};

                        const int scaledHeight =
                            sws_scale(resources.swsContext, resources.frame->data, resources.frame->linesize, 0, height,
                                      destData, destLinesize);
                        if (scaledHeight <= 0) {
                            av_frame_unref(resources.frame);
                            reportStatus(statusCallback, running, "Failed to convert decoded video frame");
                            break;
                        }

                        av_frame_unref(resources.frame);
                        if (!hasReportedFrame) {
                            reportStatus(statusCallback, running, "");
                            hasReportedFrame = true;
                        }
                        co_yield std::move(output);
                    }
                }
            }

            av_packet_unref(resources.packet);
        }
    }

}  // namespace

VideoDecoder::VideoDecoder(std::string url, FrameCallback callback, StatusCallback statusCallback)
    : streamUrl(std::move(url)), frameCallback(std::move(callback)), statusCallback(std::move(statusCallback)) {}

VideoDecoder::~VideoDecoder() {
    stop();
    wait();
}

void VideoDecoder::stop() {
    running = false;
    retryCondition.notify_all();
}

void VideoDecoder::start() {
    if (decoderThread.joinable()) {
        if (running)
            return;
        decoderThread.join();
    }

    running = true;
    decoderThread = std::thread(&VideoDecoder::run, this);
}

void VideoDecoder::wait() {
    if (decoderThread.joinable())
        decoderThread.join();
}

void VideoDecoder::run() {
    while (running) {
        auto frames = decodeFrames(streamUrl, running, statusCallback);
        while (running) {
            VideoFrame* frame = frames.next();
            if (!frame)
                break;

            if (frameCallback)
                frameCallback(std::move(*frame));
        }

        if (running) {
            std::unique_lock lock(retryMutex);
            retryCondition.wait_for(lock, std::chrono::seconds(1), [this] { return !running.load(); });
        }
    }
}
