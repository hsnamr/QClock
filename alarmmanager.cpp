#include "alarmmanager.h"
#include "alarm.h"

#include <QDateTime>
#include <QSettings>
#include <QVariant>

AlarmManager::AlarmManager(QObject *parent)
    : QObject(parent)
{
    load();

    const QDateTime now = QDateTime::currentDateTime();
    m_lastMinute = QDateTime(now.date(), QTime(now.time().hour(), now.time().minute()));
    m_lastDate = now.date();

    m_checkTimer.setInterval(1000);
    m_checkTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_checkTimer, &QTimer::timeout, this, &AlarmManager::checkAlarms);
    m_checkTimer.start();
}

AlarmManager::~AlarmManager()
{
    save();
}

QList<Alarm> AlarmManager::alarms() const
{
    return m_alarms;
}

Alarm AlarmManager::findAlarm(const QString &id) const
{
    for (const Alarm &alarm : m_alarms) {
        if (alarm.id() == id)
            return alarm;
    }
    return Alarm();
}

void AlarmManager::addAlarm(const Alarm &alarm)
{
    m_alarms.append(alarm);
    m_firedToday.clear();
    save();
    emit alarmsChanged();
}

void AlarmManager::updateAlarm(const Alarm &alarm)
{
    for (int i = 0; i < m_alarms.size(); ++i) {
        if (m_alarms[i].id() == alarm.id()) {
            m_alarms[i] = alarm;
            m_firedToday.clear();
            save();
            emit alarmsChanged();
            return;
        }
    }
    addAlarm(alarm);
}

void AlarmManager::removeAlarm(const QString &id)
{
    if (m_alarms.removeIf([&id](const Alarm &a) { return a.id() == id; })) {
        m_firedToday.remove(id);
        save();
        emit alarmsChanged();
    }
}

void AlarmManager::setAlarmEnabled(const QString &id, bool enabled)
{
    for (Alarm &alarm : m_alarms) {
        if (alarm.id() == id) {
            alarm.setEnabled(enabled);
            save();
            emit alarmsChanged();
            return;
        }
    }
}

void AlarmManager::triggerAlarmsForMinute(const QDateTime &minute)
{
    if (minute.date() != m_lastDate) {
        m_firedToday.clear();
        m_lastDate = minute.date();
    }

    for (const Alarm &alarm : m_alarms) {
        if (!alarm.isActive(minute))
            continue;
        if (m_firedToday.contains(alarm.id()))
            continue;
        m_firedToday.insert(alarm.id());
        emit alarmTriggered(alarm);
    }
}

void AlarmManager::checkAlarms()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime currentMinute(now.date(), QTime(now.time().hour(), now.time().minute()));

    if (!m_lastMinute.isValid() || currentMinute < m_lastMinute) {
        // First run or the system clock moved backwards; restart tracking
        // from the current minute instead of stalling until it catches up.
        m_lastMinute = currentMinute;
        return;
    }
    if (currentMinute == m_lastMinute)
        return;

    // Evaluate every minute since the last check so alarms still fire after
    // the process was suspended. Limit catch-up to the last 24 hours.
    QDateTime minute = m_lastMinute.addSecs(60);
    const QDateTime earliest = currentMinute.addSecs(-24 * 60 * 60);
    if (minute < earliest)
        minute = earliest;

    while (minute <= currentMinute) {
        triggerAlarmsForMinute(minute);
        minute = minute.addSecs(60);
    }
    m_lastMinute = currentMinute;
}

void AlarmManager::load()
{
    QSettings settings;
    const QVariantList list = settings.value(QStringLiteral("Alarms")).toList();
    m_alarms.clear();
    for (const QVariant &v : list) {
        const QVariantMap map = v.toMap();
        Alarm alarm;
        alarm.setId(map.value(QStringLiteral("id")).toString());
        if (alarm.id().isEmpty())
            alarm.setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
        alarm.setTime(QTime::fromString(map.value(QStringLiteral("time")).toString(),
                                        QStringLiteral("HH:mm")));
        alarm.setLabel(map.value(QStringLiteral("label")).toString());
        alarm.setEnabled(map.value(QStringLiteral("enabled"), true).toBool());
        QList<int> days;
        for (const QVariant &d : map.value(QStringLiteral("days")).toList())
            days << d.toInt();
        alarm.setDays(days);
        alarm.setPlaySound(map.value(QStringLiteral("playSound"), true).toBool());
        m_alarms.append(alarm);
    }
}

void AlarmManager::save()
{
    QSettings settings;
    QVariantList list;
    for (const Alarm &alarm : m_alarms) {
        QVariantMap map;
        map[QStringLiteral("id")] = alarm.id();
        map[QStringLiteral("time")] = alarm.time().toString(QStringLiteral("HH:mm"));
        map[QStringLiteral("label")] = alarm.label();
        map[QStringLiteral("enabled")] = alarm.isEnabled();
        QVariantList days;
        for (int d : alarm.days())
            days << d;
        map[QStringLiteral("days")] = days;
        map[QStringLiteral("playSound")] = alarm.isPlaySound();
        list << map;
    }
    settings.setValue(QStringLiteral("Alarms"), list);
}
