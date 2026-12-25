#include "alarm.h"

#include <QJsonArray>
#include <QJsonValue>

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

QJsonObject Alarm::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), m_id);
    object.insert(QStringLiteral("time"), m_time.toString(QStringLiteral("HH:mm")));
    object.insert(QStringLiteral("label"), m_label);
    object.insert(QStringLiteral("enabled"), m_enabled);
    QJsonArray daysArray;
    for (int day : m_days)
        daysArray.append(day);
    object.insert(QStringLiteral("days"), daysArray);
    object.insert(QStringLiteral("playSound"), m_playSound);
    return object;
}

Alarm Alarm::fromJson(const QJsonObject &object)
{
    Alarm alarm;
    const QString id = object.value(QStringLiteral("id")).toString();
    if (!id.isEmpty())
        alarm.setId(id);

    const QTime time = QTime::fromString(object.value(QStringLiteral("time")).toString(),
                                         QStringLiteral("HH:mm"));
    if (time.isValid())
        alarm.setTime(time);

    alarm.setLabel(object.value(QStringLiteral("label")).toString());
    alarm.setEnabled(object.value(QStringLiteral("enabled")).toBool(true));

    QList<int> days;
    const QJsonArray daysArray = object.value(QStringLiteral("days")).toArray();
    for (const QJsonValue &day : daysArray)
        days.append(day.toInt());
    alarm.setDays(days);

    alarm.setPlaySound(object.value(QStringLiteral("playSound")).toBool(true));
    return alarm;
}

Alarm Alarm::defaultAlarm()
{
    Alarm a;
    a.setLabel(QStringLiteral("Alarm"));
    return a;
}
