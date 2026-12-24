// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>

class QSocketNotifier;

namespace ginna {

// One evdev input device, found by its name (/sys/class/input/eventN/device/name) and read
// directly, so its keys work whatever has keyboard focus. keyEvent(code, value): value 1 = press,
// 0 = release, 2 = autorepeat.
class InputDevice : public QObject
{
    Q_OBJECT

public:
    InputDevice(const char *name, QObject *parent = nullptr);
    ~InputDevice() override;

    bool isOpen() const { return m_fd >= 0; }

    // /dev/input/eventN of the input device called `name`, or empty
    static QString findPath(const char *name);

signals:
    void keyEvent(int code, int value);

private:
    void readEvents();

    int m_fd = -1;
    QSocketNotifier *m_notifier = nullptr;
};

} // namespace ginna
