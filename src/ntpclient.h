#pragma once

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QUdpSocket>
#include <QtQml/qqmlregistration.h>

// SNTP client (RFC 4330) that measures how far the computer clock is from an
// NTP server. ShowClock adds offsetMs() to the computer clock to get the time
// of day, so the time is only ever read in one place.
//
// Polling: a burst of 4 requests 2 s apart when started, then one every 64 s.
// The last 8 good replies are kept and the one with the shortest round trip
// sets the offset (the classic NTP clock filter: least delay = least error).
// If the server stops answering, the last offset is kept and the status goes
// to Lost, so the clock carries on from the computer clock plus that offset.
class NtpClient : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("NtpClient is owned by ShowClock")

    Q_PROPERTY(QString server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged)
    Q_PROPERTY(qint64 offsetMs READ offsetMs NOTIFY offsetChanged)
    Q_PROPERTY(int delayMs READ delayMs NOTIFY offsetChanged)
    Q_PROPERTY(QDateTime lastSync READ lastSync NOTIFY offsetChanged)

public:
    enum Status {
        Off,     // disabled or no server set: offset is 0
        Syncing, // waiting for the first reply
        Synced,  // offset is current
        Lost,    // had a sync, but the server has stopped answering
        Failed,  // never had a reply (bad name, no network, blocked port)
    };
    Q_ENUM(Status)

    explicit NtpClient(QObject *parent = nullptr);

    QString server() const { return m_server; }
    void setServer(const QString &server);

    // Only polls while enabled (ShowClock enables it when NTP is the time source).
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    Status status() const { return m_status; }
    qint64 offsetMs() const { return m_offsetMs; }
    int delayMs() const { return m_delayMs; }
    QDateTime lastSync() const { return m_lastSync; }

    Q_INVOKABLE void resync();

signals:
    void serverChanged();
    void enabledChanged();
    void statusChanged();
    void offsetChanged();

private:
    struct Sample {
        qint64 offsetMs;
        qint64 delayMs;
    };

    void restart();
    void sendRequest();
    void onReadyRead();
    void onTimeout();
    void addSample(const Sample &sample);
    void setStatus(Status status);
    void scheduleNext();

    QString m_server;
    bool m_enabled = false;
    QUdpSocket m_socket;
    QTimer m_pollTimer;    // when to send the next request
    QTimer m_replyTimer;   // how long to wait for an answer
    quint64 m_sentStamp = 0; // our transmit timestamp, echoed back by the server
    qint64 m_sentMs = 0;     // computer clock when the request went out
    int m_burstLeft = 0;
    int m_failures = 0;
    QList<Sample> m_samples;
    Status m_status = Off;
    qint64 m_offsetMs = 0;
    int m_delayMs = 0;
    QDateTime m_lastSync;
};
