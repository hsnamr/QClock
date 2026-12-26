#include "timezonedialog.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTimeZone>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QString zoneOffsetLabel(const QTimeZone &zone)
{
    if (!zone.isValid())
        return QString();

    const int offset = zone.offsetFromUtc(QDateTime::currentDateTimeUtc());
    const int absoluteOffset = qAbs(offset);
    const QString sign = offset < 0 ? QStringLiteral("-") : QStringLiteral("+");
    return QStringLiteral("UTC%1%2:%3")
        .arg(sign)
        .arg(absoluteOffset / 3600, 2, 10, QLatin1Char('0'))
        .arg((absoluteOffset % 3600) / 60, 2, 10, QLatin1Char('0'));
}
}

TimeZoneDialog::TimeZoneDialog(const QStringList &excludedIds, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Add City or Time Zone"));
    resize(500, 440);

    auto *layout = new QVBoxLayout(this);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search city or time zone..."));
    m_search->setClearButtonEnabled(true);
    layout->addWidget(m_search);

    m_list = new QListWidget(this);
    m_list->setAlternatingRowColors(true);
    m_list->setTextElideMode(Qt::ElideRight);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_list, 1);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(m_buttons);

    QStringList ids;
    const QList<QByteArray> available = QTimeZone::availableTimeZoneIds();
    for (const QByteArray &rawId : available) {
        const QString id = QString::fromLatin1(rawId);
        if (id == QLatin1String("localtime") || id == QLatin1String("Factory"))
            continue;
        if (id.startsWith(QLatin1String("Etc/")) && id != QLatin1String("Etc/UTC"))
            continue;
        if (excludedIds.contains(id))
            continue;
        ids.append(id);
    }

    std::sort(ids.begin(), ids.end(), [](const QString &left, const QString &right) {
        const int cityComparison = cityName(left).compare(cityName(right), Qt::CaseInsensitive);
        if (cityComparison != 0)
            return cityComparison < 0;
        return left.compare(right, Qt::CaseInsensitive) < 0;
    });

    for (const QString &id : ids) {
        const QTimeZone zone(id.toUtf8());
        const QString offset = zoneOffsetLabel(zone);
        const QString label = offset.isEmpty()
            ? tr("%1 — %2").arg(cityName(id), id)
            : tr("%1 — %2 (%3)").arg(cityName(id), id, offset);
        auto *item = new QListWidgetItem(label, m_list);
        item->setData(Qt::UserRole, id);
        item->setToolTip(label);
    }

    connect(m_search, &QLineEdit::textChanged, this, &TimeZoneDialog::filterZones);
    connect(m_list, &QListWidget::itemSelectionChanged, this, &TimeZoneDialog::updateOkButton);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item && !item->isHidden()) {
            m_list->setCurrentItem(item);
            accept();
        }
    });
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    updateOkButton();
    m_search->setFocus();
}

QString TimeZoneDialog::selectedTimeZoneId() const
{
    const QListWidgetItem *item = m_list->currentItem();
    if (!item || item->isHidden())
        return QString();
    return item->data(Qt::UserRole).toString();
}

QString TimeZoneDialog::cityName(const QString &zoneId)
{
    if (zoneId == QLatin1String("UTC"))
        return QStringLiteral("UTC");

    QString name = zoneId;
    const int slash = name.lastIndexOf(QLatin1Char('/'));
    if (slash >= 0)
        name = name.mid(slash + 1);
    name.replace(QLatin1Char('_'), QLatin1Char(' '));
    return name;
}

QString TimeZoneDialog::offsetLabel(const QString &zoneId)
{
    return zoneOffsetLabel(QTimeZone(zoneId.toUtf8()));
}

void TimeZoneDialog::filterZones(const QString &text)
{
    const QString query = text.trimmed();
    QListWidgetItem *firstMatch = nullptr;

    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        const bool matches = query.isEmpty()
            || item->text().contains(query, Qt::CaseInsensitive);
        item->setHidden(!matches);
        if (matches && !firstMatch)
            firstMatch = item;
    }

    QListWidgetItem *current = m_list->currentItem();
    if ((current && current->isHidden()) || (!query.isEmpty() && !current)) {
        if (firstMatch)
            m_list->setCurrentItem(firstMatch);
        else
            m_list->setCurrentRow(-1);
    }

    updateOkButton();
}

void TimeZoneDialog::updateOkButton()
{
    QPushButton *okButton = m_buttons->button(QDialogButtonBox::Ok);
    if (okButton)
        okButton->setEnabled(!selectedTimeZoneId().isEmpty());
}
