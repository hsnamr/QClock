#include "alarmdaemon.h"
#include "appicon.h"
#include "mainwindow.h"

#include <QApplication>
#include <QCoreApplication>

#include <cstring>

namespace {
bool isDaemonInvocation(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--daemon") == 0)
            return true;
    }
    return false;
}

int runDaemon(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setOrganizationName(QString("Code Buffer"));
    // Keep the application name for QSettings compatibility with the GUI.
    app.setApplicationName("Clock Widget");

    AlarmDaemon daemon;
    if (!daemon.start())
        return 0;
    return app.exec();
}
}

int main(int argc, char *argv[])
{
    Q_INIT_RESOURCE(clock);

    if (isDaemonInvocation(argc, argv))
        return runDaemon(argc, argv);

    QApplication a(argc, argv);

    a.setOrganizationName(QString("Code Buffer"));
    // Keep the application name for QSettings compatibility; QClock is the
    // user-facing display name.
    a.setApplicationName("Clock Widget");
    a.setApplicationDisplayName(QStringLiteral("QClock"));
    a.setWindowIcon(qclockIcon());

    MainWindow w;
    w.show();
    return a.exec();
}
