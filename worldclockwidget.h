#ifndef WORLDCLOCKWIDGET_H
#define WORLDCLOCKWIDGET_H

#include <QStringList>
#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;

class WorldClockWidget : public QWidget
{
    Q_OBJECT

public:
    explicit WorldClockWidget(QWidget *parent = nullptr);

    void refresh(int timeFormat, bool showSeconds);

private slots:
    void addTimeZone();

private:
    void removeTimeZone(const QString &zoneId);
    void rebuildTable();
    void updateRow(int row);
    void saveZones();

    QTableWidget *m_table;
    QLabel *m_emptyLabel;
    QPushButton *m_addButton;
    QStringList m_zoneIds;
    int m_timeFormat = 1;
    bool m_showSeconds = false;
};

#endif // WORLDCLOCKWIDGET_H
