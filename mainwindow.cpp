#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "alarm.h"
#include "alarmmanager.h"
#include "alarmwidget.h"
#include "appicon.h"
#include "prefrences.h"
#include "countdowntimer.h"
#include "timerwidget.h"
#include "worldclockwidget.h"
#include "soundplayer.h"

#include<QAction>
#include<QApplication>
#include<QCloseEvent>
#include<QColor>
#include<QFont>
#include<QIcon>
#include<QMenu>
#include<QMenuBar>
#include<QPalette>
#include<QSettings>
#include<QTime>
#include<QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowIcon(qclockIcon());

    QSettings settings;
    restoreGeometry(settings.value(QStringLiteral("WindowGeometry")).toByteArray());

    createMenus();

    m_worldClock = new WorldClockWidget(this);
    ui->clockLayout->addWidget(m_worldClock);

    m_countdown = new CountdownTimer(this);
    m_timerWidget = new TimerWidget(m_countdown, this);
    ui->tabWidget->addTab(m_timerWidget, tr("Timer"));

    m_alarmWidget = new AlarmWidget(this);
    ui->tabWidget->addTab(m_alarmWidget, tr("Alarms"));

    connect(&AlarmManager::instance(), &AlarmManager::alarmTriggered,
            this, &MainWindow::onAlarmTriggered);

    connect(m_countdown, &CountdownTimer::finished, this, [this]() {
        QSettings settings;
        if (settings.value(QStringLiteral("PlaySound"), true).toBool())
            SoundPlayer::playTimerFinished();

        if (trayicon && trayicon->isVisible()) {
            trayicon->showMessage(tr("Timer finished"),
                                  tr("Time's up!"),
                                  QSystemTrayIcon::Information,
                                  5000);
        }
        QApplication::alert(this);
    });

    updatePreferences();

    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateTime);
    timer->start(250);

    updateTime();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    QAction *quitAction = fileMenu->addAction(tr("&Quit"));
    connect(quitAction, &QAction::triggered, this, &MainWindow::close);

    QMenu *settingsMenu = menuBar()->addMenu(tr("&Settings"));
    QAction *prefsAction = settingsMenu->addAction(tr("&Preferences..."));
    connect(prefsAction, &QAction::triggered, this, &MainWindow::showPreferences);
}

void MainWindow::createTrayMenu()
{
    if (trayicon)
        return;

    //add tray icon
    trayicon = new QSystemTrayIcon(this);
    trayicon->setIcon(qclockIcon());
    trayicon->setToolTip(tr("QClock"));
    //tray icon menu
    trayIconMenu = new QMenu(this);
    //create the actions
    QAction *timerAction = new QAction(tr("&Timer..."), this);
    connect(timerAction, &QAction::triggered, this, &MainWindow::showTimer);
    QAction *minimizeAction = new QAction(tr("Mi&nimize"), this);
    connect(minimizeAction, &QAction::triggered, this, &MainWindow::hide);
    QAction *showAction= new QAction(tr("&Show"), this);
    connect(showAction, &QAction::triggered, this, [this]() {
        show();
        raise();
        activateWindow();
    });
    QAction *prefsAction = new QAction(tr("&Preferences..."), this);
    connect(prefsAction, &QAction::triggered, this, &MainWindow::showPreferences);
    QAction *quitAction= new QAction(tr("&Quit"), this);
    connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
    //add the actions to tray menu
    trayIconMenu->addAction(timerAction);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(minimizeAction);
    trayIconMenu->addAction(showAction);
    trayIconMenu->addAction(prefsAction);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(quitAction);
    //add them to the tray
    trayicon->setContextMenu(trayIconMenu);
}

void MainWindow::updateTrayIcon()
{
    QSettings settings;
    const bool showTrayIcon = settings.value(QStringLiteral("ShowTrayIcon"), false).toBool();

    if (showTrayIcon) {
        if (!trayicon)
            createTrayMenu();
        trayicon->show();
    } else if (trayicon) {
        trayicon->hide();
    }
}

