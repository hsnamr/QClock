#ifndef ALARMWIDGET_H
#define ALARMWIDGET_H

#include <QWidget>
#include "alarm.h"

class QLabel;
class QPushButton;
class QShowEvent;
class QTableWidget;

// Shows the list of alarms and lets the user add, edit, enable and delete them.
class AlarmWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AlarmWidget(QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void addAlarm();
    void editAlarmById(const QString &id);
    void refresh();

private:
    QString daysText(const QList<int> &days) const;
    void rebuildTable();
    void updateRow(int row);

    QLabel *m_emptyLabel;
    QPushButton *m_addButton;
    QTableWidget *m_table;
};

#endif // ALARMWIDGET_H
