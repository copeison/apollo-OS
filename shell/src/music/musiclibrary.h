// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "music/track.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace ginna {

// The music on the phone: every song under ~/Music (Jellyfin downloads included, in
// ~/Music/Jellyfin), read with TagLib in a worker thread and kept in a cache so a rescan only
// reads new and changed files; and the phone's playlists. QML: the MusicLibrary singleton.
// Lists are JS arrays of maps: songs are Track::toMap(); albums { key, title, artist, year, art,
// songs }; artists { name, albums, songs, art }; playlists { id, name, source, remoteId, songs,
// art }.
class MusicLibrary : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(int songCount READ songCount NOTIFY changed)
    // goes up whenever the songs change: bind lists to it
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(int playlistRevision READ playlistRevision NOTIFY playlistsChanged)
    Q_PROPERTY(QString musicFolder READ musicFolder CONSTANT)

public:
    static MusicLibrary *instance();
    static MusicLibrary *create(QQmlEngine *, QJSEngine *);

    bool scanning() const { return m_scanning; }
    int songCount() const { return int(m_tracks.size()); }
    int revision() const { return m_revision; }
    int playlistRevision() const { return m_playlistRevision; }
    static QString musicFolder();

    // look for new, changed and removed files
    Q_INVOKABLE void rescan();

    Q_INVOKABLE QVariantList artists() const;
    // every album, or one artist's (newest first)
    Q_INVOKABLE QVariantList albums(const QString &artist = QString()) const;
    // every song by title
    Q_INVOKABLE QVariantList songs() const;
    Q_INVOKABLE QVariantList albumSongs(const QString &albumKey) const;
    // an artist's songs, album by album
    Q_INVOKABLE QVariantList artistSongs(const QString &artist) const;
    // the song in a file ({} if it is not in the library)
    Q_INVOKABLE QVariantMap song(const QString &path) const;
    // songs, albums and artists whose names contain `text`: { songs, albums, artists }
    Q_INVOKABLE QVariantMap search(const QString &text) const;

    // ---- playlists ----
    Q_INVOKABLE QVariantList playlists() const;
    Q_INVOKABLE QVariantList playlistSongs(const QString &id) const;
    // a new playlist, with these files; its id
    Q_INVOKABLE QString createPlaylist(const QString &name, const QStringList &paths = {});
    Q_INVOKABLE void addToPlaylist(const QString &id, const QStringList &paths);
    Q_INVOKABLE void removeFromPlaylist(const QString &id, int index);
    // several at once (indexes into the playlist)
    Q_INVOKABLE void removeManyFromPlaylist(const QString &id, const QList<int> &indexes);
    // move the song at `from` to `to`
    Q_INVOKABLE void movePlaylistItem(const QString &id, int from, int to);
    Q_INVOKABLE void renamePlaylist(const QString &id, const QString &name);
    Q_INVOKABLE void deletePlaylist(const QString &id);
    // a Jellyfin playlist saved for offline play: made, or replaced (same remote id)
    void saveRemotePlaylist(const QString &remoteId, const QString &name, const QStringList &paths);

    // a file that was just written (a download): into the library without a full rescan
    void addFile(const QString &path);
    // a file that was deleted
    void forgetFile(const QString &path);

signals:
    void scanningChanged();
    void changed();
    void playlistsChanged();

private:
    explicit MusicLibrary(QObject *parent = nullptr);

    struct Playlist
    {
        QString id;
        QString name;
        QString source;     // "local" | "jellyfin"
        QString remoteId;
        QStringList paths;
    };

    void scanFinished(const QList<Track> &tracks);
    void rebuildIndex();
    void loadCache();
    void saveCache() const;
    void loadPlaylists();
    void savePlaylists() const;
    QVariantList toList(const QList<int> &rows) const;
    QVariantMap playlistMap(const Playlist &p) const;
    Playlist *findPlaylist(const QString &id);

    QList<Track> m_tracks;
    QHash<QString, int> m_byPath;
    QList<Playlist> m_playlists;
    bool m_scanning = false;
    bool m_rescanAgain = false;
    int m_revision = 0;
    int m_playlistRevision = 0;
};

} // namespace ginna
