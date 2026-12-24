// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QSocketNotifier;

namespace ginna {

// The power key (the PMIC's pm8941_pwrkey input device), read directly so it works whatever has
// keyboard focus. Short presses are the shell's; long presses are logind's (power off, see
// rootfs/ginna-powerkey/ginna-powerkey.conf). QML: the PowerKey singleton (import Ginna.Shell).
class PowerKey : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable CONSTANT)

public:
    explicit PowerKey(QObject *parent = nullptr);
    ~PowerKey() override;

    bool isAvailable() const { return m_fd >= 0; }

signals:
    // pressed and released within a second
    void shortPressed();

private:
    void readEvents();

    int m_fd = -1;
    QSocketNotifier *m_notifier = nullptr;
    QElapsedTimer m_down;
};

} // namespace ginna
