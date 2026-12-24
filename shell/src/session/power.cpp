// SPDX-License-Identifier: GPL-2.0-only
#include "session/power.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace ginna {

Power::Power(QObject *parent) : QObject(parent) {}

void Power::powerOff()
{
    call("PowerOff");
}

void Power::reboot()
{
    call("Reboot");
}

void Power::call(const char *method)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
        QStringLiteral("org.freedesktop.login1.Manager"), QString::fromLatin1(method));
    // not interactive: no password prompt could be answered from here
    message << false;

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<> reply = *watcher;
        if (reply.isError()) {
            qWarning("power: %s", qPrintable(reply.error().message()));
            emit failed(reply.error().message());
        }
        watcher->deleteLater();
    });
}

} // namespace ginna
