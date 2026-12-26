#include "worldclockwidget.h"
#include "timezonedialog.h"

#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTimeZone>
#include <QTimer>
#include <QVBoxLayout>

WorldClockWidget::WorldClockWidget(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto *group = new QGroupBox(tr("World Clocks"), this);
    auto *groupLayout = new QVBoxLayout(group);

    auto *headerLayout = new QHBoxLayout();
    m_emptyLabel = new QLabel(tr("No additional cities yet."), group);
    m_addButton = new QPushButton(tr("Add City..."), group);
    headerLayout->addWidget(m_emptyLabel);
    headerLayout->addStretch(1);
    headerLayout->addWidget(m_addButton);
    groupLayout->addLayout(headerLayout);

    m_table = new QTableWidget(0, 3, group);
    m_table->setHorizontalHeaderLabels(QStringList() << tr("City") << tr("Time") << QString());
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->setShowGrid(false);
    groupLayout->addWidget(m_table, 1);

    outerLayout->addWidget(group);
    outerLayout->addStretch(1);

    QSettings settings;
    const QStringList stored = settings.value(QStringLiteral("WorldClocks")).toStringList();
    QStringList validIds;
    for (const QString &id : stored) {
        if (validIds.contains(id))
            continue;
        if (QTimeZone(id.toUtf8()).isValid())
            validIds.append(id);
    }
    m_zoneIds = validIds;

    connect(m_addButton, &QPushButton::clicked, this, &WorldClockWidget::addTimeZone);

    rebuildTable();
}

void WorldClockWidget::refresh(int timeFormat, bool showSeconds)
{
    m_timeFormat = timeFormat;
    m_showSeconds = showSeconds;

    for (int row = 0; row < m_zoneIds.size(); ++row)
        updateRow(row);
}

void WorldClockWidget::addTimeZone()
{
    TimeZoneDialog dialog(m_zoneIds, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString zoneId = dialog.selectedTimeZoneId();
    if (zoneId.isEmpty() || m_zoneIds.contains(zoneId))
        return;

    m_zoneIds.append(zoneId);
    saveZones();
    rebuildTable();
}

void WorldClockWidget::removeTimeZone(const QString &zoneId)
{
    if (!m_zoneIds.removeOne(zoneId))
        return;

    saveZones();
    rebuildTable();
}

void WorldClockWidget::rebuildTable()
{
    m_table->setRowCount(m_zoneIds.size());

    for (int row = 0; row < m_zoneIds.size(); ++row) {
        const QString &zoneId = m_zoneIds.at(row);

        auto *cityItem = new QTableWidgetItem(TimeZoneDialog::cityName(zoneId));
        const QString offset = TimeZoneDialog::offsetLabel(zoneId);
        cityItem->setToolTip(offset.isEmpty() ? zoneId : tr("%1 (%2)").arg(zoneId, offset));
        m_table->setItem(row, 0, cityItem);

        auto *timeItem = new QTableWidgetItem();
        timeItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, 1, timeItem);

        auto *removeButton = new QPushButton(tr("Remove"), m_table);
        removeButton->setAutoDefault(false);
        connect(removeButton, &QPushButton::clicked, this, [this, zoneId]() {
            QTimer::singleShot(0, this, [this, zoneId]() {
                removeTimeZone(zoneId);
            });
        });
        m_table->setCellWidget(row, 2, removeButton);

        updateRow(row);
    }

    const int headerHeight = m_table->horizontalHeader()->sizeHint().height();
    const int rowHeight = qMax(30, m_table->verticalHeader()->defaultSectionSize());
    const int frameHeight = m_table->frameWidth() * 2;
    const int tableHeight = headerHeight + rowHeight * m_zoneIds.size() + frameHeight + 2;
    m_table->setFixedHeight(qMin(tableHeight, 240));

    const bool empty = m_zoneIds.isEmpty();
    m_emptyLabel->setVisible(empty);
    m_table->setVisible(!empty);
}

void WorldClockWidget::updateRow(int row)
{
    if (row < 0 || row >= m_zoneIds.size())
        return;

    QTableWidgetItem *timeItem = m_table->item(row, 1);
    if (!timeItem)
        return;

    const QTimeZone zone(m_zoneIds.at(row).toUtf8());
    if (!zone.isValid()) {
        timeItem->setText(QStringLiteral("--:--"));
        return;
    }

    QString format;
    if (m_timeFormat == 0)
        format = m_showSeconds ? QStringLiteral("hh:mm:ss AP") : QStringLiteral("hh:mm AP");
    else
        format = m_showSeconds ? QStringLiteral("HH:mm:ss") : QStringLiteral("HH:mm");

    const QDateTime now = QDateTime::currentDateTimeUtc().toTimeZone(zone);
    const QString text = now.toString(format);
    if (timeItem->text() != text)
        timeItem->setText(text);
}

void WorldClockWidget::saveZones()
{
    QSettings settings;
    settings.setValue(QStringLiteral("WorldClocks"), m_zoneIds);
}
