// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "music/track.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QFile;
class QJSEngine;
class QNetworkReply;
class QQmlEngine;

namespace ginna {

// Songs saved from the Jellyfin server for offline play, only when asked (a song, an album, a
// playlist or an artist's albums); playing a song streams it. Files go to
// ~/Music/Jellyfin/<album artist>/<album>/, so the phone's library has them too; the index
// (item id -> file) lets the Jellyfin lists play the file instead of the stream. A saved
// playlist becomes one of the phone's playlists. QML: the JellyfinDownloads singleton.
class JellyfinDownloads : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool active READ active NOTIFY progressChanged)
    // songs waiting, the one downloading included
    Q_PROPERTY(int pending READ pending NOTIFY progressChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY progressChanged)
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged)
    // goes up when songs are saved or removed: bind "downloaded" marks to it
    Q_PROPERTY(int revision READ revision NOTIFY savedChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorChanged)

public:
    static JellyfinDownloads *instance();
    static JellyfinDownloads *create(QQmlEngine *, QJSEngine *);

    bool active() const { return !m_queue.isEmpty(); }
    int pending() const { return int(m_queue.size()); }
    QString currentTitle() const;
    qreal progress() const { return m_progress; }
    int revision() const { return m_revision; }
    QString lastError() const { return m_lastError; }

    // the saved file of an item ("" if not saved)
    QString localPath(const QString &itemId) const;
    Q_INVOKABLE bool isSaved(const QString &itemId) const { return !localPath(itemId).isEmpty(); }

    // songs (Jellyfin song maps)
    Q_INVOKABLE void saveSongs(const QVariantList &songs);
    Q_INVOKABLE void saveAlbum(const QString &albumId);
    // every album the artist is the album artist of
    Q_INVOKABLE void saveArtist(const QString &artistId);
    // the playlist's songs, and the playlist itself on the phone
    Q_INVOKABLE void savePlaylist(const QString &playlistId, const QString &name);
    // delete saved files (song maps, from either list)
    Q_INVOKABLE void removeSongs(const QVariantList &songs);
    Q_INVOKABLE void cancelAll();

signals:
    void progressChanged();
    void savedChanged();
    void errorChanged();

private:
    explicit JellyfinDownloads(QObject *parent = nullptr);

    struct PlaylistJob
    {
        QString remoteId;
        QString name;
        QStringList itemIds;
    };

    void enqueue(const QList<Track> &tracks);
    void startNext();
    void finishCurrent(bool ok, const QString &error = QString());
    void tryStream();
    void fetchCover(const Track &t, const QString &folder);
    void finishPlaylists();
    QString targetPath(const Track &t, const QString &suffix) const;
    void loadIndex();
    void saveIndex() const;
    void setError(const QString &error);

    QList<Track> m_queue;
    QHash<QString, QString> m_index;   // item id -> file
    QList<PlaylistJob> m_playlists;
    QPointer<QNetworkReply> m_reply;
    QFile *m_file = nullptr;
    bool m_triedStream = false;
    qreal m_progress = 0;
    int m_revision = 0;
    QString m_lastError;
};

} // namespace ginna
