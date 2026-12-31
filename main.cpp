#include <QDebug>
#include <QGuiApplication>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <cstdio>
#include <functional>
#include <memory>
#include <utility>

#include "player/StreamStatus.h"
#include "decoder/VideoDecoder.h"
#include "player/QImageVideoFrame.h"
#include "player/VideoProvider.h"

namespace {
    StreamStatus* applicationStatus = nullptr;

    void applicationMessageHandler(QtMsgType type, const QMessageLogContext&, const QString& message) {
        if (type == QtDebugMsg)
            return;

        std::fprintf(stderr, "%s\n", message.toLocal8Bit().constData());
        if (!applicationStatus)
            return;

        QString status = message;
        if (type == QtWarningMsg)
            status.prepend("Warning: ");
        else if (type == QtCriticalMsg)
            status.prepend("Error: ");
        else if (type == QtFatalMsg)
            status.prepend("Fatal error: ");

        QMetaObject::invokeMethod(
            applicationStatus, [status] { applicationStatus->setMessage(status); }, Qt::QueuedConnection);
    }

    std::unique_ptr<VideoFrame> createVideoFrame(int width, int height) {
        return std::make_unique<QImageVideoFrame>(width, height);
    }

    void destroyVideoFrame(void* info) {
        delete static_cast<VideoFrame*>(info);
    }

    void setVideoFrame(VideoProvider* provider, std::unique_ptr<VideoFrame> frame) {
        auto* owner = frame.release();
        QImage image(owner->rgbaData(), owner->width(), owner->height(), owner->rgbaBytesPerLine(),
                     QImage::Format_RGBA8888, destroyVideoFrame, owner);
        if (image.isNull()) {
            qWarning() << "Failed to wrap converted video frame";
            return;
        }
        provider->setFrame(std::move(image));
    }

    void updateStreamStatus(StreamStatus* statusObject, const std::string& message) {
        const QString status = QString::fromStdString(message);
        QMetaObject::invokeMethod(
            statusObject, [statusObject, status] { statusObject->setMessage(status); }, Qt::QueuedConnection);
    }
}  // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);

    StreamStatus streamStatus;
    applicationStatus = &streamStatus;
    qInstallMessageHandler(applicationMessageHandler);
    QQmlApplicationEngine engine;

    auto* provider = new VideoProvider();

    engine.addImageProvider("video", provider);
    engine.rootContext()->setContextProperty("streamStatus", &streamStatus);
    // 127.0.0.1
    // 192.168.1.101
    VideoDecoder decoder(
        "rtsp://127.0.0.1:8554/stream",
        createVideoFrame,
        std::bind_front(setVideoFrame, provider),
        std::bind_front(updateStreamStatus, &streamStatus));

    decoder.start();

    engine.loadFromModule("QtFFmpegPlayer", "Main");
    // engine.load(QUrl("qrc:/qt/qml/QtFFmpegPlayer/Main.qml"));

    if (engine.rootObjects().isEmpty()) {
        streamStatus.setMessage("Failed to load the application interface");
        decoder.stop();
        decoder.wait();
        return -1;
    }

    int result = app.exec();

    decoder.stop();
    decoder.wait();

    return result;
}