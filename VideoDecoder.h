#ifndef VIDEODECODER_H
#define VIDEODECODER_H

#include <QString>
#include <QThread>

#include "VideoProvider.h"

class VideoDecoder : public QThread {
  Q_OBJECT

public:
  VideoDecoder(const QString &url, VideoProvider *provider);

  ~VideoDecoder();

  void stop();

protected:
  void run() override;

private:
  QString streamUrl;
  VideoProvider *provider;
  bool running = true;
};

#endif