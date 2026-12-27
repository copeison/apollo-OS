// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "notifications/notification.h"
#include "notifications/notificationserver.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The notifications the action center lists, grouped by app, the app with the newest one first;
// runs the notification server.
// posted() asks the shell to show a toast. QML: the Notifications singleton (import Ginna.Shell).
class NotificationModel : public QAbstractListModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Notifications)
    QML_SINGLETON
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    // per app, in list order: [{ appName, desktopEntry, icon, count, summary, body }], summary
    // and body from its newest (the lock screen, Start's live tiles)
    Q_PROPERTY(QVariantList apps READ apps NOTIFY appsChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        AppNameRole,
        DesktopEntryRole,
        IconRole,
        SummaryRole,
        BodyRole,
        ActionsRole,
        UrgencyRole,
        TimeRole,
    };
    Q_ENUM(Role)

    explicit NotificationModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_items.size()); }
    QVariantList apps() const;

    // the user swiped it away
    Q_INVOKABLE void dismiss(uint id);
    // the user tapped it (actionKey "default") or one of its buttons
    Q_INVOKABLE void invokeAction(uint id, const QString &actionKey);
    // its toast is gone: transient ones are not kept
    Q_INVOKABLE void toastFinished(uint id);
    // clear all
    Q_INVOKABLE void clear();

signals:
    void countChanged();
    void appsChanged();
    // a new notification to show as a toast: { id, appName, desktopEntry, icon, summary, body,
    // actions, urgency, timeout }
    void posted(const QVariantMap &notification);

private:
    void add(const Notification &notification);
    void remove(uint id, NotificationServer::CloseReason reason);
    int rowOf(uint id) const;
    static QString groupOf(const Notification &notification);
    static QVariantMap toMap(const Notification &notification);

    NotificationServer m_server;
    QList<Notification> m_items;
};

} // namespace ginna
