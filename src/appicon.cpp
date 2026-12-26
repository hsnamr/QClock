#include "appicon.h"

#include <QSize>
#include <QString>

QIcon qclockIcon()
{
    static const int sizes[] = {16, 22, 24, 32, 48, 64, 128, 256};
    QIcon icon;
    for (int size : sizes) {
        icon.addFile(QStringLiteral(":/icons/qclock-%1.png").arg(size),
                     QSize(size, size));
    }
    return icon;
}
