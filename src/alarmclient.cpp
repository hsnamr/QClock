#include "alarmclient.h"
#include "alarmipc.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLocalSocket>
#include <QProcess>
#include <QTimer>

AlarmClient &AlarmClient::instance()
{
    static AlarmClient client;
    return client;
}

AlarmClient::AlarmClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QLocalSocket(this))
    , m_reconnectTimer(new QTimer(this))
{
    connect(m_socket, &QLocalSocket::connected, this, &AlarmClient::handleConnected);
    connect(m_socket, &QLocalSocket::disconnected, this, &AlarmClient::handleDisconnected);
    connect(m_socket, &QLocalSocket::readyRead, this, &AlarmClient::handleReadyRead);
    connect(m_socket, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError) {
        if (m_socket->state() == QLocalSocket::UnconnectedState)
            handleDisconnected();
    });

    m_reconnectTimer->setInterval(500);
    connect(m_reconnectTimer, &QTimer::timeout, this, &AlarmClient::connectToDaemon);

    connectToDaemon();
}

QList<Alarm> AlarmClient::alarms() const
{
    return m_alarms;
}

Alarm AlarmClient::findAlarm(const QString &id) const
{
    for (const Alarm &alarm : m_alarms) {
        if (alarm.id() == id)
            return alarm;
    }
    return Alarm();
}

void AlarmClient::addAlarm(const Alarm &alarm)
{
    QJsonObject request;
    request.insert(QStringLiteral("type"), QStringLiteral("add"));
    request.insert(QStringLiteral("alarm"), alarm.toJson());
    sendRequest(request);
}

void AlarmClient::updateAlarm(const Alarm &alarm)
{
    QJsonObject request;
    request.insert(QStringLiteral("type"), QStringLiteral("update"));
    request.insert(QStringLiteral("alarm"), alarm.toJson());
    request.insert(QStringLiteral("id"), alarm.id());
    sendRequest(request);
}

void AlarmClient::removeAlarm(const QString &id)
{
    QJsonObject request;
    request.insert(QStringLiteral("type"), QStringLiteral("remove"));
    request.insert(QStringLiteral("id"), id);
    sendRequest(request);
}

void AlarmClient::setAlarmEnabled(const QString &id, bool enabled)
{
    QJsonObject request;
    request.insert(QStringLiteral("type"), QStringLiteral("setEnabled"));
    request.insert(QStringLiteral("id"), id);
    request.insert(QStringLiteral("enabled"), enabled);
    sendRequest(request);
}

void AlarmClient::connectToDaemon()
{
    if (m_socket->state() != QLocalSocket::UnconnectedState)
        return;

    m_socket->connectToServer(AlarmIpc::serverName());
    if (m_socket->waitForConnected(250))
        return;

    startDaemonIfNeeded();
    if (!m_reconnectTimer->isActive())
        m_reconnectTimer->start();
}

void AlarmClient::startDaemonIfNeeded()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastDaemonStartMs != 0 && now - m_lastDaemonStartMs < 5000)
        return;
    m_lastDaemonStartMs = now;

    QProcess process;
    // When running as an AppImage, launch the daemon through the AppImage
    // itself so it gets its own mount and survives after the GUI exits.
    const QString appImage = qEnvironmentVariable("APPIMAGE");
    process.setProgram(appImage.isEmpty()
                           ? QCoreApplication::applicationFilePath()
                           : appImage);
    process.setArguments(QStringList() << QStringLiteral("--daemon"));
    process.startDetached();
}

void AlarmClient::handleConnected()
{
    m_reconnectTimer->stop();
    m_buffer.clear();

    QJsonObject listRequest;
    listRequest.insert(QStringLiteral("type"), QStringLiteral("list"));
    writeRequest(listRequest);

    for (const QJsonObject &request : m_pending)
        writeRequest(request);
    m_pending.clear();
}

void AlarmClient::handleDisconnected()
{
    m_buffer.clear();
    if (!m_reconnectTimer->isActive())
        m_reconnectTimer->start();
}

void AlarmClient::handleReadyRead()
{
    m_buffer.append(m_socket->readAll());

    int newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(newline).trimmed();
        m_buffer.remove(0, newline + 1);
        if (line.isEmpty())
            continue;

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(line, &error);
        if (error.error != QJsonParseError::NoError || !document.isObject())
            continue;
        processMessage(document.object());
    }
}

void AlarmClient::processMessage(const QJsonObject &message)
{
    const QString type = message.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("alarms")) {
        QList<Alarm> alarms;
        const QJsonArray array = message.value(QStringLiteral("alarms")).toArray();
        for (const QJsonValue &value : array)
            alarms.append(Alarm::fromJson(value.toObject()));
        m_alarms = alarms;
        emit alarmsChanged();
    } else if (type == QStringLiteral("alarmTriggered")) {
        const Alarm alarm = Alarm::fromJson(message.value(QStringLiteral("alarm")).toObject());
        emit alarmTriggered(alarm);
    }
}

void AlarmClient::sendRequest(const QJsonObject &request)
{
    if (m_socket->state() == QLocalSocket::ConnectedState) {
        writeRequest(request);
        return;
    }

    m_pending.append(request);
    if (!m_reconnectTimer->isActive())
        connectToDaemon();
}

void AlarmClient::writeRequest(const QJsonObject &request)
{
    QByteArray data = QJsonDocument(request).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_socket->write(data);
    m_socket->flush();
}
