// SPDX-License-Identifier: GPL-2.0-only
#include "device/battery.h"

#include <QFile>
#include <QSocketNotifier>

#include <linux/netlink.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cmath>
#include <cstring>

namespace ginna {

namespace {

const QString batteryDir = QStringLiteral("/sys/class/power_supply/battery/");
const QString usbDir = QStringLiteral("/sys/class/power_supply/usb/");

// how often the numbers are read without a uevent
constexpr int pollMs = 5000;

QString readText(const QString &path, bool *ok = nullptr)
{
    QFile file(path);
    const bool opened = file.open(QIODevice::ReadOnly);
    if (ok)
        *ok = opened;
    return opened ? QString::fromLatin1(file.readAll().trimmed()) : QString();
}

int readInt(const QString &path, bool *ok = nullptr)
{
    return readText(path, ok).toInt();
}

} // namespace

Battery::Battery(QObject *parent) : QObject(parent)
{
    m_poll.setInterval(pollMs);
    connect(&m_poll, &QTimer::timeout, this, &Battery::refresh);
    m_poll.start();
    openUevents();
    refresh();
}

// the kernel's uevents (no root needed to listen): a power_supply one means the charger or the
// percentage changed
Battery::~Battery()
{
    if (m_ueventFd >= 0)
        close(m_ueventFd);
}

void Battery::openUevents()
{
    m_ueventFd = socket(AF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK,
                        NETLINK_KOBJECT_UEVENT);
    if (m_ueventFd < 0)
        return;

    sockaddr_nl addr = {};
    addr.nl_family = AF_NETLINK;
    addr.nl_groups = 1; // the kernel's group
    if (bind(m_ueventFd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        close(m_ueventFd);
        m_ueventFd = -1;
        return;
    }

    m_uevents = new QSocketNotifier(m_ueventFd, QSocketNotifier::Read, this);
    connect(m_uevents, &QSocketNotifier::activated, this, &Battery::readUevents);
}

void Battery::readUevents()
{
    char buf[4096];
    bool ours = false;
    ssize_t len;

    while ((len = recv(m_ueventFd, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[len] = 0;
        // NUL-separated KEY=value lines after the "action@path" header
        for (ssize_t i = 0; i < len; i += strlen(buf + i) + 1) {
            if (!strcmp(buf + i, "SUBSYSTEM=power_supply"))
                ours = true;
        }
    }
    if (ours)
        refresh();
}

void Battery::refresh()
{
    bool ok = false;
    const int level = readInt(batteryDir + QStringLiteral("capacity"), &ok);
    const bool available = ok;

    QString state = readText(batteryDir + QStringLiteral("status")).toLower();
    if (state.isEmpty() || state == QLatin1String("unknown"))
        state = QStringLiteral("discharging");

    QString health = readText(batteryDir + QStringLiteral("health")).toLower();
    if (health.isEmpty())
        health = QStringLiteral("good");

    const bool pluggedIn = readInt(usbDir + QStringLiteral("online")) == 1;
    const int currentMa = readInt(batteryDir + QStringLiteral("current_now")) / 1000;
    const int voltageMv = readInt(batteryDir + QStringLiteral("voltage_now")) / 1000;
    m_chargeNowMah = readInt(batteryDir + QStringLiteral("charge_now")) / 1000;
    m_chargeFullMah = readInt(batteryDir + QStringLiteral("charge_full")) / 1000;

    // the time estimate follows a smoothed current: the instant one jumps with every tap
    if (!m_avgValid || (currentMa > 0) != (m_avgCurrentMa > 0)) {
        m_avgCurrentMa = currentMa;
        m_avgValid = true;
    } else {
        m_avgCurrentMa += (currentMa - m_avgCurrentMa) / 12;
    }

    int minutesLeft = -1;
    if (state == QLatin1String("discharging") && m_avgCurrentMa < -5)
        minutesLeft = int(std::lround(60.0 * m_chargeNowMah / -m_avgCurrentMa));
    else if (state == QLatin1String("charging") && m_avgCurrentMa > 5)
        minutesLeft = int(std::lround(60.0 * (m_chargeFullMah - m_chargeNowMah) / m_avgCurrentMa));
    if (minutesLeft > 7 * 24 * 60)
        minutesLeft = -1;

    if (available == m_available && level == m_level && state == m_state
        && pluggedIn == m_pluggedIn && health == m_health && currentMa == m_currentMa
        && voltageMv == m_voltageMv && minutesLeft == m_minutesLeft)
        return;

    m_available = available;
    m_level = qBound(0, level, 100);
    m_state = state;
    m_pluggedIn = pluggedIn;
    m_health = health;
    m_currentMa = currentMa;
    m_voltageMv = voltageMv;
    m_minutesLeft = minutesLeft;
    emit changed();
}

} // namespace ginna
