#ifndef ALARMCLIENT_H
#define ALARMCLIENT_H

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QObject>

#include "alarm.h"

class QLocalSocket;
class QTimer;

// GUI-side client for the background alarm daemon. It keeps a cached copy of
// the alarm list and sends edits to the daemon over a local socket.
class AlarmClient : public QObject
{
    Q_OBJECT

public:
    static AlarmClient &instance();

    QList<Alarm> alarms() const;
    Alarm findAlarm(const QString &id) const;

    void addAlarm(const Alarm &alarm);
    void updateAlarm(const Alarm &alarm);
    void removeAlarm(const QString &id);
    void setAlarmEnabled(const QString &id, bool enabled);

signals:
    void alarmTriggered(const Alarm &alarm);
    void alarmsChanged();

private:
    explicit AlarmClient(QObject *parent = nullptr);

    void connectToDaemon();
    void handleConnected();
    void handleDisconnected();
    void handleReadyRead();
    void processMessage(const QJsonObject &message);
    void sendRequest(const QJsonObject &request);
    void writeRequest(const QJsonObject &request);
    void startDaemonIfNeeded();

    QLocalSocket *m_socket;
    QTimer *m_reconnectTimer;
    QByteArray m_buffer;
    QList<QJsonObject> m_pending;
    QList<Alarm> m_alarms;
    qint64 m_lastDaemonStartMs = 0;
};

#endif // ALARMCLIENT_H
