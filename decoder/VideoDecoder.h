#ifndef VIDEODECODER_H
#define VIDEODECODER_H

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "VideoFrame.h"

class VideoDecoder {
  public:
    using FrameFactory = std::function<std::unique_ptr<VideoFrame>(int, int)>;
    using FrameCallback = std::function<void(std::unique_ptr<VideoFrame>)>;
    using StatusCallback = std::function<void(const std::string&)>;

    VideoDecoder() = delete;
    VideoDecoder(std::string url, FrameFactory frameFactory, FrameCallback callback, StatusCallback statusCallback);
    ~VideoDecoder();

    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;

    void start();
    void shutdown();
    
    private:
    void run();
    void wait();
    void stop();

    std::string streamUrl;
    FrameFactory frameFactory;
    FrameCallback frameCallback;
    StatusCallback statusCallback;
    std::atomic<bool> running{false};
    std::condition_variable retryCondition;
    std::mutex retryMutex;
    std::thread decoderThread;
};

#endif