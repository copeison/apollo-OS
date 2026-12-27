// SPDX-License-Identifier: GPL-2.0-only
#include "music/musiclibrary.h"

#include "music/musicscanner.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QUuid>

#include <algorithm>

namespace ginna {

namespace {

QString dataFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/music");
}
QString cachePath() { return dataFolder() + QStringLiteral("/library.json"); }
QString playlistsPath() { return dataFolder() + QStringLiteral("/playlists.json"); }
QString artFolder() { return dataFolder() + QStringLiteral("/art"); }

bool lessName(const QString &a, const QString &b)
{
    return QString::localeAwareCompare(a.toLower(), b.toLower()) < 0;
}

// album order: disc, track, then title
bool lessInAlbum(const Track &a, const Track &b)
{
    if (a.disc != b.disc)
        return a.disc < b.disc;
    if (a.track != b.track)
        return a.track < b.track;
    return lessName(a.title, b.title);
}

QString displayArtist(const QString &name)
{
    return name.isEmpty() ? QStringLiteral("Unknown artist") : name;
}
QString displayAlbum(const QString &name)
{
    return name.isEmpty() ? QStringLiteral("Unknown album") : name;
}

} // namespace

MusicLibrary::MusicLibrary(QObject *parent) : QObject(parent)
{
    loadCache();
    loadPlaylists();
    rescan();
}

MusicLibrary *MusicLibrary::instance()
{
    static MusicLibrary *library = new MusicLibrary;
    return library;
}

MusicLibrary *MusicLibrary::create(QQmlEngine *, QJSEngine *)
{
    MusicLibrary *library = instance();
    QJSEngine::setObjectOwnership(library, QJSEngine::CppOwnership);
    return library;
}

QString MusicLibrary::musicFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
}

// ---- scanning ----

