#include "ntpclient.h"
#include "sessionlog.h"

#include <QLoggingCategory>
#include <QSettings>
#include <QtEndian>

#include <algorithm>

Q_LOGGING_CATEGORY(lcNtp, "backtimer.ntp", QtInfoMsg)

namespace {

constexpr quint16 NtpPort = 123;
constexpr int PacketSize = 48;
constexpr int BurstCount = 4;           // requests when starting or resyncing
constexpr int BurstIntervalMs = 2000;
constexpr int PollIntervalMs = 64000;
constexpr int ReplyTimeoutMs = 3000;    // includes the DNS lookup the first time
constexpr int FailuresBeforeLost = 4;
constexpr int FilterSize = 8;

const QString SettingsKey = QStringLiteral("ntp/server");
const QString DefaultServer = QStringLiteral("pool.ntp.org");

// Seconds from the NTP epoch (1900) to the Unix epoch (1970).
constexpr quint64 EpochDelta = 2208988800ULL;

// Unix milliseconds -> 64-bit NTP timestamp (32.32 fixed point, seconds since 1900).
quint64 toNtp(qint64 ms)
{
    const quint64 secs = quint64(ms / 1000) + EpochDelta;
    const quint64 frac = (quint64(ms % 1000) << 32) / 1000;
    return (secs << 32) | frac;
}

// 64-bit NTP timestamp -> Unix milliseconds. NTP seconds roll over in 2036;
// a value with the top bit clear is taken to be in the next era (good to 2104).
qint64 fromNtp(quint64 stamp)
{
    quint64 secs = stamp >> 32;
    if (secs < 0x80000000ULL)
        secs += 0x100000000ULL;
    const quint64 frac = stamp & 0xffffffffULL;
    return qint64(secs - EpochDelta) * 1000 + qint64((frac * 1000) >> 32);
}

quint64 readStamp(const char *packet, int offset)
{
    return qFromBigEndian<quint64>(packet + offset);
}

} // namespace

NtpClient::NtpClient(QObject *parent)
    : QObject(parent)
{
    m_pollTimer.setSingleShot(true);
    m_replyTimer.setSingleShot(true);
    connect(&m_pollTimer, &QTimer::timeout, this, &NtpClient::sendRequest);
    connect(&m_replyTimer, &QTimer::timeout, this, &NtpClient::onTimeout);
    connect(&m_socket, &QUdpSocket::readyRead, this, &NtpClient::onReadyRead);
    connect(&m_socket, &QUdpSocket::connected, this, &NtpClient::sendRequest);
    connect(&m_socket, &QUdpSocket::errorOccurred, this, [this] {
        qCWarning(lcNtp) << "NTP" << m_server << m_socket.errorString();
    });

    m_server = QSettings().value(SettingsKey, DefaultServer).toString().trimmed();
    restart();
}

void NtpClient::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    emit enabledChanged();
    restart();
}

void NtpClient::setServer(const QString &server)
{
    const QString s = server.trimmed();
    if (s == m_server)
        return;
    qCInfo(lcAction).noquote() << "NTP server:" << (m_server.isEmpty() ? QStringLiteral("none") : m_server)
                               << "->" << (s.isEmpty() ? QStringLiteral("none") : s);
    m_server = s;
    QSettings().setValue(SettingsKey, m_server);
    emit serverChanged();
    restart();
}

// New server, or switched on or off: forget everything measured so far.
void NtpClient::restart()
{
    m_pollTimer.stop();
    m_replyTimer.stop();
    m_socket.abort();
    m_samples.clear();
    m_failures = 0;
    m_lastSync = QDateTime();
    if (m_offsetMs != 0 || m_delayMs != 0) {
        m_offsetMs = 0;
        m_delayMs = 0;
        emit offsetChanged();
    }
    if (!m_enabled || m_server.isEmpty()) {
        setStatus(Off);
        return;
    }
    setStatus(Syncing);
    resync();
}

void NtpClient::resync()
{
    if (!m_enabled || m_server.isEmpty())
        return;
    m_burstLeft = BurstCount - 1;
    m_pollTimer.stop();
    sendRequest();
}

