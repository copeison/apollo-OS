// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QString>
#include <QVariantMap>

namespace ginna {

// One song, from the phone (~/Music) or a Jellyfin server. The QML gets it as a map (toMap):
//   { key, source ("local" | "jellyfin"), title, artist, albumArtist, album, albumKey, track,
//     disc, year, duration (ms), art (image URL), url (what the player plays), path (local file),
//     itemId / albumId / artistId (Jellyfin) }
struct Track
{
    QString source = QStringLiteral("local");
    QString path;           // local file ("" for a stream)
    QString itemId;         // Jellyfin item id
    QString albumId;        // Jellyfin album id
    QString artistId;       // Jellyfin album artist id
    QString title;
    QString artist;
    QString albumArtist;
    QString album;
    int track = 0;
    int disc = 0;
    int year = 0;
    qint64 duration = 0;    // ms
    QString art;            // image URL
    QString url;            // what the player plays
    qint64 modified = 0;    // the file's mtime (ms), for rescans

    // the album: its artist and title, as one key
    QString albumKey() const;
    QString key() const { return source == QLatin1String("jellyfin") ? itemId : path; }
    // the artist an album is listed under
    QString listedArtist() const { return albumArtist.isEmpty() ? artist : albumArtist; }

    QVariantMap toMap() const;
    static Track fromMap(const QVariantMap &map);
};

QString albumKeyFor(const QString &artist, const QString &album);

} // namespace ginna
