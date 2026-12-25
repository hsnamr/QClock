#ifndef ALARMIPC_H
#define ALARMIPC_H

#include <QString>

#ifdef Q_OS_UNIX
#include <unistd.h>
#endif

// Shared definitions for communication with the background alarm daemon.
namespace AlarmIpc {

inline QString serverName()
{
#ifdef Q_OS_UNIX
    // Per-user socket so multiple users on the same machine do not collide.
    return QStringLiteral("qclock-alarm-daemon-%1").arg(static_cast<qulonglong>(getuid()));
#else
    return QStringLiteral("qclock-alarm-daemon");
#endif
}

inline QString lockFileName()
{
    return serverName() + QStringLiteral(".lock");
}

} // namespace AlarmIpc

#endif // ALARMIPC_H
