#include "countdowntimer.h"

#include <QtGlobal>

CountdownTimer::CountdownTimer(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(200);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &CountdownTimer::onTick);
}

CountdownTimer::State CountdownTimer::state() const
{
    return m_state;
}

qint64 CountdownTimer::remainingMs() const
{
    switch (m_state) {
    case Running:
        return qMax<qint64>(0, QDateTime::currentDateTime().msecsTo(m_endTime));
    case Finished:
        return 0;
    case Idle:
    case Paused:
        return m_remainingMs;
    }
    return 0;
}

qint64 CountdownTimer::durationMs() const
{
    return m_durationMs;
}

QDateTime CountdownTimer::endTime() const
{
    return m_endTime;
}

QString CountdownTimer::formatDuration(qint64 milliseconds)
{
    if (milliseconds < 0)
        milliseconds = 0;

    // Round up so a freshly started timer shows its full duration.
    const qint64 totalSeconds = (milliseconds + 999) / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;

    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }

    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString CountdownTimer::formatClockTime(const QDateTime &dateTime, int timeFormat)
{
    if (!dateTime.isValid())
        return QString();

    const QString format = (timeFormat == 0)
        ? QStringLiteral("hh:mm AP")
        : QStringLiteral("HH:mm");
    return dateTime.toString(format);
}

void CountdownTimer::start(qint64 durationMs)
{
    if (durationMs <= 0)
        return;

    m_durationMs = durationMs;
    m_remainingMs = durationMs;
    m_endTime = QDateTime::currentDateTime().addMSecs(durationMs);
    setState(Running);
    m_timer.start();
    emit tick();
}

void CountdownTimer::pause()
{
    if (m_state != Running)
        return;

    m_remainingMs = remainingMs();
    m_endTime = QDateTime();
    m_timer.stop();

    if (m_remainingMs <= 0) {
        m_remainingMs = 0;
        setState(Finished);
        emit tick();
        emit finished();
        return;
    }

    setState(Paused);
    emit tick();
}

void CountdownTimer::resume()
{
    if (m_state != Paused || m_remainingMs <= 0)
        return;

    m_endTime = QDateTime::currentDateTime().addMSecs(m_remainingMs);
    setState(Running);
    m_timer.start();
    emit tick();
}

void CountdownTimer::togglePause()
{
    if (m_state == Running)
        pause();
    else if (m_state == Paused)
        resume();
}

void CountdownTimer::reset()
{
    m_timer.stop();
    m_endTime = QDateTime();
    m_remainingMs = 0;
    m_durationMs = 0;

    if (m_state != Idle) {
        setState(Idle);
        emit tick();
    }
}

void CountdownTimer::onTick()
{
    if (m_state != Running)
        return;

    if (remainingMs() > 0) {
        emit tick();
        return;
    }

    m_timer.stop();
    m_remainingMs = 0;
    m_endTime = QDateTime();
    setState(Finished);
    emit tick();
    emit finished();
}

void CountdownTimer::setState(State state)
{
    if (m_state == state)
        return;

    m_state = state;
    emit stateChanged(m_state);
}
