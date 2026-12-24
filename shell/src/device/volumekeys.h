// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace ginna {

class InputDevice;

// The volume keys: volume up is a GPIO key (gpio-keys), volume down the PMIC's RESIN input
// (pm8941_resin). pressed(step) on each press and again while held: +1 up, -1 down.
// QML: the VolumeKeys singleton (import Ginna.Shell).
class VolumeKeys : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit VolumeKeys(QObject *parent = nullptr);

signals:
    void pressed(int step);

private:
    void handle(int code, int value);

    QList<InputDevice *> m_devices;
    QTimer m_repeat;
    int m_held = 0; // the step of the key held down, 0 if none
};

} // namespace ginna
