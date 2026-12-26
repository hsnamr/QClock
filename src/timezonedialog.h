#ifndef TIMEZONEDIALOG_H
#define TIMEZONEDIALOG_H

#include <QDialog>
#include <QString>
#include <QStringList>

class QDialogButtonBox;
class QLineEdit;
class QListWidget;

class TimeZoneDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TimeZoneDialog(const QStringList &excludedIds, QWidget *parent = nullptr);

    QString selectedTimeZoneId() const;

    static QString cityName(const QString &zoneId);
    static QString offsetLabel(const QString &zoneId);

private slots:
    void filterZones(const QString &text);
    void updateOkButton();

private:
    QLineEdit *m_search;
    QListWidget *m_list;
    QDialogButtonBox *m_buttons;
};

#endif // TIMEZONEDIALOG_H
