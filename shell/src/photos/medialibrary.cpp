// SPDX-License-Identifier: GPL-2.0-only
#include "photos/medialibrary.h"

#include "camera/cameracontroller.h"
#include "camera/videorecorder.h"

#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>

namespace ginna {

MediaLibrary::MediaLibrary(QObject *parent) : QObject(parent) {}

QUrl MediaLibrary::cameraRoll()
{
    return QUrl::fromLocalFile(CameraController::photoDirectory());
}

QUrl MediaLibrary::pictures()
{
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
}

QStringList MediaLibrary::nameFilters()
{
    return {QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"),
            QStringLiteral("*.JPG"), QStringLiteral("*.mp4")};
}

bool MediaLibrary::isVideo(const QString &path)
{
    return path.endsWith(QStringLiteral(".mp4"), Qt::CaseInsensitive);
}

QUrl MediaLibrary::thumbnail(const QString &path)
{
    if (!isVideo(path))
        return QUrl::fromLocalFile(path);
    const QString thumbnail = VideoRecorder::thumbnailPath(path);
    return QFileInfo::exists(thumbnail) ? QUrl::fromLocalFile(thumbnail) : QUrl();
}

QString MediaLibrary::dateText(const QString &path)
{
    const QDateTime time = QFileInfo(path).lastModified();
    if (!time.isValid())
        return {};
    const QLocale locale;
    return locale.toString(time.date(), QLocale::LongFormat) + QStringLiteral(" ")
        + locale.toString(time.time(), QLocale::ShortFormat);
}

bool MediaLibrary::remove(const QString &path)
{
    if (!QFile::remove(path)) {
        qWarning() << "photos: can't delete" << path;
        return false;
    }
    if (isVideo(path))
        QFile::remove(VideoRecorder::thumbnailPath(path));
    return true;
}

} // namespace ginna
