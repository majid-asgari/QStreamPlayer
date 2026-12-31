#include <QGuiApplication>
#include <QMetaObject>
#include <QQmlContext>
#include <QQmlApplicationEngine>

#include <cstring>

#include "VideoDecoder.h"
#include "VideoProvider.h"
#include "StreamStatus.h"

int main(int argc, char *argv[]) {
  QGuiApplication app(argc, argv);

  StreamStatus streamStatus;
  QQmlApplicationEngine engine;

  auto *provider = new VideoProvider();

  engine.addImageProvider("video", provider);
  engine.rootContext()->setContextProperty("streamStatus", &streamStatus);
  // 127.0.0.1
  // 192.168.1.101
  VideoDecoder decoder(
      "rtsp://127.0.0.1:8554/stream",
      [provider](VideoFrame frame) {
        QImage image(frame.width, frame.height, QImage::Format_RGBA8888);
        std::memcpy(image.bits(), frame.rgba.data(),
                    static_cast<size_t>(frame.width) * frame.height * 4);
        provider->setFrame(image);
      },
      [&streamStatus](const std::string &message) {
        const QString status = QString::fromStdString(message);
        QMetaObject::invokeMethod(
            &streamStatus,
            [&streamStatus, status] { streamStatus.setMessage(status); },
            Qt::QueuedConnection);
      });

  decoder.start();

  engine.loadFromModule("QtFFmpegPlayer", "Main");
  // engine.load(QUrl("qrc:/qt/qml/QtFFmpegPlayer/Main.qml"));

  if (engine.rootObjects().isEmpty()) {
    decoder.stop();
    decoder.wait();
    return -1;
  }

  int result = app.exec();

  decoder.stop();
  decoder.wait();

  return result;
}