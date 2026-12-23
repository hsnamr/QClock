#include "alarm.h"

Alarm::Alarm()
    : m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_time(QTime(7, 0))
{}

QString Alarm::id() const { return m_id; }
void Alarm::setId(const QString &id) { m_id = id; }
QTime Alarm::time() const { return m_time; }
void Alarm::setTime(const QTime &time) { m_time = time; }
QString Alarm::label() const { return m_label; }
void Alarm::setLabel(const QString &label) { m_label = label; }
bool Alarm::isEnabled() const { return m_enabled; }
void Alarm::setEnabled(bool enabled) { m_enabled = enabled; }
QList<int> Alarm::days() const { return m_days; }
void Alarm::setDays(const QList<int> &days) { m_days = days; }
bool Alarm::isPlaySound() const { return m_playSound; }
void Alarm::setPlaySound(bool playSound) { m_playSound = playSound; }

bool Alarm::isActive(const QDateTime &now) const
{
    if (!m_enabled || !m_time.isValid())
        return false;

    if (now.time().hour() != m_time.hour() || now.time().minute() != m_time.minute())
        return false;

    if (!m_days.isEmpty() && !m_days.contains(now.date().dayOfWeek()))
        return false;

    return true;
}

Alarm Alarm::defaultAlarm()
{
    Alarm a;
    a.setLabel(QStringLiteral("Alarm"));
    return a;
}
