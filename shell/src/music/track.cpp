// SPDX-License-Identifier: GPL-2.0-only
#include "music/track.h"

namespace ginna {

QString albumKeyFor(const QString &artist, const QString &album)
{
    return artist.toLower() + QLatin1Char('\x1f') + album.toLower();
}

QString Track::albumKey() const
{
    return albumKeyFor(listedArtist(), album);
}

QVariantMap Track::toMap() const
{
    return {
        {QStringLiteral("key"), key()},
        {QStringLiteral("source"), source},
        {QStringLiteral("path"), path},
        {QStringLiteral("itemId"), itemId},
        {QStringLiteral("albumId"), albumId},
        {QStringLiteral("artistId"), artistId},
        {QStringLiteral("title"), title},
        {QStringLiteral("artist"), artist},
        {QStringLiteral("albumArtist"), albumArtist},
        {QStringLiteral("album"), album},
        {QStringLiteral("albumKey"), albumKey()},
        {QStringLiteral("track"), track},
        {QStringLiteral("disc"), disc},
        {QStringLiteral("year"), year},
        {QStringLiteral("duration"), duration},
        {QStringLiteral("art"), art},
        {QStringLiteral("url"), url},
        {QStringLiteral("modified"), modified},
    };
}

Track Track::fromMap(const QVariantMap &map)
{
    Track t;
    t.source = map.value(QStringLiteral("source"), QStringLiteral("local")).toString();
    t.path = map.value(QStringLiteral("path")).toString();
    t.itemId = map.value(QStringLiteral("itemId")).toString();
    t.albumId = map.value(QStringLiteral("albumId")).toString();
    t.artistId = map.value(QStringLiteral("artistId")).toString();
    t.title = map.value(QStringLiteral("title")).toString();
    t.artist = map.value(QStringLiteral("artist")).toString();
    t.albumArtist = map.value(QStringLiteral("albumArtist")).toString();
    t.album = map.value(QStringLiteral("album")).toString();
    t.track = map.value(QStringLiteral("track")).toInt();
    t.disc = map.value(QStringLiteral("disc")).toInt();
    t.year = map.value(QStringLiteral("year")).toInt();
    t.duration = map.value(QStringLiteral("duration")).toLongLong();
    t.art = map.value(QStringLiteral("art")).toString();
    t.url = map.value(QStringLiteral("url")).toString();
    t.modified = map.value(QStringLiteral("modified")).toLongLong();
    return t;
}

} // namespace ginna
