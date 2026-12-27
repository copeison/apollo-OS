// SPDX-License-Identifier: GPL-2.0-only
#include "music/musicscanner.h"

#include "music/tagreader.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QUrl>

namespace ginna::musicscanner {

namespace {

// pictures beside the files that are the album's cover
const QStringList coverNames = {
    QStringLiteral("cover"), QStringLiteral("folder"), QStringLiteral("front"),
    QStringLiteral("album"), QStringLiteral("albumart"),
};

QString folderCover(const QString &dir)
{
    const QFileInfoList files = QDir(dir).entryInfoList(
        {QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"),
         QStringLiteral("*.JPG"), QStringLiteral("*.JPEG"), QStringLiteral("*.PNG")},
        QDir::Files);
    for (const QString &name : coverNames) {
        for (const QFileInfo &f : files) {
            if (f.completeBaseName().compare(name, Qt::CaseInsensitive) == 0)
                return f.absoluteFilePath();
        }
    }
    return {};
}

// the album's art: a picture beside the file, else the file's own (saved to artFolder)
QString findArt(const Track &t, const QString &artFolder)
{
    const QString cover = folderCover(QFileInfo(t.path).absolutePath());
    if (!cover.isEmpty())
        return QUrl::fromLocalFile(cover).toString();

    const QByteArray hash =
        QCryptographicHash::hash(t.albumKey().toUtf8(), QCryptographicHash::Sha1).toHex();
    for (const char *suffix : {".jpg", ".png"}) {
        const QString saved = artFolder + QLatin1Char('/') + QString::fromLatin1(hash + suffix);
        if (QFileInfo::exists(saved) && QFileInfo(saved).lastModified().toMSecsSinceEpoch() >= t.modified)
            return QUrl::fromLocalFile(saved).toString();
    }
    const tagreader::Picture picture = tagreader::picture(t.path);
    if (picture.data.isEmpty())
        return {};
    QDir().mkpath(artFolder);
    const bool png = picture.mimeType.contains(QLatin1String("png"), Qt::CaseInsensitive)
                     || picture.data.startsWith("\x89PNG");
    const QString saved = artFolder + QLatin1Char('/') + QString::fromLatin1(hash)
                          + (png ? QStringLiteral(".png") : QStringLiteral(".jpg"));
    QFile out(saved);
    if (!out.open(QIODevice::WriteOnly))
        return {};
    out.write(picture.data);
    return QUrl::fromLocalFile(saved).toString();
}

} // namespace

QList<Track> scan(const QString &root, const QHash<QString, Track> &cached,
                  const QString &artFolder)
{
    QList<Track> tracks;
    QHash<QString, QString> albumArt;   // album key -> art ("" when it has none)
    QDirIterator it(root, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QFileInfo info = it.fileInfo();
        if (!tagreader::musicSuffixes().contains(info.suffix().toLower()))
            continue;
        const qint64 modified = info.lastModified().toMSecsSinceEpoch();
        Track t;
        const auto old = cached.constFind(path);
        if (old != cached.constEnd() && old->modified == modified) {
            t = *old;
        } else if (auto read = tagreader::read(path)) {
            t = std::move(*read);
            t.art.clear();
        } else {
            continue;
        }
        t.url = QUrl::fromLocalFile(path).toString();

        // one look for art per album (the first song's), given to the rest
        const QString key = t.albumKey();
        auto art = albumArt.find(key);
        if (art == albumArt.end()) {
            const QString found = !t.art.isEmpty() ? t.art : findArt(t, artFolder);
            art = albumArt.insert(key, found);
        }
        t.art = *art;
        tracks.append(std::move(t));
    }
    return tracks;
}

Track scanFile(const QString &path, const QString &artFolder)
{
    auto read = tagreader::read(path);
    if (!read)
        return {};
    Track t = std::move(*read);
    t.url = QUrl::fromLocalFile(path).toString();
    t.art = findArt(t, artFolder);
    return t;
}

} // namespace ginna::musicscanner
