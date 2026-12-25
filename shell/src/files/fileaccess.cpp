// SPDX-License-Identifier: GPL-2.0-only
#include "files/fileaccess.h"

#include "system/developeroptions.h"

#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>

namespace ginna::files {

QString homePath()
{
    return QDir::homePath();
}

QString rootPath()
{
    return DeveloperOptions::instance()->systemFiles() ? QStringLiteral("/") : homePath();
}

bool isAllowed(const QString &path)
{
    if (path.isEmpty())
        return false;
    if (DeveloperOptions::instance()->systemFiles())
        return true;
    QFileInfo info(path);
    // a path that does not exist yet (a new name): judge its folder
    QString resolved = info.exists() ? info.canonicalFilePath()
                                     : QFileInfo(info.absolutePath()).canonicalFilePath();
    if (resolved.isEmpty())
        return false;
    const QString home = QFileInfo(homePath()).canonicalFilePath();
    return resolved == home || resolved.startsWith(home + QLatin1Char('/'));
}

QString kindOf(const QString &path, bool isDir)
{
    if (isDir)
        return QStringLiteral("folder");
    static const QMimeDatabase mimes;
    const QMimeType mime = mimes.mimeTypeForFile(path, QMimeDatabase::MatchExtension);
    const QString name = mime.name();
    if (name.startsWith(QLatin1String("image/")))
        return QStringLiteral("image");
    if (name.startsWith(QLatin1String("video/")))
        return QStringLiteral("video");
    if (name.startsWith(QLatin1String("audio/")))
        return QStringLiteral("audio");
    if (mime.inherits(QStringLiteral("text/plain")))
        return QStringLiteral("text");
    if (mime.inherits(QStringLiteral("application/zip"))
        || mime.inherits(QStringLiteral("application/x-tar"))
        || name.contains(QLatin1String("compressed")) || name.contains(QLatin1String("archive")))
        return QStringLiteral("archive");
    return QStringLiteral("file");
}

} // namespace ginna::files