void NtpClient::sendRequest()
{
    if (!m_enabled || m_server.isEmpty())
        return;
    if (!m_replyTimer.isActive())
        m_replyTimer.start(ReplyTimeoutMs);

    if (m_socket.state() == QAbstractSocket::UnconnectedState) {
        // Looks the name up (so pool servers can rotate); connected() calls us back.
        m_socket.connectToHost(m_server, NtpPort);
        return;
    }
    if (m_socket.state() != QAbstractSocket::ConnectedState)
        return; // lookup still in progress

    char packet[PacketSize] = {};
    packet[0] = 0x23; // LI 0, version 4, mode 3 (client)
    m_sentMs = QDateTime::currentMSecsSinceEpoch();
    m_sentStamp = toNtp(m_sentMs);
    qToBigEndian<quint64>(m_sentStamp, packet + 40); // transmit timestamp
    m_socket.write(packet, PacketSize);
}

void NtpClient::onReadyRead()
{
    while (m_socket.hasPendingDatagrams()) {
        char packet[PacketSize];
        const qint64 size = m_socket.readDatagram(packet, PacketSize);
        const qint64 receivedMs = QDateTime::currentMSecsSinceEpoch();

        if (size < PacketSize)
            continue;
        const int leap = (quint8(packet[0]) >> 6) & 3;
        const int mode = quint8(packet[0]) & 7;
        const int stratum = quint8(packet[1]);
        if (mode != 4 || leap == 3 || stratum < 1 || stratum > 15)
            continue; // not a server reply, unsynchronised server, or kiss-o'-death
        if (readStamp(packet, 24) != m_sentStamp || m_sentStamp == 0)
            continue; // not the answer to our latest request (late or forged)
        const quint64 transmit = readStamp(packet, 40);
        if (transmit == 0)
            continue;

        m_sentStamp = 0; // accept only one reply per request
        m_replyTimer.stop();

        // T1 sent, T2 server received, T3 server sent, T4 received.
        const qint64 t1 = m_sentMs;
        const qint64 t2 = fromNtp(readStamp(packet, 32));
        const qint64 t3 = fromNtp(transmit);
        const qint64 t4 = receivedMs;
        const Sample sample{((t2 - t1) + (t3 - t4)) / 2, qMax<qint64>(0, (t4 - t1) - (t3 - t2))};
        addSample(sample);
        scheduleNext();
    }
}

void NtpClient::onTimeout()
{
    m_sentStamp = 0;
    ++m_failures;
    qCInfo(lcNtp) << "NTP" << m_server << "no reply" << m_failures;
    if (m_failures >= FailuresBeforeLost) {
        setStatus(m_lastSync.isValid() ? Lost : Failed);
        if (m_failures % FailuresBeforeLost == 0)
            m_socket.abort(); // look the name up again next time
    }
    scheduleNext();
}

void NtpClient::addSample(const Sample &sample)
{
    // If the newest reply disagrees with the best one by more than their round
    // trips can explain, the computer clock has been stepped: start afresh.
    if (!m_samples.isEmpty()) {
        const Sample &best = *std::min_element(m_samples.cbegin(), m_samples.cend(),
            [](const Sample &a, const Sample &b) { return a.delayMs < b.delayMs; });
        const qint64 tolerance = (best.delayMs + sample.delayMs) / 2 + 50;
        if (qAbs(sample.offsetMs - best.offsetMs) > tolerance) {
            qCInfo(lcNtp) << "NTP computer clock stepped; clearing samples";
            m_samples.clear();
        }
    }
    m_samples.append(sample);
    while (m_samples.size() > FilterSize)
        m_samples.removeFirst();

    const Sample &best = *std::min_element(m_samples.cbegin(), m_samples.cend(),
        [](const Sample &a, const Sample &b) { return a.delayMs < b.delayMs; });
    m_offsetMs = best.offsetMs;
    m_delayMs = int(best.delayMs);
    m_lastSync = QDateTime::currentDateTime();
    m_failures = 0;
    qCInfo(lcNtp) << "NTP" << m_server << "offset" << m_offsetMs << "ms, delay"
                  << m_delayMs << "ms (sample" << sample.offsetMs << "/" << sample.delayMs << ")";
    setStatus(Synced);
    emit offsetChanged();
}

void NtpClient::scheduleNext()
{
    if (m_burstLeft > 0) {
        --m_burstLeft;
        m_pollTimer.start(BurstIntervalMs);
    } else {
        m_pollTimer.start(PollIntervalMs);
    }
}

void NtpClient::setStatus(Status status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}
