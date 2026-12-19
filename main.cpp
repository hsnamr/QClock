#include "appicon.h"
#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    Q_INIT_RESOURCE(clock);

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
