// SPDX-License-Identifier: GPL-2.0-only
#include "device/inputdevice.h"

#include <QDir>
#include <QFile>
#include <QSocketNotifier>

#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

namespace ginna {

namespace {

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

InputDevice::InputDevice(const char *name, QObject *parent) : QObject(parent)
{
    const QString path = findDevice(name);
    if (path.isEmpty())
        return;
    m_fd = ::open(QFile::encodeName(path).constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (m_fd < 0) {
        qWarning("input: cannot open %s (%s)", qPrintable(path), name);
        return;
    }
    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &InputDevice::readEvents);
}

InputDevice::~InputDevice()
{
    if (m_fd >= 0)
        ::close(m_fd);
}

void InputDevice::readEvents()
{
    input_event events[16];
    ssize_t n;
    while ((n = ::read(m_fd, events, sizeof(events))) > 0) {
        for (size_t i = 0; i < size_t(n) / sizeof(input_event); i++) {
            if (events[i].type == EV_KEY)
                emit keyEvent(events[i].code, events[i].value);
        }
    }
}

} // namespace ginna
