// SPDX-License-Identifier: GPL-2.0-only
#include "device/powerkey.h"

#include <QDir>
#include <QFile>
#include <QSocketNotifier>

#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

namespace ginna {

namespace {

constexpr char deviceName[] = "pm8941_pwrkey";
constexpr qint64 shortPressMs = 1000;

// /dev/input/eventN of the input device called `name`, or empty
QString findDevice(const char *name)
{
    const QDir inputs(QStringLiteral("/sys/class/input"));
    const QStringList events = inputs.entryList({QStringLiteral("event*")}, QDir::Dirs);
    for (const QString &event : events) {
        QFile file(inputs.filePath(event + QStringLiteral("/device/name")));
        if (file.open(QIODevice::ReadOnly) && file.readAll().trimmed() == name)
            return QStringLiteral("/dev/input/") + event;
    }
    return {};
}

} // namespace

PowerKey::PowerKey(QObject *parent) : QObject(parent)
{
    const QString path = findDevice(deviceName);
    if (path.isEmpty())
        return;
    m_fd = ::open(QFile::encodeName(path).constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (m_fd < 0) {
        qWarning("power key: cannot open %s", qPrintable(path));
        return;
    }
    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &PowerKey::readEvents);
}

PowerKey::~PowerKey()
{
    if (m_fd >= 0)
        ::close(m_fd);
}

void PowerKey::readEvents()
{
    input_event events[16];
    ssize_t n;
    while ((n = ::read(m_fd, events, sizeof(events))) > 0) {
        for (size_t i = 0; i < size_t(n) / sizeof(input_event); i++) {
            const input_event &ev = events[i];
            if (ev.type != EV_KEY || ev.code != KEY_POWER)
                continue;
            if (ev.value == 1) {
                m_down.start();
            } else if (ev.value == 0 && m_down.isValid()) {
                if (m_down.elapsed() < shortPressMs)
                    emit shortPressed();
                m_down.invalidate();
            }
        }
    }
}

} // namespace ginna
