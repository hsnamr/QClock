#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QSystemTrayIcon>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class Alarm;
class AlarmManager;
class AlarmWidget;
class CountdownTimer;
class TimerWidget;
class WorldClockWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void updateTime();
    void showTimer();
    void showPreferences();
    void changeFontSize(int size);
    void onFontChanged(QFont f);
    void onOpacityChanged(int);
    void onAlarmTriggered(const Alarm &alarm);

protected:
    void closeEvent(QCloseEvent *);

private:
    Ui::MainWindow *ui;
    QSystemTrayIcon *trayicon = nullptr;
    QMenu* trayIconMenu = nullptr;

    CountdownTimer *m_countdown = nullptr;
    TimerWidget *m_timerWidget = nullptr;
    WorldClockWidget *m_worldClock = nullptr;
    AlarmWidget *m_alarmWidget = nullptr;

    QString m_fontFamily;
    int m_fontSize = 32;
    int m_opacity = 100;

    void createMenus();
    void createTrayMenu();
    void updateTrayIcon();
    void applyOpacity();
    void applyFont(const QFont &font, int size);
    void updatePreferences();
};
#endif // MAINWINDOW_H
