#ifndef VIDEODECODER_H
#define VIDEODECODER_H

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct VideoFrame {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;
};

class VideoDecoder {
  public:
    using FrameCallback = std::function<void(VideoFrame)>;
    using StatusCallback = std::function<void(const std::string&)>;

    VideoDecoder(std::string url, FrameCallback callback, StatusCallback statusCallback);
    ~VideoDecoder();

    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;

    void start();
    void stop();
    void wait();

  private:
    void run();

    std::string streamUrl;
    FrameCallback frameCallback;
    StatusCallback statusCallback;
    std::atomic<bool> running{false};
    std::condition_variable retryCondition;
    std::mutex retryMutex;
    std::thread decoderThread;
};

#endif