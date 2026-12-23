// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "apps/desktopentry.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The installed applications (.desktop files in the XDG data dirs), sorted by name.
// QML: the AppModel singleton (import Ginna.Shell).
class AppModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role { IdRole = Qt::UserRole + 1, NameRole, ExecRole, IconRole, TerminalRole };
    Q_ENUM(Role)

    explicit AppModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_apps.size()); }

    // one app as a JS object { appId, name, exec, icon, terminal }; empty if unknown
    Q_INVOKABLE QVariantMap get(const QString &appId) const;
    // desktop file id of row `row`
    Q_INVOKABLE QString idAt(int row) const;
    Q_INVOKABLE void reload();

signals:
    void countChanged();

private:
    static QVariantMap toMap(const DesktopEntry &entry);

    QList<DesktopEntry> m_apps;
};

} // namespace ginna