void MusicLibrary::rescan()
{
    if (m_scanning) {
        m_rescanAgain = true;
        return;
    }
    m_scanning = true;
    emit scanningChanged();

    QHash<QString, Track> cached;
    for (const Track &t : std::as_const(m_tracks))
        cached.insert(t.path, t);
    const QString root = musicFolder();
    const QString art = artFolder();
    QDir().mkpath(root);

    QThread *thread = QThread::create([this, root, cached, art] {
        QList<Track> tracks = musicscanner::scan(root, cached, art);
        QMetaObject::invokeMethod(this, [this, tracks = std::move(tracks)] {
            scanFinished(tracks);
        }, Qt::QueuedConnection);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start(QThread::LowPriority);
}

void MusicLibrary::scanFinished(const QList<Track> &tracks)
{
    m_tracks = tracks;
    rebuildIndex();
    saveCache();
    m_scanning = false;
    emit scanningChanged();
    if (std::exchange(m_rescanAgain, false))
        rescan();
}

void MusicLibrary::addFile(const QString &path)
{
    Track t = musicscanner::scanFile(path, artFolder());
    if (t.path.isEmpty())
        return;
    const auto it = m_byPath.constFind(path);
    if (it != m_byPath.constEnd())
        m_tracks[*it] = std::move(t);
    else
        m_tracks.append(std::move(t));
    rebuildIndex();
    saveCache();
}

void MusicLibrary::forgetFile(const QString &path)
{
    const auto it = m_byPath.constFind(path);
    if (it == m_byPath.constEnd())
        return;
    m_tracks.removeAt(*it);
    rebuildIndex();
    saveCache();
}

void MusicLibrary::rebuildIndex()
{
    std::sort(m_tracks.begin(), m_tracks.end(),
              [](const Track &a, const Track &b) { return lessName(a.title, b.title); });
    m_byPath.clear();
    for (int i = 0; i < m_tracks.size(); ++i)
        m_byPath.insert(m_tracks.at(i).path, i);
    ++m_revision;
    emit changed();
}

void MusicLibrary::loadCache()
{
    QFile file(cachePath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
    for (const QJsonValue &v : array) {
        Track t = Track::fromMap(v.toObject().toVariantMap());
        if (!t.path.isEmpty())
            m_tracks.append(std::move(t));
    }
    rebuildIndex();
}

void MusicLibrary::saveCache() const
{
    QDir().mkpath(dataFolder());
    QJsonArray array;
    for (const Track &t : m_tracks)
        array.append(QJsonObject::fromVariantMap(t.toMap()));
    QSaveFile file(cachePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(array).toJson(QJsonDocument::Compact));
    file.commit();
}

// ---- lists ----

QVariantList MusicLibrary::toList(const QList<int> &rows) const
{
    QVariantList list;
    list.reserve(rows.size());
    for (int row : rows)
        list.append(m_tracks.at(row).toMap());
    return list;
}

QVariantList MusicLibrary::artists() const
{
    struct Info
    {
        QString name;
        QSet<QString> albums;
        int songs = 0;
        QString art;
    };
    QHash<QString, Info> byName;
    for (const Track &t : m_tracks) {
        const QString name = displayArtist(t.listedArtist());
        Info &info = byName[name.toLower()];
        info.name = name;
        info.albums.insert(t.albumKey());
        ++info.songs;
        if (info.art.isEmpty())
            info.art = t.art;
    }
    QList<Info> infos = byName.values();
    std::sort(infos.begin(), infos.end(),
              [](const Info &a, const Info &b) { return lessName(a.name, b.name); });
    QVariantList list;
    for (const Info &i : infos) {
        list.append(QVariantMap{{QStringLiteral("name"), i.name},
                                {QStringLiteral("albums"), int(i.albums.size())},
                                {QStringLiteral("songs"), i.songs},
                                {QStringLiteral("art"), i.art}});
    }
    return list;
}

QVariantList MusicLibrary::albums(const QString &artist) const
{
    struct Info
    {
        QString key, title, artist, art;
        int year = 0;
        int songs = 0;
    };
    QHash<QString, Info> byKey;
    QList<QString> order;
    for (const Track &t : m_tracks) {
        const QString listed = displayArtist(t.listedArtist());
        if (!artist.isEmpty() && listed.compare(artist, Qt::CaseInsensitive) != 0)
            continue;
        const QString key = t.albumKey();
        auto it = byKey.find(key);
        if (it == byKey.end()) {
            it = byKey.insert(key, Info{key, displayAlbum(t.album), listed, t.art, t.year, 0});
            order.append(key);
        }
        ++it->songs;
        if (it->art.isEmpty())
            it->art = t.art;
        if (!it->year)
            it->year = t.year;
    }
    QList<Info> infos;
    for (const QString &k : order)
        infos.append(byKey.value(k));
    if (artist.isEmpty()) {
        std::sort(infos.begin(), infos.end(),
                  [](const Info &a, const Info &b) { return lessName(a.title, b.title); });
    } else {
        std::sort(infos.begin(), infos.end(), [](const Info &a, const Info &b) {
            if (a.year != b.year)
                return a.year > b.year;
            return lessName(a.title, b.title);
        });
    }
    QVariantList list;
    for (const Info &i : infos) {
        list.append(QVariantMap{{QStringLiteral("key"), i.key},
                                {QStringLiteral("title"), i.title},
                                {QStringLiteral("artist"), i.artist},
                                {QStringLiteral("year"), i.year},
                                {QStringLiteral("art"), i.art},
                                {QStringLiteral("songs"), i.songs}});
    }
    return list;
}

QVariantList MusicLibrary::songs() const
{
    QVariantList list;
    list.reserve(m_tracks.size());
    for (const Track &t : m_tracks)
        list.append(t.toMap());
    return list;
}

QVariantList MusicLibrary::albumSongs(const QString &albumKey) const
{
    QList<Track> found;
    for (const Track &t : m_tracks) {
        if (t.albumKey() == albumKey)
            found.append(t);
    }
    std::sort(found.begin(), found.end(), lessInAlbum);
    QVariantList list;
    for (const Track &t : found)
        list.append(t.toMap());
    return list;
}

QVariantList MusicLibrary::artistSongs(const QString &artist) const
{
    QList<Track> found;
    for (const Track &t : m_tracks) {
        if (displayArtist(t.listedArtist()).compare(artist, Qt::CaseInsensitive) == 0)
            found.append(t);
    }
    std::sort(found.begin(), found.end(), [](const Track &a, const Track &b) {
        if (a.year != b.year)
            return a.year > b.year;
        if (a.album != b.album)
            return lessName(a.album, b.album);
        return lessInAlbum(a, b);
    });
    QVariantList list;
    for (const Track &t : found)
        list.append(t.toMap());
    return list;
}

QVariantMap MusicLibrary::song(const QString &path) const
{
    const auto it = m_byPath.constFind(path);
    return it == m_byPath.constEnd() ? QVariantMap() : m_tracks.at(*it).toMap();
}

QVariantMap MusicLibrary::search(const QString &text) const
{
    const QString needle = text.trimmed();
    if (needle.isEmpty())
        return {};
    QList<int> rows;
    for (int i = 0; i < m_tracks.size(); ++i) {
        const Track &t = m_tracks.at(i);
        if (t.title.contains(needle, Qt::CaseInsensitive))
            rows.append(i);
    }
    QVariantList albumList;
    for (const QVariant &a : albums()) {
        if (a.toMap().value(QStringLiteral("title")).toString().contains(needle, Qt::CaseInsensitive))
            albumList.append(a);
    }
    QVariantList artistList;
    for (const QVariant &a : artists()) {
        if (a.toMap().value(QStringLiteral("name")).toString().contains(needle, Qt::CaseInsensitive))
            artistList.append(a);
    }
    return {{QStringLiteral("songs"), toList(rows)},
            {QStringLiteral("albums"), albumList},
            {QStringLiteral("artists"), artistList}};
}

// ---- playlists ----

void MusicLibrary::loadPlaylists()
{
    QFile file(playlistsPath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
    for (const QJsonValue &v : array) {
        const QJsonObject o = v.toObject();
        Playlist p;
        p.id = o.value(QStringLiteral("id")).toString();
        p.name = o.value(QStringLiteral("name")).toString();
        p.source = o.value(QStringLiteral("source")).toString(QStringLiteral("local"));
        p.remoteId = o.value(QStringLiteral("remoteId")).toString();
        for (const QJsonValue &path : o.value(QStringLiteral("paths")).toArray())
            p.paths.append(path.toString());
        if (!p.id.isEmpty())
            m_playlists.append(p);
    }
}

void MusicLibrary::savePlaylists() const
{
    QDir().mkpath(dataFolder());
    QJsonArray array;
    for (const Playlist &p : m_playlists) {
        array.append(QJsonObject{{QStringLiteral("id"), p.id},
                                 {QStringLiteral("name"), p.name},
                                 {QStringLiteral("source"), p.source},
                                 {QStringLiteral("remoteId"), p.remoteId},
                                 {QStringLiteral("paths"), QJsonArray::fromStringList(p.paths)}});
    }
    QSaveFile file(playlistsPath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(array).toJson());
    file.commit();
}

MusicLibrary::Playlist *MusicLibrary::findPlaylist(const QString &id)
{
    for (Playlist &p : m_playlists) {
        if (p.id == id)
            return &p;
    }
    return nullptr;
}

QVariantMap MusicLibrary::playlistMap(const Playlist &p) const
{
    QString art;
    for (const QString &path : p.paths) {
        const auto it = m_byPath.constFind(path);
        if (it != m_byPath.constEnd() && !m_tracks.at(*it).art.isEmpty()) {
            art = m_tracks.at(*it).art;
            break;
        }
    }
    return {{QStringLiteral("id"), p.id},
            {QStringLiteral("name"), p.name},
            {QStringLiteral("source"), p.source},
            {QStringLiteral("remoteId"), p.remoteId},
            {QStringLiteral("songs"), int(p.paths.size())},
            {QStringLiteral("art"), art}};
}

QVariantList MusicLibrary::playlists() const
{
    QList<Playlist> sorted = m_playlists;
    std::sort(sorted.begin(), sorted.end(),
              [](const Playlist &a, const Playlist &b) { return lessName(a.name, b.name); });
    QVariantList list;
    for (const Playlist &p : sorted)
        list.append(playlistMap(p));
    return list;
}

QVariantList MusicLibrary::playlistSongs(const QString &id) const
{
    QVariantList list;
    for (const Playlist &p : m_playlists) {
        if (p.id != id)
            continue;
        for (const QString &path : p.paths) {
            const auto it = m_byPath.constFind(path);
            if (it != m_byPath.constEnd())
                list.append(m_tracks.at(*it).toMap());
        }
    }
    return list;
}

QString MusicLibrary::createPlaylist(const QString &name, const QStringList &paths)
{
    Playlist p;
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    p.name = name.trimmed().isEmpty() ? QStringLiteral("Playlist") : name.trimmed();
    p.source = QStringLiteral("local");
    p.paths = paths;
    m_playlists.append(p);
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
    return p.id;
}

void MusicLibrary::addToPlaylist(const QString &id, const QStringList &paths)
{
    Playlist *p = findPlaylist(id);
    if (!p)
        return;
    p->paths.append(paths);
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

void MusicLibrary::removeFromPlaylist(const QString &id, int index)
{
    Playlist *p = findPlaylist(id);
    if (!p || index < 0 || index >= p->paths.size())
        return;
    p->paths.removeAt(index);
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

void MusicLibrary::removeManyFromPlaylist(const QString &id, const QList<int> &indexes)
{
    Playlist *p = findPlaylist(id);
    if (!p)
        return;
    QList<int> sorted = indexes;
    std::sort(sorted.begin(), sorted.end(), std::greater<int>());
    for (int i : sorted) {
        if (i >= 0 && i < p->paths.size())
            p->paths.removeAt(i);
    }
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

void MusicLibrary::movePlaylistItem(const QString &id, int from, int to)
{
    Playlist *p = findPlaylist(id);
    if (!p || from < 0 || from >= p->paths.size() || to < 0 || to >= p->paths.size() || from == to)
        return;
    p->paths.move(from, to);
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

void MusicLibrary::renamePlaylist(const QString &id, const QString &name)
{
    Playlist *p = findPlaylist(id);
    if (!p || name.trimmed().isEmpty())
        return;
    p->name = name.trimmed();
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

void MusicLibrary::deletePlaylist(const QString &id)
{
    m_playlists.erase(std::remove_if(m_playlists.begin(), m_playlists.end(),
                                     [&](const Playlist &p) { return p.id == id; }),
                      m_playlists.end());
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

void MusicLibrary::saveRemotePlaylist(const QString &remoteId, const QString &name,
                                      const QStringList &paths)
{
    Playlist *p = nullptr;
    for (Playlist &existing : m_playlists) {
        if (existing.source == QLatin1String("jellyfin") && existing.remoteId == remoteId)
            p = &existing;
    }
    if (!p) {
        Playlist made;
        made.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        made.source = QStringLiteral("jellyfin");
        made.remoteId = remoteId;
        m_playlists.append(made);
        p = &m_playlists.last();
    }
    p->name = name;
    p->paths = paths;
    savePlaylists();
    ++m_playlistRevision;
    emit playlistsChanged();
}

} // namespace ginna
