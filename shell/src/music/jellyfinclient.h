// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "music/track.h"

#include <QJSValue>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QUrlQuery>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QJSEngine;
class QNetworkAccessManager;
class QNetworkReply;
class QQmlEngine;

namespace ginna {

class MusicPlayer;

// A Jellyfin server's music: signing in (the password is sent once and never kept; the access
// token is), browsing, and the addresses songs stream from. QML: the Jellyfin singleton. The
// browsing calls are asynchronous: callback(list, error), error "" when it worked.
// Items are maps: artists { id, name, art }; albums { id, title, artist, artistId, year, art,
// songs }; playlists { id, name, songs, art }; songs Track::toMap() plus { downloaded }.
class JellyfinClient : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Jellyfin)
    QML_SINGLETON
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY accountChanged)
    Q_PROPERTY(QString server READ server NOTIFY accountChanged)
    Q_PROPERTY(QString serverName READ serverName NOTIFY accountChanged)
    Q_PROPERTY(QString userName READ userName NOTIFY accountChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    // streaming bit rate in kbit/s, the server converting to MP3; 0: the original file
    Q_PROPERTY(int streamQuality READ streamQuality WRITE setStreamQuality NOTIFY streamQualityChanged)

public:
    static JellyfinClient *instance();
    static JellyfinClient *create(QQmlEngine *, QJSEngine *);

    bool signedIn() const { return !m_token.isEmpty(); }
    QString server() const { return m_server; }
    QString serverName() const { return m_serverName; }
    QString userName() const { return m_userName; }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    int streamQuality() const { return m_streamQuality; }
    void setStreamQuality(int kbps);

    // the player: songs from the server are resolved here, and their play is reported
    void attach(MusicPlayer *player);

    // "jellyfin.local:8096" or a full address
    Q_INVOKABLE void signIn(const QString &server, const QString &user, const QString &password);
    Q_INVOKABLE void signOut();

    Q_INVOKABLE void artists(const QJSValue &callback);
    // every album, or one album artist's (newest first)
    Q_INVOKABLE void albums(const QString &artistId, const QJSValue &callback);
    Q_INVOKABLE void songs(const QJSValue &callback);
    Q_INVOKABLE void albumSongs(const QString &albumId, const QJSValue &callback);
    Q_INVOKABLE void artistSongs(const QString &artistId, const QJSValue &callback);
    Q_INVOKABLE void playlists(const QJSValue &callback);
    Q_INVOKABLE void playlistSongs(const QString &playlistId, const QJSValue &callback);
    // callback({ artists, albums, songs }, error)
    Q_INVOKABLE void search(const QString &text, const QJSValue &callback);

    // ---- for the C++ (downloads) ----
    using SongsCallback = std::function<void(const QList<Track> &, const QString &error)>;
    void fetchAlbumSongs(const QString &albumId, const SongsCallback &done);
    void fetchArtistSongs(const QString &artistId, const SongsCallback &done);
    void fetchPlaylistSongs(const QString &playlistId, const SongsCallback &done);
    // the original file, for saving; the stream when the server does not allow downloads
    QUrl downloadUrl(const QString &itemId) const;
    QUrl streamUrl(const QString &itemId) const;
    // converted to MP3 at the quality setting, from `startMs` in
    QUrl transcodedUrl(const QString &itemId, qint64 startMs) const;
    QUrl imageUrl(const QString &itemId, int size = 0) const;
    QNetworkAccessManager *network() const { return m_network; }
    // the song as the player and lists want it: the saved file when there is one
    QVariantMap songMap(const Track &t) const;

signals:
    void accountChanged();
    void busyChanged();
    void errorChanged();
    void signedInNow();
    void streamQualityChanged();

private:
    explicit JellyfinClient(QObject *parent = nullptr);

    using JsonCallback = std::function<void(const QByteArray &body, const QString &error)>;
    QNetworkReply *get(const QString &path, const QUrlQuery &query, const JsonCallback &done);
    void post(const QString &path, const QByteArray &json, const JsonCallback &done = {});
    QString authorization() const;
    void fetchItems(const QUrlQuery &query, const std::function<void(const QJsonArray &, const QString &)> &done,
                    const QString &path = QString());
    Track toTrack(const QJsonObject &item) const;
    void songsTo(const QJSValue &callback, const QUrlQuery &query, const QString &path = QString());
    void call(QJSValue callback, const QVariant &result, const QString &error) const;
    void setBusy(bool on);
    void setError(const QString &error);
    void saveAccount() const;
    void reportPlayback(const QString &what, const QVariantMap &song, qint64 position, bool paused);

    QNetworkAccessManager *m_network = nullptr;
    QString m_server;       // "http://host:8096", no trailing slash
    QString m_serverName;
    QString m_userName;
    QString m_userId;
    QString m_token;
    QString m_deviceId;
    int m_streamQuality = 0;
    bool m_busy = false;
    QString m_error;
};

} // namespace ginna
