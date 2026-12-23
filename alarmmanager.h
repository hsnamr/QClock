#ifndef ALARMMANAGER_H
#define ALARMMANAGER_H

#include <QDate>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QList>

class Alarm;

// Holds the list of alarms and checks every second whether one is due.
// Alarms are persisted in QSettings so they survive restarts.
class AlarmManager : public QObject
{
    Q_OBJECT

public:
    static AlarmManager &instance();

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
    explicit AlarmManager(QObject *parent = nullptr);
    ~AlarmManager();

    void checkAlarms();
    void load();
    void save();

    QList<Alarm> m_alarms;
    QTimer m_checkTimer;
    QSet<QString> m_firedToday;
    QDate m_lastDate;
};

#endif // ALARMMANAGER_H
