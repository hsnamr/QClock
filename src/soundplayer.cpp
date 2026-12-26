#include "soundplayer.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QStringList>

namespace {
QString ensureSoundFile()
{
    QFile resource(QStringLiteral(":/timer.wav"));
    if (!resource.open(QIODevice::ReadOnly))
        return QString();

    const QByteArray data = resource.readAll();
    if (data.isEmpty())
        return QString();

    QString directory = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory))
        directory = QDir::tempPath();
    const QString path = QDir(directory).filePath(QStringLiteral("qclock-timer.wav"));

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return QString();
    if (file.write(data) != data.size())
        return QString();
    file.close();
    return path;
}

bool tryPlayer(const QString &program, const QStringList &arguments)
{
    const QString executable = QStandardPaths::findExecutable(program);
    if (executable.isEmpty())
        return false;

    QProcess process;
    process.setProgram(executable);
    process.setArguments(arguments);
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    return process.startDetached();
}
}

void SoundPlayer::playTimerFinished()
{
    const QString soundFile = ensureSoundFile();
    bool started = false;

    if (!soundFile.isEmpty()) {
        started = tryPlayer(QStringLiteral("paplay"), QStringList() << soundFile)
            || tryPlayer(QStringLiteral("pw-play"), QStringList() << soundFile)
            || tryPlayer(QStringLiteral("aplay"), QStringList() << QStringLiteral("-q") << soundFile)
            || tryPlayer(QStringLiteral("ffplay"),
                         QStringList() << QStringLiteral("-nodisp")
                                       << QStringLiteral("-autoexit")
                                       << QStringLiteral("-loglevel")
                                       << QStringLiteral("quiet")
                                       << soundFile);
    }

    // Fall back to the system bell if no audio player could be started.
    // The alarm daemon uses QCoreApplication, which has no GUI beep.
    if (!started && qobject_cast<QApplication *>(QCoreApplication::instance()))
        QApplication::beep();
}
