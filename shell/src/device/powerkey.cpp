// SPDX-License-Identifier: GPL-2.0-only
#include "device/powerkey.h"

#include "device/inputdevice.h"

#include <linux/input-event-codes.h>

namespace ginna {

namespace {
// held this long, a press asks to power off
constexpr int longPressMs = 800;
}

PowerKey::PowerKey(QObject *parent)
    : QObject(parent), m_device(new InputDevice("pm8941_pwrkey", this))
{
    m_long.setSingleShot(true);
    m_long.setInterval(longPressMs);
    connect(&m_long, &QTimer::timeout, this, [this] {
        m_down.invalidate();    // the release is not a short press any more
        emit longPressed();
    });
    connect(m_device, &InputDevice::keyEvent, this, [this](int code, int value) {
        if (code != KEY_POWER)
            return;
        if (value == 1) {
            m_down.start();
            m_long.start();
        } else if (value == 0) {
            m_long.stop();
            if (m_down.isValid())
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
