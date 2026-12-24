// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// Powering off and restarting, through logind (org.freedesktop.login1 on the system bus; allowed
// without a password by rootfs/polkit/50-ginna-power.rules). QML: the Power singleton
// (import Ginna.Shell).
class Power : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Power(QObject *parent = nullptr);

    Q_INVOKABLE void powerOff();
    Q_INVOKABLE void reboot();

signals:
    // logind refused (no permission) or could not be reached
    void failed(const QString &message);

private:
    void call(const char *method);
};

} // namespace ginna
