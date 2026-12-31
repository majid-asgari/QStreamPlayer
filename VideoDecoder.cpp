
#include "VideoDecoder.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

VideoDecoder::VideoDecoder(const QString &url, VideoProvider *p)
    : streamUrl(url), provider(p) {}

VideoDecoder::~VideoDecoder() {
  stop();
  wait();
}

void VideoDecoder::stop() { running = false; }

void VideoDecoder::run() {
  AVFormatContext *formatContext = nullptr;
  AVCodecContext *codecContext = nullptr;
  AVPacket *packet = nullptr;
  AVFrame *frame = nullptr;
  SwsContext *swsContext = nullptr;

  auto cleanup = [&]() {
    if (swsContext)
      sws_freeContext(swsContext);

    if (codecContext)
      avcodec_free_context(&codecContext);

    if (formatContext)
      avformat_close_input(&formatContext);

    if (packet)
      av_packet_free(&packet);

    if (frame)
      av_frame_free(&frame);
  };

  // Open stream
  if (avformat_open_input(&formatContext, streamUrl.toUtf8().constData(),
                          nullptr, nullptr) < 0) {
    cleanup();
    return;
  }

  // Find stream information
  if (avformat_find_stream_info(formatContext, nullptr) < 0) {
    cleanup();
    return;
  }

  // Find video stream
  int videoStream = av_find_best_stream(formatContext, AVMEDIA_TYPE_VIDEO, -1,
                                        -1, nullptr, 0);

  if (videoStream < 0) {
    cleanup();
    return;
  }

  // Find decoder
  const AVCodecParameters *codecParams =
      formatContext->streams[videoStream]->codecpar;

  const AVCodec *codec = avcodec_find_decoder(codecParams->codec_id);

  if (!codec) {
    cleanup();
    return;
  }

  // Create codec context
  codecContext = avcodec_alloc_context3(codec);

  if (!codecContext) {
    cleanup();
    return;
  }

  if (avcodec_parameters_to_context(codecContext, codecParams) < 0) {
    cleanup();
    return;
  }

  if (avcodec_open2(codecContext, codec, nullptr) < 0) {
    cleanup();
    return;
  }

  packet = av_packet_alloc();
  frame = av_frame_alloc();

  if (!packet || !frame) {
    cleanup();
    return;
  }

  // Read and decode frames
  while (running && av_read_frame(formatContext, packet) >= 0) {
    if (packet->stream_index == videoStream) {
      if (avcodec_send_packet(codecContext, packet) >= 0) {
        while (running && avcodec_receive_frame(codecContext, frame) >= 0) {
          int width = frame->width;
          int height = frame->height;

          swsContext = sws_getCachedContext(
              swsContext, width, height, (AVPixelFormat)frame->format, width,
              height, AV_PIX_FMT_RGBA, SWS_BILINEAR, nullptr, nullptr, nullptr);

          if (!swsContext)
            break;

          QImage image(width, height, QImage::Format_RGBA8888);

          uint8_t *destData[4] = {image.bits(), nullptr, nullptr, nullptr};

          int destLinesize[4] = {(int)image.bytesPerLine(), 0, 0, 0};

          sws_scale(swsContext, frame->data, frame->linesize, 0, height,
                    destData, destLinesize);

          provider->setFrame(image);

          av_frame_unref(frame);
        }
      }
    }

    av_packet_unref(packet);
  }

  cleanup();
}
