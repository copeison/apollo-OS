// SPDX-License-Identifier: GPL-2.0-only
#include "device/powerkey.h"

#include "device/inputdevice.h"

#include <linux/input-event-codes.h>

namespace ginna {

namespace {
constexpr qint64 shortPressMs = 1000;
}

PowerKey::PowerKey(QObject *parent)
    : QObject(parent), m_device(new InputDevice("pm8941_pwrkey", this))
{
    connect(m_device, &InputDevice::keyEvent, this, [this](int code, int value) {
        if (code != KEY_POWER)
            return;
        if (value == 1) {
            m_down.start();
        } else if (value == 0 && m_down.isValid()) {
            if (m_down.elapsed() < shortPressMs)
                emit shortPressed();
            m_down.invalidate();
        }
    });
}

bool PowerKey::isAvailable() const
{
    return m_device->isOpen();
}

} // namespace ginna
