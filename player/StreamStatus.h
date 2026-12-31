#ifndef STREAMSTATUS_H
#define STREAMSTATUS_H

#include <QObject>
#include <QString>

class StreamStatus : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)

  public:
    QString message() const { return currentMessage; }

    void setMessage(const QString& message) {
        if (currentMessage == message)
            return;

        currentMessage = message;
        emit messageChanged();
    }

  signals:
    void messageChanged();

  private:
    QString currentMessage;
};

#endif
