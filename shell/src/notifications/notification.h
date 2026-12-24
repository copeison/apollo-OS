// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>

namespace ginna {

// One notification as an app sent it (org.freedesktop.Notifications.Notify), with the hints the
// shell uses already picked out.
struct Notification
{
    enum Urgency { Low = 0, Normal = 1, Critical = 2 };

    uint id = 0;
    QString appName;      // app_name
    QString desktopEntry; // hint "desktop-entry", as a desktop file id ("foot.desktop")
    QString iconPath;     // app_icon or hint "image-path", resolved to a file; may be empty
    QString summary;
    QString body;         // plain text: the server does not advertise body-markup
    QStringList actions;  // key, label, key, label, ...; "default" is the tap on the notification
    int urgency = Normal;
    bool transient = false; // hint "transient": not kept in the action center
    bool resident = false;  // hint "resident": not closed when an action is invoked
    int timeout = -1;       // expire_timeout in ms: -1 the shell decides, 0 never
    QDateTime time;
};

} // namespace ginna
