// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The photos and videos the Photos app shows: the camera roll (~/Pictures/Camera Roll) and the
// rest of ~/Pictures. The QML lists the folders itself (FolderListModel); this gives it the
// folders, the videos' thumbnails and deleting.
class MediaLibrary : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Media)
    QML_SINGLETON
    Q_PROPERTY(QUrl cameraRoll READ cameraRoll CONSTANT)
    Q_PROPERTY(QUrl pictures READ pictures CONSTANT)
    // the files the Photos app lists
    Q_PROPERTY(QStringList nameFilters READ nameFilters CONSTANT)

public:
    explicit MediaLibrary(QObject *parent = nullptr);

    static QUrl cameraRoll();
    static QUrl pictures();
    static QStringList nameFilters();

    Q_INVOKABLE static bool isVideo(const QString &path);
    // what to show for a file in the grid: the file, or for a video its saved first frame
    // ("" when there is none)
    Q_INVOKABLE static QUrl thumbnail(const QString &path);
    // when it was taken, for the viewer: "Tuesday, December 24, 2026 6:10"
    Q_INVOKABLE static QString dateText(const QString &path);
    // the newest pictures in the camera roll and Pictures, newest first (a video by its saved
    // first frame), at most count of them: the Photos tile
    Q_INVOKABLE static QList<QUrl> recent(int count);
    // delete a photo or video (and a video's thumbnail)
    Q_INVOKABLE static bool remove(const QString &path);
};

} // namespace ginna
