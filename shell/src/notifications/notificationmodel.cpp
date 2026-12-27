// SPDX-License-Identifier: GPL-2.0-only
#include "notifications/notificationmodel.h"

#include <algorithm>

namespace ginna {

NotificationModel::NotificationModel(QObject *parent) : QAbstractListModel(parent)
{
    m_server.setHandlers([this](const Notification &n) { add(n); },
                         [this](uint id) { remove(id, NotificationServer::ClosedByApp); });
    connect(this, &NotificationModel::countChanged, this, &NotificationModel::appsChanged);
    connect(this, &QAbstractItemModel::dataChanged, this, &NotificationModel::appsChanged);
    m_server.registerOnSessionBus();
}

int NotificationModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant NotificationModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= count())
        return {};
    const Notification &n = m_items.at(index.row());
    switch (role) {
    case IdRole: return n.id;
    case AppNameRole: return n.appName;
    case DesktopEntryRole: return n.desktopEntry;
    case IconRole: return n.iconPath.isEmpty() ? QString() : QStringLiteral("file://") + n.iconPath;
    case SummaryRole: return n.summary;
    case BodyRole: return n.body;
    case ActionsRole: return n.actions;
    case UrgencyRole: return n.urgency;
    case TimeRole: return n.time;
    }
    return {};
}

QHash<int, QByteArray> NotificationModel::roleNames() const
{
    return {
        {IdRole, "notificationId"}, {AppNameRole, "appName"}, {DesktopEntryRole, "desktopEntry"},
        {IconRole, "icon"},         {SummaryRole, "summary"}, {BodyRole, "body"},
        {ActionsRole, "actions"},   {UrgencyRole, "urgency"}, {TimeRole, "time"},
    };
}

QVariantList NotificationModel::apps() const
{
    // groups are contiguous (add() keeps them so)
    QVariantList result;
    QString group;
    for (const Notification &n : m_items) {
        if (!result.isEmpty() && groupOf(n) == group) {
            QVariantMap last = result.takeLast().toMap();
            last[QStringLiteral("count")] = last.value(QStringLiteral("count")).toInt() + 1;
            result.append(last);
            continue;
        }
        group = groupOf(n);
        result.append(QVariantMap{
            {QStringLiteral("appName"), n.appName},
            {QStringLiteral("desktopEntry"), n.desktopEntry},
            {QStringLiteral("icon"),
             n.iconPath.isEmpty() ? QString() : QStringLiteral("file://") + n.iconPath},
            {QStringLiteral("count"), 1},
            // the group's newest, which is its first (Start's live tiles)
            {QStringLiteral("summary"), n.summary},
            {QStringLiteral("body"), n.body},
        });
    }
    return result;
}

void NotificationModel::dismiss(uint id)
{
    remove(id, NotificationServer::Dismissed);
}

void NotificationModel::invokeAction(uint id, const QString &actionKey)
{
    const int row = rowOf(id);
    if (row < 0)
        return;
    m_server.notifyActionInvoked(id, actionKey);
    if (!m_items.at(row).resident)
        remove(id, NotificationServer::Dismissed);
}

void NotificationModel::toastFinished(uint id)
{
    const int row = rowOf(id);
    if (row >= 0 && m_items.at(row).transient)
        remove(id, NotificationServer::Expired);
}

void NotificationModel::clear()
{
    while (!m_items.isEmpty())
        remove(m_items.constFirst().id, NotificationServer::Dismissed);
}

void NotificationModel::add(const Notification &notification)
{
    const int row = rowOf(notification.id);
    if (row >= 0) {
        // a new version of one we have (replaces_id): update it in place, no new toast
        m_items[row] = notification;
        emit dataChanged(index(row), index(row));
        return;
    }
    // on top of its app's group, and that group to the top of the list
    const QString group = groupOf(notification);
    int first = 0;
    while (first < count() && groupOf(m_items.at(first)) != group)
        first++;
    if (first == count())
        first = 0;
    beginInsertRows({}, first, first);
    m_items.insert(first, notification);
    endInsertRows();
    if (first > 0) {
        int last = first;
        while (last + 1 < count() && groupOf(m_items.at(last + 1)) == group)
            last++;
        beginMoveRows({}, first, last, {}, 0);
        std::rotate(m_items.begin(), m_items.begin() + first, m_items.begin() + last + 1);
        endMoveRows();
    }
    emit countChanged();
    emit posted(toMap(notification));
}

void NotificationModel::remove(uint id, NotificationServer::CloseReason reason)
{
    const int row = rowOf(id);
    if (row < 0)
        return;
    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
    m_server.notifyClosed(id, reason);
}

int NotificationModel::rowOf(uint id) const
{
    for (int i = 0; i < count(); i++) {
        if (m_items.at(i).id == id)
            return i;
    }
    return -1;
}

QString NotificationModel::groupOf(const Notification &n)
{
    return n.desktopEntry.isEmpty() ? n.appName : n.desktopEntry;
}

QVariantMap NotificationModel::toMap(const Notification &n)
{
    return {
        {QStringLiteral("id"), n.id},
        {QStringLiteral("appName"), n.appName},
        {QStringLiteral("desktopEntry"), n.desktopEntry},
        {QStringLiteral("icon"),
         n.iconPath.isEmpty() ? QString() : QStringLiteral("file://") + n.iconPath},
        {QStringLiteral("summary"), n.summary},
        {QStringLiteral("body"), n.body},
        {QStringLiteral("actions"), n.actions},
        {QStringLiteral("urgency"), n.urgency},
        {QStringLiteral("timeout"), n.timeout},
    };
}

} // namespace ginna
