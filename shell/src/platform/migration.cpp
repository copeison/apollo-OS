// SPDX-License-Identifier: GPL-2.0-only
#include "platform/migration.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace ginna::platform {

namespace {

// old into new, unless new is there already; true if it moved
bool moveFolder(const QString &from, const QString &to)
{
    if (!QFileInfo::exists(from) || QFileInfo::exists(to))
        return false;
    QDir().mkpath(QFileInfo(to).absolutePath());
    if (!QDir().rename(from, to)) {
        qWarning("migration: could not move %s to %s", qPrintable(from), qPrintable(to));
        return false;
    }
    qInfo("migration: moved %s to %s", qPrintable(from), qPrintable(to));
    // the old organization folder, if that left it empty
    QDir().rmdir(QFileInfo(from).absolutePath());
    return true;
}

void rewrite(const QString &path, const QByteArray &from, const QByteArray &to)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    QByteArray data = file.readAll();
    file.close();
    if (!data.contains(from))
        return;
    data.replace(from, to);
    const QFile::Permissions permissions = file.permissions();
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(data);
        file.close();
        file.setPermissions(permissions);
    }
}

} // namespace

void migrateFromGinna()
{
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);

    const QString oldData = data + QStringLiteral("/ginna/ginna-shell");
    const QString newData = data + QStringLiteral("/apollo/apollo-shell");
    const QString newConfig = config + QStringLiteral("/apollo");

    if (moveFolder(config + QStringLiteral("/ginna"), newConfig)) {
        QFile::rename(newConfig + QStringLiteral("/ginna-shell.conf"),
                      newConfig + QStringLiteral("/apollo-shell.conf"));
    }
    const bool dataMoved = moveFolder(oldData, newData);
    moveFolder(cache + QStringLiteral("/ginna/ginna-shell"), cache + QStringLiteral("/apollo/apollo-shell"));

    if (!dataMoved)
        return;
    // saved paths into the data folder
    const QByteArray from = oldData.toUtf8();
    const QByteArray to = newData.toUtf8();
    rewrite(newConfig + QStringLiteral("/apollo-shell.conf"), from, to);
    QDirIterator it(newData, {QStringLiteral("*.json")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
        rewrite(it.next(), from, to);
}

} // namespace ginna::platform
