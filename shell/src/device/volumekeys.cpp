// SPDX-License-Identifier: GPL-2.0-only
#include "device/volumekeys.h"

#include "device/inputdevice.h"

#include <linux/input-event-codes.h>

namespace ginna {

namespace {
constexpr int repeatDelayMs = 450;
constexpr int repeatIntervalMs = 110;
}

VolumeKeys::VolumeKeys(QObject *parent) : QObject(parent)
{
    for (const char *name : {"gpio-keys", "pm8941_resin"}) {
        auto *device = new InputDevice(name, this);
        connect(device, &InputDevice::keyEvent, this, &VolumeKeys::handle);
        m_devices.append(device);
    }
    connect(&m_repeat, &QTimer::timeout, this, [this] {
        m_repeat.setInterval(repeatIntervalMs);
        if (m_held)
            emit pressed(m_held);
    });
}

void VolumeKeys::handle(int code, int value)
{
    const int step = code == KEY_VOLUMEUP ? 1 : code == KEY_VOLUMEDOWN ? -1 : 0;
    if (!step || value == 2) // the kernel's own autorepeat: we repeat ourselves
        return;
    if (value == 1) {
        m_held = step;
        emit pressed(step);
        m_repeat.start(repeatDelayMs);
    } else if (step == m_held) {
        m_held = 0;
        m_repeat.stop();
    }
}

} // namespace ginna
