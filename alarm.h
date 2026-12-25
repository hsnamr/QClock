#ifndef ALARM_H
#define ALARM_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QUuid>
#include <QTime>
#include <QString>

// A single alarm: a time of day, optionally restricted to certain days of
// the week, with a label and an on/off switch.
class Alarm
{
public:
    Alarm();

    QString id() const;
    void setId(const QString &id);

    QTime time() const;
    void setTime(const QTime &time);

    QString label() const;
    void setLabel(const QString &label);

    bool isEnabled() const;
    void setEnabled(bool enabled);

    // Days of the week (1 = Monday ... 7 = Sunday). Empty means every day.
    QList<int> days() const;
    void setDays(const QList<int> &days);

    bool isPlaySound() const;
    void setPlaySound(bool playSound);

    // Returns true if this alarm should fire at the given moment.
    bool isActive(const QDateTime &now) const;

    QJsonObject toJson() const;
    static Alarm fromJson(const QJsonObject &object);

    static Alarm defaultAlarm();

private:
    QString m_id;
    QTime m_time;
    QString m_label;
    bool m_enabled = true;
    QList<int> m_days;
    bool m_playSound = true;
};

#endif // ALARM_H
