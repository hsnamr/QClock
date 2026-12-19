#ifndef TIMERWIDGET_H
#define TIMERWIDGET_H

#include <QWidget>

#include "countdowntimer.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QShowEvent;
class QSpinBox;

class TimerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TimerWidget(CountdownTimer *timer, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void updateUi();
    void onStartClicked();
    void onPauseClicked();
    void onResetClicked();

private:
    qint64 selectedDurationMs() const;

    CountdownTimer *m_timer;
    QSpinBox *m_hoursSpin;
    QSpinBox *m_minutesSpin;
    QSpinBox *m_secondsSpin;
    QPushButton *m_startButton;
    QPushButton *m_pauseButton;
    QPushButton *m_resetButton;
    QCheckBox *m_soundCheckBox;
    QLabel *m_remainingLabel;
    QLabel *m_infoLabel;
};

#endif // TIMERWIDGET_H
