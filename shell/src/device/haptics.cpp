// SPDX-License-Identifier: GPL-2.0-only
#include "device/haptics.h"

#include "device/inputdevice.h"

#include <QFile>
#include <QSettings>

#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace ginna {

namespace {

// the PMI632 vibrator (pm8xxx-vibrator)
constexpr const char *deviceName = "pm8xxx_vib_ffmemless";

// pulse lengths: the coin motor needs a few tens of ms to spin up, and the kernel driver switches
// it from a work item, so a pulse much shorter than this can end before it starts (2026-12-24:
// 22/30 ms felt spotty and weak)
constexpr int keyPressMs = 40;
constexpr int navPressMs = 55;

const QString keyboardKey = QStringLiteral("haptics/keyboard");
const QString navKeysKey = QStringLiteral("haptics/navKeys");

} // namespace

Haptics::Haptics(QObject *parent) : QObject(parent)
{
    QSettings settings;
    m_keyboard = settings.value(keyboardKey, true).toBool();
    m_navKeys = settings.value(navKeysKey, true).toBool();

    const QString path = InputDevice::findPath(deviceName);
    if (path.isEmpty())
        return;
    m_fd = ::open(QFile::encodeName(path).constData(), O_RDWR | O_CLOEXEC);
    if (m_fd < 0)
        qWarning("haptics: cannot open %s", qPrintable(path));
}

Haptics::~Haptics()
{
    if (m_fd >= 0)
        ::close(m_fd);
}

void Haptics::setKeyboard(bool on)
{
    if (on == m_keyboard)
        return;
    m_keyboard = on;
    QSettings().setValue(keyboardKey, on);
    emit keyboardChanged();
}

void Haptics::setNavKeys(bool on)
{
    if (on == m_navKeys)
        return;
    m_navKeys = on;
    QSettings().setValue(navKeysKey, on);
    emit navKeysChanged();
}

void Haptics::vibrate(int ms, qreal strength)
{
    if (m_fd < 0 || ms <= 0)
        return;

    // one effect, updated in place with each pulse's length and strength; the kernel's
    // memoryless force-feedback layer stops it after the length
    ff_effect effect = {};
    effect.type = FF_RUMBLE;
    effect.id = m_effect;
    effect.u.rumble.strong_magnitude = quint16(qBound(qreal(0), strength, qreal(1)) * 0xffff);
    effect.replay.length = quint16(qMin(ms, 5000));
    if (::ioctl(m_fd, EVIOCSFF, &effect) < 0) {
        m_effect = -1;
        return;
    }
    m_effect = effect.id;

    input_event play = {};
    play.type = EV_FF;
    play.code = quint16(m_effect);
    play.value = 1;
    if (::write(m_fd, &play, sizeof(play)) < 0)
        qWarning("haptics: cannot play");
}

void Haptics::keyPress()
{
    if (m_keyboard)
        vibrate(keyPressMs);
}

void Haptics::navPress()
{
    if (m_navKeys)
        vibrate(navPressMs);
}

} // namespace ginna
