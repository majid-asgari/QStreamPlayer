#ifndef VIDEOPROVIDER_H
#define VIDEOPROVIDER_H

#include <QImage>
#include <QMutex>
#include <QQuickImageProvider>
#include <utility>

class VideoProvider : public QQuickImageProvider {
  public:
    VideoProvider() : QQuickImageProvider(QQuickImageProvider::Image) {
        currentFrame = QImage(1, 1, QImage::Format_RGB32);
        currentFrame.fill(qRgb(0, 0, 0));
    }

    void setFrame(QImage frame) {
        QMutexLocker locker(&mutex);
        currentFrame = std::move(frame);
    }

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override {
        QMutexLocker locker(&mutex);

        if (size)
            *size = currentFrame.size();

        return currentFrame;
    }

  private:
    QImage currentFrame;
    QMutex mutex;
};

#endif