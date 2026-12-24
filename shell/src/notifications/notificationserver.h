// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "notifications/notification.h"

#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include <functional>

namespace ginna {

// The org.freedesktop.Notifications service on the session bus (Desktop Notifications
// Specification 1.2): apps call Notify, the shell is told through the handlers it sets, and
// reports back with notifyClosed() and notifyActionInvoked(). Only the Q_SCRIPTABLE members are
// on the bus (the handlers are not signals: QtDBus would try to relay those too).
class NotificationServer : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    // why a notification went away (the NotificationClosed reason codes)
    enum CloseReason : uint { Expired = 1, Dismissed = 2, ClosedByApp = 3, Undefined = 4 };

    using ReceivedHandler = std::function<void(const Notification &)>;
    using ClosedHandler = std::function<void(uint id)>;

    explicit NotificationServer(QObject *parent = nullptr);

    // received: a new notification, or a new version of one (same id); closed: the app withdrew it
    void setHandlers(ReceivedHandler received, ClosedHandler closed);

    // take the service name; false (and a warning) if another notification daemon has it
    bool registerOnSessionBus();

    void notifyClosed(uint id, CloseReason reason);
    void notifyActionInvoked(uint id, const QString &actionKey);

    // ---- the D-Bus interface ----
    Q_SCRIPTABLE QStringList GetCapabilities() const;
    Q_SCRIPTABLE uint Notify(const QString &appName, uint replacesId, const QString &appIcon,
                             const QString &summary, const QString &body,
                             const QStringList &actions, const QVariantMap &hints,
                             int expireTimeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
    Q_SCRIPTABLE QString GetServerInformation(QString &vendor, QString &version,
                                              QString &specVersion) const;

signals:
    Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
    Q_SCRIPTABLE void ActionInvoked(uint id, const QString &actionKey);

private:
    uint m_lastId = 0;
    ReceivedHandler m_received;
    ClosedHandler m_closed;
};

} // namespace ginna
