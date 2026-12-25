#include "alarmdaemon.h"
#include "alarm.h"
#include "alarmipc.h"
#include "soundplayer.h"

#include <QDebug>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

AlarmDaemon::AlarmDaemon(QObject *parent)
    : QObject(parent)
    , m_server(new QLocalServer(this))
{
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection,
            this, &AlarmDaemon::onNewConnection);
}

bool AlarmDaemon::start()
{
    if (m_lockFile)
        return false;

    // Serialize startup so two daemons launched at the same time cannot
    // unlink each other's socket and both keep running.
    QString lockDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (lockDir.isEmpty())
        lockDir = QDir::tempPath();
    const QString lockPath = QDir(lockDir).filePath(AlarmIpc::lockFileName());
    auto lockFile = std::make_unique<QLockFile>(lockPath);
    if (!lockFile->tryLock(0))
        return false;

    const QString serverName = AlarmIpc::serverName();

    // Avoid starting a second scheduler if one is already listening.
    QLocalSocket probe;
    probe.connectToServer(serverName);
    if (probe.waitForConnected(200))
        return false;

    QLocalServer::removeServer(serverName);
    if (!m_server->listen(serverName)) {
        qWarning("QClock alarm daemon: failed to listen on %s: %s",
                 qPrintable(serverName), qPrintable(m_server->errorString()));
        return false;
    }

    m_lockFile = std::move(lockFile);

    // Only load/save alarm settings once this process owns the daemon lock.
    m_manager = std::make_unique<AlarmManager>(this);
    connect(m_manager.get(), &AlarmManager::alarmsChanged,
            this, &AlarmDaemon::onAlarmsChanged);
    connect(m_manager.get(), &AlarmManager::alarmTriggered,
            this, &AlarmDaemon::onAlarmTriggered);
    return true;
}

void AlarmDaemon::onNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        m_clients.append(socket);
        m_buffers.insert(socket, QByteArray());

        connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
            onClientReadyRead(socket);
        });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket]() {
            onClientDisconnected(socket);
        });

        sendAlarms(socket);
    }
}

void AlarmDaemon::onClientReadyRead(QLocalSocket *socket)
{
    QByteArray &buffer = m_buffers[socket];
    buffer.append(socket->readAll());

    int newline;
    while ((newline = buffer.indexOf('\n')) >= 0) {
        const QByteArray line = buffer.left(newline).trimmed();
        buffer.remove(0, newline + 1);
        if (line.isEmpty())
            continue;

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(line, &error);
        if (error.error != QJsonParseError::NoError || !document.isObject())
            continue;
        handleRequest(socket, document.object());
    }
}

void AlarmDaemon::onClientDisconnected(QLocalSocket *socket)
{
    m_buffers.remove(socket);
    m_clients.removeAll(socket);
    socket->deleteLater();
}

void AlarmDaemon::onAlarmsChanged()
{
    broadcastAlarms();
}

void AlarmDaemon::onAlarmTriggered(const Alarm &alarm)
{
    QSettings settings;
    if (alarm.isPlaySound() && settings.value(QStringLiteral("PlaySound"), true).toBool())
        SoundPlayer::playTimerFinished();

    showNotification(alarm);

    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("alarmTriggered"));
    message.insert(QStringLiteral("alarm"), alarm.toJson());
    broadcastMessage(message);
}

void AlarmDaemon::sendAlarms(QLocalSocket *socket)
{
    QJsonArray array;
    const QList<Alarm> alarms = m_manager->alarms();
    for (const Alarm &alarm : alarms)
        array.append(alarm.toJson());

    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("alarms"));
    message.insert(QStringLiteral("alarms"), array);

    QByteArray data = QJsonDocument(message).toJson(QJsonDocument::Compact);
    data.append('\n');
    if (socket->state() == QLocalSocket::ConnectedState) {
        socket->write(data);
        socket->flush();
    }
}

void AlarmDaemon::broadcastMessage(const QJsonObject &message)
{
    QByteArray data = QJsonDocument(message).toJson(QJsonDocument::Compact);
    data.append('\n');
    for (QLocalSocket *socket : m_clients) {
        if (socket->state() == QLocalSocket::ConnectedState) {
            socket->write(data);
            socket->flush();
        }
    }
}

void AlarmDaemon::broadcastAlarms()
{
    QJsonArray array;
    const QList<Alarm> alarms = m_manager->alarms();
    for (const Alarm &alarm : alarms)
        array.append(alarm.toJson());

    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("alarms"));
    message.insert(QStringLiteral("alarms"), array);
    broadcastMessage(message);
}

void AlarmDaemon::handleRequest(QLocalSocket *socket, const QJsonObject &request)
{
    const QString type = request.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("list")) {
        sendAlarms(socket);
    } else if (type == QStringLiteral("add")) {
        Alarm alarm = Alarm::fromJson(request.value(QStringLiteral("alarm")).toObject());
        m_manager->addAlarm(alarm);
    } else if (type == QStringLiteral("update")) {
        Alarm alarm = Alarm::fromJson(request.value(QStringLiteral("alarm")).toObject());
        const QString id = request.value(QStringLiteral("id")).toString();
        if (!id.isEmpty())
            alarm.setId(id);
        m_manager->updateAlarm(alarm);
    } else if (type == QStringLiteral("remove")) {
        m_manager->removeAlarm(request.value(QStringLiteral("id")).toString());
    } else if (type == QStringLiteral("setEnabled")) {
        m_manager->setAlarmEnabled(request.value(QStringLiteral("id")).toString(),
                                   request.value(QStringLiteral("enabled")).toBool());
    }
}

void AlarmDaemon::showNotification(const Alarm &alarm)
{
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("notify-send"));
    if (executable.isEmpty())
        return;

    const QString body = alarm.label().isEmpty() ? tr("Time's up!") : alarm.label();
    QProcess process;
    process.setProgram(executable);
    process.setArguments(QStringList() << QStringLiteral("-a") << QStringLiteral("QClock")
                                       << QStringLiteral("-i") << QStringLiteral("qclock")
                                       << QStringLiteral("-t") << QStringLiteral("5000")
                                       << tr("Alarm") << body);
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    process.startDetached();
}
