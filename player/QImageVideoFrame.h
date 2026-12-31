#ifndef QIMAGEVIDEOFRAME_H
#define QIMAGEVIDEOFRAME_H

#include <QImage>

#include <cstdint>
#include <limits>

#include "decoder/VideoFrame.h"

class QImageVideoFrame final : public VideoFrame {
  public:
    QImageVideoFrame(int width, int height)
        : frameWidth(width), frameHeight(height), image(width, height, QImage::Format_RGBA8888) {}

    int width() const override { return frameWidth; }
    int height() const override { return frameHeight; }
    std::uint8_t* rgbaData() override {
        return image.isNull() || image.bytesPerLine() > std::numeric_limits<int>::max()
                   ? nullptr
                   : image.bits();
    }
    int rgbaBytesPerLine() const override {
        if (image.isNull() || image.bytesPerLine() > std::numeric_limits<int>::max())
            return 0;
        return static_cast<int>(image.bytesPerLine());
    }

  private:
    int frameWidth;
    int frameHeight;
    QImage image;
};

#endif