void MainWindow::updateTime()
{
    QTime currentTime = QTime::currentTime();
    QSettings s;

    int timeformat = s.value(QStringLiteral("TimeFormat"), 1).toInt();
    const bool showSeconds = s.value(QStringLiteral("ShowSeconds"), false).toBool();

    QString format;
    if (timeformat == 0)
        format = showSeconds ? QStringLiteral("hh:mm:ss AP") : QStringLiteral("hh:mm AP");
    else
        format = showSeconds ? QStringLiteral("HH:mm:ss") : QStringLiteral("HH:mm");

    QString currentTimeString = currentTime.toString(format);

    if (!showSeconds && currentTime.second() % 2 == 0)
        currentTimeString[2] = QLatin1Char(' ');

    ui->timeDisplay->setText(currentTimeString);

    if (m_worldClock)
        m_worldClock->refresh(timeformat, showSeconds);
}

void MainWindow::showTimer()
{
    show();
    raise();
    activateWindow();
    ui->tabWidget->setCurrentWidget(m_timerWidget);
}

void MainWindow::onAlarmTriggered(const Alarm &alarm)
{
    QSettings settings;
    if (alarm.isPlaySound() && settings.value(QStringLiteral("PlaySound"), true).toBool())
        SoundPlayer::playTimerFinished();

    if (trayicon && trayicon->isVisible()) {
        trayicon->showMessage(tr("Alarm"),
                              alarm.label().isEmpty() ? tr("Time's up!") : alarm.label(),
                              QSystemTrayIcon::Information,
                              5000);
    }
    QApplication::alert(this);
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    QSettings settings;
    settings.setValue(QStringLiteral("WindowGeometry"), saveGeometry());
    e->accept();
    qApp->quit();
}

void MainWindow::applyOpacity()
{
    QColor colour = QApplication::palette().color(QPalette::WindowText);
    colour.setAlphaF(qBound(0, m_opacity, 100) / 100.0);

    QPalette p = ui->timeDisplay->palette();
    p.setColor(QPalette::WindowText, colour);
    ui->timeDisplay->setPalette(p);
    this->update();
}

void MainWindow::applyFont(const QFont &font, int size)
{
    QFont clockFont(font);
    clockFont.setPointSize(size);
    ui->timeDisplay->setFont(clockFont);
}

void MainWindow::showPreferences()
{
    prefrences p(this);

    connect(&p, SIGNAL(fontValueChanged(int)), this, SLOT(changeFontSize(int)));
    connect(&p, SIGNAL(fontChanged(QFont)), this, SLOT(onFontChanged(QFont)));
    connect(&p, &prefrences::opacityValueChanged, this, &MainWindow::onOpacityChanged);

    p.exec();
    updatePreferences();
}

void MainWindow::changeFontSize(int size)
{
    m_fontSize = size;
    applyFont(QFont(m_fontFamily), m_fontSize);
}

void MainWindow::onFontChanged(QFont f)
{
    m_fontFamily = f.family();
    applyFont(f, m_fontSize);
}

void MainWindow::onOpacityChanged(int opacity)
{
    m_opacity = opacity;
    applyOpacity();
}

void MainWindow::updatePreferences()
{
    QSettings settings;
    m_fontFamily = settings.value(QStringLiteral("Font"), QApplication::font().family()).toString();
    m_fontSize = settings.value(QStringLiteral("FontSize"), 32).toInt();
    if (m_fontSize <= 0)
        m_fontSize = 32;
    QFont font(m_fontFamily);
    applyFont(font, m_fontSize);

    qreal opacity = settings.value(QStringLiteral("Opacity"), 1.0).toReal();
    onOpacityChanged(qBound(0, qRound(opacity * 100), 100));

    updateTrayIcon();
    updateTime();
}
