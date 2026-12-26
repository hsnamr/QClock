#ifndef ALARMDAEMON_H
#define ALARMDAEMON_H

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QLockFile>
#include <QObject>

#include <memory>

#include "alarmmanager.h"

class Alarm;
class QLocalServer;
class QLocalSocket;

// Headless background process that owns alarm scheduling, persistence,
// sound playback, and desktop notifications.
class AlarmDaemon : public QObject
{
    Q_OBJECT

public:
    explicit AlarmDaemon(QObject *parent = nullptr);

    // Returns false if another daemon is already running or the server
    // could not be started.
    bool start();

private:
    void onNewConnection();
    void onClientReadyRead(QLocalSocket *socket);
    void onClientDisconnected(QLocalSocket *socket);
    void onAlarmsChanged();
    void onAlarmTriggered(const Alarm &alarm);

    void sendAlarms(QLocalSocket *socket);
    void broadcastMessage(const QJsonObject &message);
    void broadcastAlarms();
    void handleRequest(QLocalSocket *socket, const QJsonObject &request);
    void showNotification(const Alarm &alarm);

    std::unique_ptr<AlarmManager> m_manager;
    QLocalServer *m_server;
    std::unique_ptr<QLockFile> m_lockFile;
    QList<QLocalSocket *> m_clients;
    QHash<QLocalSocket *, QByteArray> m_buffers;
};

#endif // ALARMDAEMON_H
