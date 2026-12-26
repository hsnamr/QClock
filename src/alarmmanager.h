#ifndef ALARMMANAGER_H
#define ALARMMANAGER_H

#include <QDate>
#include <QDateTime>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QList>

class Alarm;

// Holds the list of alarms and checks periodically whether one is due.
// Alarms are persisted in QSettings so they survive restarts. This class
// lives in the background alarm daemon; the GUI talks to it over IPC.
class AlarmManager : public QObject
{
    Q_OBJECT

public:
    explicit AlarmManager(QObject *parent = nullptr);
    ~AlarmManager();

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
    void checkAlarms();
    void triggerAlarmsForMinute(const QDateTime &minute);
    void load();
    void save();

    QList<Alarm> m_alarms;
    QTimer m_checkTimer;
    QSet<QString> m_firedToday;
    QDate m_lastDate;
    QDateTime m_lastMinute;
};

#endif // ALARMMANAGER_H
