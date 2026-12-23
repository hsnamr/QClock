#include "alarmdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace {
const char *dayShortNames[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
}

AlarmDialog::AlarmDialog(const Alarm &alarm, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(alarm.id().isEmpty() ? tr("Add Alarm") : tr("Edit Alarm"));
    setModal(true);

    auto *layout = new QVBoxLayout(this);

    auto *form = new QGridLayout();
    int row = 0;

    m_timeEdit = new QTimeEdit(alarm.time(), this);
    m_timeEdit->setDisplayFormat(QStringLiteral("HH:mm"));
    form->addWidget(new QLabel(tr("Time"), this), row, 0);
    form->addWidget(m_timeEdit, row, 1);
    ++row;

    m_labelEdit = new QLineEdit(alarm.label(), this);
    m_labelEdit->setPlaceholderText(tr("Alarm"));
    form->addWidget(new QLabel(tr("Label"), this), row, 0);
    form->addWidget(m_labelEdit, row, 1);
    ++row;

    form->addWidget(new QLabel(tr("Days"), this), row, 0);
    auto *daysLayout = new QHBoxLayout();
    for (int i = 0; i < 7; ++i) {
        m_dayChecks[i] = new QCheckBox(QLatin1String(dayShortNames[i]), this);
        m_dayChecks[i]->setChecked(alarm.days().contains(i + 1));
        daysLayout->addWidget(m_dayChecks[i]);
    }
    daysLayout->addStretch(1);
    form->addLayout(daysLayout, row, 1);
    ++row;

    m_soundCheck = new QCheckBox(tr("Play a sound when the alarm fires"), this);
    m_soundCheck->setChecked(alarm.isPlaySound());
    form->addWidget(m_soundCheck, row, 0, 1, 2);

    layout->addLayout(form);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &AlarmDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &AlarmDialog::reject);
}

AlarmDialog::~AlarmDialog() = default;

Alarm AlarmDialog::alarm() const
{
    Alarm a;
    a.setTime(m_timeEdit->time());
    a.setLabel(m_labelEdit->text().trimmed());
    QList<int> days;
    for (int i = 0; i < 7; ++i)
        if (m_dayChecks[i]->isChecked())
            days << (i + 1);
    a.setDays(days);
    a.setPlaySound(m_soundCheck->isChecked());
    return a;
}
