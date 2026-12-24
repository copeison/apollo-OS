// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace ginna {

class InputDevice;

// The power key (the PMIC's pm8941_pwrkey input device). Short presses turn the screen off/on;
// a long press asks to power off (the shell's slide-down screen; logind leaves both alone, see
// rootfs/ginna-powerkey/ginna-powerkey.conf).
// QML: the PowerKey singleton (import Ginna.Shell).
class PowerKey : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable CONSTANT)

public:
    explicit PowerKey(QObject *parent = nullptr);

    bool isAvailable() const;

signals:
    // pressed and released before it counted as long
    void shortPressed();
    // held down long enough: fires while still held
    void longPressed();

private:
    InputDevice *m_device;
    QElapsedTimer m_down;
    QTimer m_long;
};

} // namespace ginna
