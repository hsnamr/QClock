#ifndef COUNTDOWNTIMER_H
#define COUNTDOWNTIMER_H

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QTimer>

class CountdownTimer : public QObject
{
    Q_OBJECT

public:
    enum State {
        Idle,
        Running,
        Paused,
        Finished
    };
    Q_ENUM(State)

    explicit CountdownTimer(QObject *parent = nullptr);

    State state() const;
    qint64 remainingMs() const;
    qint64 durationMs() const;
    QDateTime endTime() const;

    static QString formatDuration(qint64 milliseconds);
    static QString formatClockTime(const QDateTime &dateTime, int timeFormat);

public slots:
    void start(qint64 durationMs);
    void pause();
    void resume();
    void togglePause();
    void reset();

signals:
    void stateChanged(CountdownTimer::State state);
    void tick();
    void finished();

private slots:
    void onTick();

private:
    void setState(State state);

    QTimer m_timer;
    State m_state = Idle;
    qint64 m_durationMs = 0;
    qint64 m_remainingMs = 0;
    QDateTime m_endTime;
};

#endif // COUNTDOWNTIMER_H
