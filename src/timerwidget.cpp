#include "timerwidget.h"

#include <QCheckBox>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QShowEvent>
#include <QSpinBox>
#include <QVBoxLayout>

TimerWidget::TimerWidget(CountdownTimer *timer, QWidget *parent)
    : QWidget(parent)
    , m_timer(timer)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);

    m_remainingLabel = new QLabel(this);
    QFont remainingFont = m_remainingLabel->font();
    remainingFont.setPointSize(28);
    remainingFont.setBold(true);
    m_remainingLabel->setFont(remainingFont);
    m_remainingLabel->setAlignment(Qt::AlignCenter);

    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->setWordWrap(true);

    auto *inputLayout = new QGridLayout();
    auto addSpinBox = [this, inputLayout](int column, const QString &labelText, int maximum) {
        auto *label = new QLabel(labelText, this);
        label->setAlignment(Qt::AlignCenter);
        auto *spinBox = new QSpinBox(this);
        spinBox->setRange(0, maximum);
        spinBox->setAlignment(Qt::AlignCenter);
        spinBox->setMinimumWidth(72);
        inputLayout->addWidget(label, 0, column);
        inputLayout->addWidget(spinBox, 1, column);
        return spinBox;
    };

    m_hoursSpin = addSpinBox(0, tr("Hours"), 99);
    m_minutesSpin = addSpinBox(1, tr("Minutes"), 59);
    m_secondsSpin = addSpinBox(2, tr("Seconds"), 59);
    m_minutesSpin->setValue(5);

    auto *buttonLayout = new QHBoxLayout();
    m_startButton = new QPushButton(tr("Start"), this);
    m_startButton->setDefault(true);
    m_pauseButton = new QPushButton(tr("Pause"), this);
    m_resetButton = new QPushButton(tr("Reset"), this);
    buttonLayout->addWidget(m_startButton);
    buttonLayout->addWidget(m_pauseButton);
    buttonLayout->addWidget(m_resetButton);

    m_soundCheckBox = new QCheckBox(tr("Play a sound when the timer finishes"), this);
    QSettings settings;
    m_soundCheckBox->setChecked(settings.value(QStringLiteral("PlaySound"), true).toBool());

    layout->addStretch(1);
    layout->addWidget(m_remainingLabel);
    layout->addWidget(m_infoLabel);
    layout->addSpacing(8);
    layout->addLayout(inputLayout);
    layout->addSpacing(4);
    layout->addLayout(buttonLayout);
    layout->addSpacing(8);
    layout->addWidget(m_soundCheckBox, 0, Qt::AlignHCenter);
    layout->addStretch(1);

    connect(m_startButton, &QPushButton::clicked, this, &TimerWidget::onStartClicked);
    connect(m_pauseButton, &QPushButton::clicked, this, &TimerWidget::onPauseClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &TimerWidget::onResetClicked);
    connect(m_soundCheckBox, &QCheckBox::toggled, this, [](bool enabled) {
        QSettings settings;
        settings.setValue(QStringLiteral("PlaySound"), enabled);
    });
    connect(m_hoursSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &TimerWidget::updateUi);
    connect(m_minutesSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &TimerWidget::updateUi);
    connect(m_secondsSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &TimerWidget::updateUi);
    connect(m_timer, &CountdownTimer::stateChanged, this, &TimerWidget::updateUi);
    connect(m_timer, &CountdownTimer::tick, this, &TimerWidget::updateUi);

    updateUi();
}

void TimerWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateUi();
}

qint64 TimerWidget::selectedDurationMs() const
{
    const qint64 seconds = static_cast<qint64>(m_hoursSpin->value()) * 3600
        + static_cast<qint64>(m_minutesSpin->value()) * 60
        + static_cast<qint64>(m_secondsSpin->value());
    return seconds * 1000;
}

void TimerWidget::onStartClicked()
{
    const qint64 duration = selectedDurationMs();
    if (duration > 0)
        m_timer->start(duration);
}

void TimerWidget::onPauseClicked()
{
    m_timer->togglePause();
}

void TimerWidget::onResetClicked()
{
    m_timer->reset();
}

void TimerWidget::updateUi()
{
    QSettings settings;
    const int timeFormat = settings.value(QStringLiteral("TimeFormat"), 1).toInt();
    const CountdownTimer::State state = m_timer->state();
    const bool idleLike = (state == CountdownTimer::Idle || state == CountdownTimer::Finished);
    const bool hasDuration = selectedDurationMs() > 0;

    m_hoursSpin->setEnabled(idleLike);
    m_minutesSpin->setEnabled(idleLike);
    m_secondsSpin->setEnabled(idleLike);

    m_startButton->setEnabled(idleLike && hasDuration);
    m_pauseButton->setEnabled(state == CountdownTimer::Running || state == CountdownTimer::Paused);
    m_pauseButton->setText(state == CountdownTimer::Paused ? tr("Resume") : tr("Pause"));
    m_resetButton->setEnabled(state != CountdownTimer::Idle);

    switch (state) {
    case CountdownTimer::Idle:
        m_remainingLabel->setText(CountdownTimer::formatDuration(selectedDurationMs()));
        m_infoLabel->setText(hasDuration
            ? tr("Set a duration, then press Start.")
            : tr("Enter a duration to start a timer."));
        break;
    case CountdownTimer::Running:
        m_remainingLabel->setText(CountdownTimer::formatDuration(m_timer->remainingMs()));
        m_infoLabel->setText(tr("Ends at %1").arg(
            CountdownTimer::formatClockTime(m_timer->endTime(), timeFormat)));
        break;
    case CountdownTimer::Paused:
        m_remainingLabel->setText(CountdownTimer::formatDuration(m_timer->remainingMs()));
        m_infoLabel->setText(tr("Paused"));
        break;
    case CountdownTimer::Finished:
        m_remainingLabel->setText(CountdownTimer::formatDuration(0));
        m_infoLabel->setText(tr("Time's up!"));
        break;
    }
}
