#include "alarmwidget.h"
#include "alarmmanager.h"
#include "alarmdialog.h"

#include <QCheckBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QShowEvent>
#include <QTableWidget>
#include <QVBoxLayout>

AlarmWidget::AlarmWidget(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);

    auto *header = new QHBoxLayout();
    m_emptyLabel = new QLabel(tr("No alarms set yet."), this);
    m_addButton = new QPushButton(tr("Add Alarm"), this);
    header->addWidget(m_emptyLabel);
    header->addStretch(1);
    header->addWidget(m_addButton);
    outer->addLayout(header);

    m_table = new QTableWidget(0, 6, this);
    m_table->setHorizontalHeaderLabels(QStringList() << tr("Time")
                                                     << tr("Label")
                                                     << tr("Days")
                                                     << tr("On")
                                                     << tr("Edit")
                                                     << tr("Delete"));
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->setShowGrid(false);
    outer->addWidget(m_table, 1);

    connect(m_addButton, &QPushButton::clicked, this, &AlarmWidget::addAlarm);
    connect(&AlarmManager::instance(), &AlarmManager::alarmsChanged, this, &AlarmWidget::refresh);

    rebuildTable();
}

void AlarmWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    rebuildTable();
}

void AlarmWidget::addAlarm()
{
    AlarmDialog dialog(Alarm::defaultAlarm(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    AlarmManager::instance().addAlarm(dialog.alarm());
}

void AlarmWidget::editAlarmById(const QString &id)
{
    const Alarm alarm = AlarmManager::instance().findAlarm(id);
    AlarmDialog dialog(alarm, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    Alarm updated = dialog.alarm();
    updated.setId(id);
    AlarmManager::instance().updateAlarm(updated);
}

void AlarmWidget::refresh()
{
    rebuildTable();
}

QString AlarmWidget::daysText(const QList<int> &days) const
{
    if (days.isEmpty())
        return tr("Every day");

    QStringList names;
    for (int d : days) {
        switch (d) {
        case 1: names << tr("Mon"); break;
        case 2: names << tr("Tue"); break;
        case 3: names << tr("Wed"); break;
        case 4: names << tr("Thu"); break;
        case 5: names << tr("Fri"); break;
        case 6: names << tr("Sat"); break;
        case 7: names << tr("Sun"); break;
        default: break;
        }
    }
    return names.join(QLatin1String(", "));
}

void AlarmWidget::rebuildTable()
{
    const QList<Alarm> alarms = AlarmManager::instance().alarms();
    m_table->setRowCount(alarms.size());

    for (int i = 0; i < alarms.size(); ++i)
        updateRow(i);

    const bool empty = alarms.isEmpty();
    m_emptyLabel->setVisible(empty);
    m_table->setVisible(!empty);

    const int headerHeight = m_table->horizontalHeader()->sizeHint().height();
    const int rowHeight = qMax(30, m_table->verticalHeader()->defaultSectionSize());
    const int frameHeight = m_table->frameWidth() * 2;
    const int tableHeight = headerHeight + rowHeight * alarms.size() + frameHeight + 2;
    m_table->setFixedHeight(qMin(tableHeight, 300));
}

void AlarmWidget::updateRow(int row)
{
    const QList<Alarm> alarms = AlarmManager::instance().alarms();
    if (row < 0 || row >= alarms.size())
        return;
    const Alarm &alarm = alarms.at(row);

    auto *timeItem = new QTableWidgetItem(alarm.time().toString(QStringLiteral("HH:mm")));
    timeItem->setTextAlignment(Qt::AlignCenter);
    timeItem->setData(Qt::UserRole, alarm.id());
    m_table->setItem(row, 0, timeItem);

    auto *labelItem = new QTableWidgetItem(alarm.label().isEmpty() ? tr("Alarm") : alarm.label());
    labelItem->setTextAlignment(Qt::AlignCenter);
    m_table->setItem(row, 1, labelItem);

    auto *daysItem = new QTableWidgetItem(daysText(alarm.days()));
    daysItem->setTextAlignment(Qt::AlignCenter);
    m_table->setItem(row, 2, daysItem);

    auto *onCheck = new QCheckBox(m_table);
    onCheck->setChecked(alarm.isEnabled());
    connect(onCheck, &QCheckBox::toggled, this, [this, id = alarm.id()](bool checked) {
        AlarmManager::instance().setAlarmEnabled(id, checked);
    });
    m_table->setCellWidget(row, 3, onCheck);

    auto *editButton = new QPushButton(tr("Edit"), m_table);
    editButton->setAutoDefault(false);
    connect(editButton, &QPushButton::clicked, this, [this, id = alarm.id()]() {
        editAlarmById(id);
    });
    m_table->setCellWidget(row, 4, editButton);

    auto *deleteButton = new QPushButton(tr("Delete"), m_table);
    deleteButton->setAutoDefault(false);
    connect(deleteButton, &QPushButton::clicked, this, [this, id = alarm.id()]() {
        AlarmManager::instance().removeAlarm(id);
    });
    m_table->setCellWidget(row, 5, deleteButton);
}
