// SPDX-License-Identifier: GPL-2.0-only
#include "apps/appmodel.h"

#include "apps/builtinapps.h"
#include "system/developeroptions.h"

#include <QDir>
#include <QDirIterator>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace ginna {

namespace {

QString iconUrl(const QString &path)
{
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

} // namespace

AppModel::AppModel(QObject *parent) : QAbstractListModel(parent)
{
    // the Terminal and terminal apps come and go with Settings > For developers > Terminal
    connect(DeveloperOptions::instance(), &DeveloperOptions::terminalChanged, this,
            &AppModel::reload);
    reload();
}

int AppModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_apps.size());
}

QVariant AppModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_apps.size())
        return {};
    const DesktopEntry &app = m_apps.at(index.row());
    switch (role) {
    case IdRole:
        return app.id;
    case NameRole:
        return app.name;
    case ExecRole:
        return app.exec;
    case IconRole:
        return iconUrl(app.iconPath);
    case TerminalRole:
        return app.terminal;
    }
    return {};
}

QHash<int, QByteArray> AppModel::roleNames() const
{
    return {{IdRole, "appId"},
            {NameRole, "name"},
            {ExecRole, "exec"},
            {IconRole, "icon"},
            {TerminalRole, "terminal"}};
}

QVariantMap AppModel::toMap(const DesktopEntry &entry)
{
    return {{QStringLiteral("appId"), entry.id},
            {QStringLiteral("name"), entry.name},
            {QStringLiteral("exec"), entry.exec},
            {QStringLiteral("icon"), iconUrl(entry.iconPath)},
            {QStringLiteral("terminal"), entry.terminal}};
}

QVariantMap AppModel::get(const QString &appId) const
{
    const auto it = std::find_if(m_apps.cbegin(), m_apps.cend(),
                                 [&](const DesktopEntry &e) { return e.id == appId; });
    return it == m_apps.cend() ? QVariantMap() : toMap(*it);
}

QString AppModel::idAt(int row) const
{
    return row >= 0 && row < m_apps.size() ? m_apps.at(row).id : QString();
}

void AppModel::reload()
{
    beginResetModel();
    m_apps.clear();

    const bool terminal = DeveloperOptions::instance()->terminal();
    for (DesktopEntry &entry : builtinApps()) {
        if (terminal || entry.id != QLatin1String(terminalAppId))
            m_apps.append(std::move(entry));
    }

    // earlier dirs (the user's) override later ones (the system's)
    QSet<QString> seen;
    const QStringList dirs =
        QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &dir : dirs) {
        QDirIterator it(dir, {QStringLiteral("*.desktop")}, QDir::Files,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QString id = QDir(dir).relativeFilePath(path);
            id.replace(QLatin1Char('/'), QLatin1Char('-'));
            if (seen.contains(id))
                continue;
            seen.insert(id);
            auto entry = DesktopEntry::load(path, id);
            if (entry && (terminal || !entry->terminal))
                m_apps.append(std::move(*entry));
        }
    }
    std::sort(m_apps.begin(), m_apps.end(), [](const DesktopEntry &a, const DesktopEntry &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });

    endResetModel();
    emit countChanged();
}

} // namespace ginna
