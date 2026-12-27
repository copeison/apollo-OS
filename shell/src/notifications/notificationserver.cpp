// SPDX-License-Identifier: GPL-2.0-only
#include "notifications/notificationserver.h"

#include "apps/desktopentry.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QUrl>

namespace ginna {

namespace {

const QString serviceName = QStringLiteral("org.freedesktop.Notifications");
const QString objectPath = QStringLiteral("/org/freedesktop/Notifications");

// app_icon and image-path may be a file:// URL, a path or an icon name
QString resolveIcon(const QString &icon)
{
    if (icon.isEmpty())
        return {};
    if (icon.startsWith(QLatin1String("file://")))
        return QUrl(icon).toLocalFile();
    return resolveIconPath(icon);
}

} // namespace

NotificationServer::NotificationServer(QObject *parent) : QObject(parent) {}

bool NotificationServer::registerOnSessionBus()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning("notifications: no session bus");
        return false;
    }
    if (!bus.registerObject(objectPath, this, QDBusConnection::ExportScriptableContents)) {
        qWarning("notifications: cannot register %s", qPrintable(objectPath));
        return false;
    }
    if (!bus.registerService(serviceName)) {
        qWarning("notifications: %s is taken (%s)", qPrintable(serviceName),
                 qPrintable(bus.lastError().message()));
        bus.unregisterObject(objectPath);
        return false;
    }
    return true;
}

void NotificationServer::setHandlers(ReceivedHandler received, ClosedHandler closed)
{
    m_received = std::move(received);
    m_closed = std::move(closed);
}

void NotificationServer::notifyClosed(uint id, CloseReason reason)
{
    emit NotificationClosed(id, reason);
}

void NotificationServer::notifyActionInvoked(uint id, const QString &actionKey)
{
    emit ActionInvoked(id, actionKey);
}

QStringList NotificationServer::GetCapabilities() const
{
    return {QStringLiteral("actions"), QStringLiteral("body"), QStringLiteral("persistence")};
}

uint NotificationServer::Notify(const QString &appName, uint replacesId, const QString &appIcon,
                                const QString &summary, const QString &body,
                                const QStringList &actions, const QVariantMap &hints,
                                int expireTimeout)
{
    Notification n;
    n.id = replacesId ? replacesId : ++m_lastId;
    n.appName = appName;
    n.desktopEntry = hints.value(QStringLiteral("desktop-entry")).toString();
    if (!n.desktopEntry.isEmpty() && !n.desktopEntry.endsWith(QLatin1String(".desktop")))
        n.desktopEntry += QLatin1String(".desktop");
    n.iconPath = resolveIcon(hints.value(QStringLiteral("image-path")).toString());
    if (n.iconPath.isEmpty())
        n.iconPath = resolveIcon(appIcon);
    n.summary = summary;
    n.body = body;
    n.actions = actions;
    n.urgency = qBound(int(Notification::Low),
                       hints.value(QStringLiteral("urgency"), int(Notification::Normal)).toInt(),
                       int(Notification::Critical));
    n.transient = hints.value(QStringLiteral("transient")).toBool();
    n.resident = hints.value(QStringLiteral("resident")).toBool();
    n.timeout = expireTimeout;
    n.time = QDateTime::currentDateTime();
    if (m_received)
        m_received(n);
    return n.id;
}

void NotificationServer::CloseNotification(uint id)
{
    if (m_closed)
        m_closed(id);
}

QString NotificationServer::GetServerInformation(QString &vendor, QString &version,
                                                 QString &specVersion) const
{
    vendor = QStringLiteral("Apollo OS");
    version = QCoreApplication::applicationVersion();
    specVersion = QStringLiteral("1.2");
    return QStringLiteral("apollo-shell");
}

} // namespace ginna
