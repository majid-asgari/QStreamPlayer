#include <QDebug>
#include <QGuiApplication>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <cstdio>
#include <cstring>

#include "StreamStatus.h"
#include "VideoDecoder.h"
#include "VideoProvider.h"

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
        [provider](VideoFrame frame) {
            if (frame.width <= 0 || frame.height <= 0 ||
                frame.rgba.size() != static_cast<size_t>(frame.width) * frame.height * 4)
                return;
            QImage image(frame.width, frame.height, QImage::Format_RGBA8888);
            std::memcpy(image.bits(), frame.rgba.data(), static_cast<size_t>(frame.width) * frame.height * 4);
            provider->setFrame(image);
        },
        [&streamStatus](const std::string& message) {
            const QString status = QString::fromStdString(message);
            QMetaObject::invokeMethod(
                &streamStatus, [&streamStatus, status] { streamStatus.setMessage(status); }, Qt::QueuedConnection);
        });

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