#ifndef VIDEOFRAME_H
#define VIDEOFRAME_H

#include <cstdint>

class VideoFrame {
  public:
    virtual ~VideoFrame() = default;

    virtual int width() const = 0;
    virtual int height() const = 0;
    virtual std::uint8_t* rgbaData() = 0;
    virtual int rgbaBytesPerLine() const = 0;
};

#endif
