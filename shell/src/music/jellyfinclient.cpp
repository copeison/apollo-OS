// SPDX-License-Identifier: GPL-2.0-only
#include "music/jellyfinclient.h"

#include "music/jellyfindownloads.h"
#include "music/musicplayer.h"

#include <QFile>
#include <QJSEngine>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QSysInfo>
#include <QUrl>
#include <QUuid>

namespace ginna {

namespace {

const QString clientName = QStringLiteral("Ginna Music");
const QString clientVersion = QStringLiteral("0.1");
constexpr int requestTimeout = 20000;   // ms

// fields the lists need beyond the defaults
const QString itemFields = QStringLiteral("ChildCount,SortName");

QString normalizeServer(QString server)
{
    server = server.trimmed();
    while (server.endsWith(QLatin1Char('/')))
        server.chop(1);
    if (!server.isEmpty() && !server.contains(QLatin1String("://")))
        server.prepend(QStringLiteral("http://"));
    return server;
}

QString firstId(const QJsonArray &array)
{
    return array.isEmpty() ? QString() : array.first().toObject().value(QStringLiteral("Id")).toString();
}

QString joined(const QJsonArray &array)
{
    QStringList names;
    for (const QJsonValue &v : array)
        names.append(v.toString());
    return names.join(QStringLiteral(", "));
}

} // namespace

JellyfinClient::JellyfinClient(QObject *parent) : QObject(parent)
{
    m_network = new QNetworkAccessManager(this);
    m_network->setTransferTimeout(requestTimeout);

    QSettings settings;
    settings.beginGroup(QStringLiteral("jellyfin"));
    m_server = settings.value(QStringLiteral("server")).toString();
    m_serverName = settings.value(QStringLiteral("serverName")).toString();
    m_userName = settings.value(QStringLiteral("userName")).toString();
    m_userId = settings.value(QStringLiteral("userId")).toString();
    m_token = settings.value(QStringLiteral("token")).toString();
    m_deviceId = settings.value(QStringLiteral("deviceId")).toString();
    if (m_deviceId.isEmpty()) {
        m_deviceId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        settings.setValue(QStringLiteral("deviceId"), m_deviceId);
    }
    m_streamQuality = settings.value(QStringLiteral("streamQuality"), 0).toInt();
}

void JellyfinClient::setStreamQuality(int kbps)
{
    kbps = qMax(0, kbps);
    if (kbps == m_streamQuality)
        return;
    m_streamQuality = kbps;
    QSettings().setValue(QStringLiteral("jellyfin/streamQuality"), kbps);
    emit streamQualityChanged();
}

void JellyfinClient::attach(MusicPlayer *player)
{
    // where a server song plays from: its saved file, the original, or a conversion
    player->setUrlResolver([this](const QVariantMap &song, qint64 startMs, bool *seekable) {
        *seekable = true;
        const QString url = song.value(QStringLiteral("url")).toString();
        if (song.value(QStringLiteral("source")).toString() != QLatin1String("jellyfin"))
            return QUrl(url);
        const QString itemId = song.value(QStringLiteral("itemId")).toString();
        const QString saved = JellyfinDownloads::instance()->localPath(itemId);
        if (!saved.isEmpty())
            return QUrl::fromLocalFile(saved);
        if (m_streamQuality <= 0)
            return streamUrl(itemId);
        *seekable = false;
        return transcodedUrl(itemId, startMs);
    });

    // tell the server what plays, so its play counts and "continue listening" stay right
    connect(player, &MusicPlayer::songStarted, this, [this](const QVariantMap &song) {
        reportPlayback(QStringLiteral("/Sessions/Playing"), song, 0, false);
    });
    connect(player, &MusicPlayer::songProgress, this,
            [this](const QVariantMap &song, qint64 position, bool paused) {
        reportPlayback(QStringLiteral("/Sessions/Playing/Progress"), song, position, paused);
    });
    connect(player, &MusicPlayer::songStopped, this, [this](const QVariantMap &song, qint64 position) {
        reportPlayback(QStringLiteral("/Sessions/Playing/Stopped"), song, position, false);
    });
}

JellyfinClient *JellyfinClient::instance()
{
    static JellyfinClient *client = new JellyfinClient;
    // the player attaches itself (MusicPlayer::instance)
    static bool wired = false;
    if (!wired) {
        wired = true;
        MusicPlayer::instance();
    }
    return client;
}

JellyfinClient *JellyfinClient::create(QQmlEngine *, QJSEngine *)
{
    JellyfinClient *client = instance();
    QJSEngine::setObjectOwnership(client, QJSEngine::CppOwnership);
    return client;
}

void JellyfinClient::setBusy(bool on)
{
    if (on == m_busy)
        return;
    m_busy = on;
    emit busyChanged();
}

void JellyfinClient::setError(const QString &error)
{
    if (error == m_error)
        return;
    m_error = error;
    emit errorChanged();
}

void JellyfinClient::saveAccount() const
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("jellyfin"));
    settings.setValue(QStringLiteral("server"), m_server);
    settings.setValue(QStringLiteral("serverName"), m_serverName);
    settings.setValue(QStringLiteral("userName"), m_userName);
    settings.setValue(QStringLiteral("userId"), m_userId);
    settings.setValue(QStringLiteral("token"), m_token);
    settings.endGroup();
    settings.sync();
    // the access token is in there
    QFile::setPermissions(settings.fileName(), QFile::ReadOwner | QFile::WriteOwner);
}

QString JellyfinClient::authorization() const
{
    QString value = QStringLiteral("MediaBrowser Client=\"%1\", Device=\"%2\", DeviceId=\"%3\", Version=\"%4\"")
                        .arg(clientName, QSysInfo::machineHostName(), m_deviceId, clientVersion);
    if (!m_token.isEmpty())
        value += QStringLiteral(", Token=\"%1\"").arg(m_token);
    return value;
}

// ---- requests ----

QNetworkReply *JellyfinClient::get(const QString &path, const QUrlQuery &query, const JsonCallback &done)
{
    QUrl url(m_server + path);
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", authorization().toUtf8());
    request.setRawHeader("Accept", "application/json");
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 401) {
            done({}, QStringLiteral("The server wants you to sign in again."));
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            done({}, reply->errorString());
            return;
        }
        done(reply->readAll(), QString());
    });
    return reply;
}

void JellyfinClient::post(const QString &path, const QByteArray &json, const JsonCallback &done)
{
    QNetworkRequest request(QUrl(m_server + path));
    request.setRawHeader("Authorization", authorization().toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QNetworkReply *reply = m_network->post(request, json);
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        if (!done)
            return;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 401) {
            done({}, QStringLiteral("Wrong user name or password."));
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            done({}, reply->errorString());
            return;
        }
        done(reply->readAll(), QString());
    });
}

void JellyfinClient::fetchItems(const QUrlQuery &query,
                                const std::function<void(const QJsonArray &, const QString &)> &done,
                                const QString &path)
{
    if (!signedIn()) {
        done({}, QStringLiteral("Not signed in."));
        return;
    }
    QUrlQuery q = query;
    q.addQueryItem(QStringLiteral("UserId"), m_userId);
    get(path.isEmpty() ? QStringLiteral("/Items") : path, q,
        [done](const QByteArray &body, const QString &error) {
        if (!error.isEmpty()) {
            done({}, error);
            return;
        }
        done(QJsonDocument::fromJson(body).object().value(QStringLiteral("Items")).toArray(), QString());
    });
}

void JellyfinClient::call(QJSValue callback, const QVariant &result, const QString &error) const
{
    if (!callback.isCallable())
        return;
    QJSEngine *engine = qjsEngine(this);
    if (!engine)
        return;
    callback.call({engine->toScriptValue(result), QJSValue(error)});
}

// ---- signing in ----

void JellyfinClient::signIn(const QString &server, const QString &user, const QString &password)
{
    const QString address = normalizeServer(server);
    if (address.isEmpty() || user.trimmed().isEmpty()) {
        setError(QStringLiteral("Type the server's address and your user name."));
        return;
    }
    m_server = address;
    m_token.clear();
    setError(QString());
    setBusy(true);

    // the server's name first: it also shows that the address is a Jellyfin server
    get(QStringLiteral("/System/Info/Public"), {},
        [this, user, password](const QByteArray &body, const QString &error) {
        if (!error.isEmpty()) {
            setBusy(false);
            setError(QStringLiteral("Couldn't reach the server: ") + error);
            return;
        }
        const QJsonObject info = QJsonDocument::fromJson(body).object();
        if (!info.contains(QStringLiteral("Id"))) {
            setBusy(false);
            setError(QStringLiteral("That address isn't a Jellyfin server."));
            return;
        }
        m_serverName = info.value(QStringLiteral("ServerName")).toString();

        const QJsonObject credentials{{QStringLiteral("Username"), user.trimmed()},
                                      {QStringLiteral("Pw"), password}};
        post(QStringLiteral("/Users/AuthenticateByName"), QJsonDocument(credentials).toJson(),
             [this](const QByteArray &body, const QString &error) {
            setBusy(false);
            if (!error.isEmpty()) {
                setError(error);
                return;
            }
            const QJsonObject result = QJsonDocument::fromJson(body).object();
            m_token = result.value(QStringLiteral("AccessToken")).toString();
            const QJsonObject userObject = result.value(QStringLiteral("User")).toObject();
            m_userId = userObject.value(QStringLiteral("Id")).toString();
            m_userName = userObject.value(QStringLiteral("Name")).toString();
            if (m_token.isEmpty() || m_userId.isEmpty()) {
                m_token.clear();
                setError(QStringLiteral("The server didn't sign you in."));
                return;
            }
            saveAccount();
            emit accountChanged();
            emit signedInNow();
        });
    });
}

void JellyfinClient::signOut()
{
    if (!m_token.isEmpty())
        post(QStringLiteral("/Sessions/Logout"), {});
    m_token.clear();
    m_userId.clear();
    saveAccount();
    emit accountChanged();
}

// ---- items ----

QUrl JellyfinClient::streamUrl(const QString &itemId) const
{
    // the original file, sent as is (seekable); nothing is saved on the phone
    QUrl url(m_server + QStringLiteral("/Audio/") + itemId + QStringLiteral("/stream"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("static"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("DeviceId"), m_deviceId);
    q.addQueryItem(QStringLiteral("ApiKey"), m_token);
    url.setQuery(q);
    return url;
}

QUrl JellyfinClient::transcodedUrl(const QString &itemId, qint64 startMs) const
{
    QUrl url(m_server + QStringLiteral("/Audio/") + itemId + QStringLiteral("/stream.mp3"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("AudioCodec"), QStringLiteral("mp3"));
    q.addQueryItem(QStringLiteral("AudioBitRate"), QString::number(m_streamQuality * 1000));
    q.addQueryItem(QStringLiteral("MaxAudioChannels"), QStringLiteral("2"));
    if (startMs > 0)
        q.addQueryItem(QStringLiteral("StartTimeTicks"), QString::number(startMs * 10000));
    q.addQueryItem(QStringLiteral("DeviceId"), m_deviceId);
    q.addQueryItem(QStringLiteral("ApiKey"), m_token);
    url.setQuery(q);
    return url;
}

QUrl JellyfinClient::downloadUrl(const QString &itemId) const
{
    QUrl url(m_server + QStringLiteral("/Items/") + itemId + QStringLiteral("/Download"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("ApiKey"), m_token);
    url.setQuery(q);
    return url;
}

QUrl JellyfinClient::imageUrl(const QString &itemId, int size) const
{
    QUrl url(m_server + QStringLiteral("/Items/") + itemId + QStringLiteral("/Images/Primary"));
    QUrlQuery q;
    if (size > 0) {
        q.addQueryItem(QStringLiteral("fillWidth"), QString::number(size));
        q.addQueryItem(QStringLiteral("fillHeight"), QString::number(size));
    }
    q.addQueryItem(QStringLiteral("quality"), QStringLiteral("90"));
    url.setQuery(q);
    return url;
}

Track JellyfinClient::toTrack(const QJsonObject &item) const
{
    Track t;
    t.source = QStringLiteral("jellyfin");
    t.itemId = item.value(QStringLiteral("Id")).toString();
    t.title = item.value(QStringLiteral("Name")).toString();
    t.artist = joined(item.value(QStringLiteral("Artists")).toArray());
    t.albumArtist = item.value(QStringLiteral("AlbumArtist")).toString();
    if (t.artist.isEmpty())
        t.artist = t.albumArtist;
    t.album = item.value(QStringLiteral("Album")).toString();
    t.albumId = item.value(QStringLiteral("AlbumId")).toString();
    t.artistId = firstId(item.value(QStringLiteral("AlbumArtists")).toArray());
    t.track = item.value(QStringLiteral("IndexNumber")).toInt();
    t.disc = item.value(QStringLiteral("ParentIndexNumber")).toInt();
    t.year = item.value(QStringLiteral("ProductionYear")).toInt();
    t.duration = qint64(item.value(QStringLiteral("RunTimeTicks")).toDouble() / 10000);
    if (!item.value(QStringLiteral("AlbumPrimaryImageTag")).toString().isEmpty() && !t.albumId.isEmpty())
        t.art = imageUrl(t.albumId, 400).toString();
    else if (item.value(QStringLiteral("ImageTags")).toObject().contains(QStringLiteral("Primary")))
        t.art = imageUrl(t.itemId, 400).toString();
    t.url = streamUrl(t.itemId).toString();
    return t;
}

QVariantMap JellyfinClient::songMap(const Track &t) const
{
    QVariantMap map = t.toMap();
    const QString path = JellyfinDownloads::instance()->localPath(t.itemId);
    map.insert(QStringLiteral("downloaded"), !path.isEmpty());
    if (!path.isEmpty()) {
        // saved: play the file, not the stream
        map.insert(QStringLiteral("path"), path);
        map.insert(QStringLiteral("url"), QUrl::fromLocalFile(path).toString());
    }
    return map;
}

void JellyfinClient::songsTo(const QJSValue &callback, const QUrlQuery &query, const QString &path)
{
    fetchItems(query, [this, callback](const QJsonArray &items, const QString &error) {
        QVariantList list;
        for (const QJsonValue &v : items)
            list.append(songMap(toTrack(v.toObject())));
        call(callback, list, error);
    }, path);
}

void JellyfinClient::artists(const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("SortName"));
    q.addQueryItem(QStringLiteral("Fields"), itemFields);
    q.addQueryItem(QStringLiteral("ImageTypeLimit"), QStringLiteral("1"));
    fetchItems(q, [this, callback](const QJsonArray &items, const QString &error) {
        QVariantList list;
        for (const QJsonValue &v : items) {
            const QJsonObject o = v.toObject();
            const QString id = o.value(QStringLiteral("Id")).toString();
            const bool hasArt = o.value(QStringLiteral("ImageTags")).toObject().contains(QStringLiteral("Primary"));
            list.append(QVariantMap{{QStringLiteral("id"), id},
                                    {QStringLiteral("name"), o.value(QStringLiteral("Name")).toString()},
                                    {QStringLiteral("art"), hasArt ? imageUrl(id, 300).toString() : QString()}});
        }
        call(callback, list, error);
    }, QStringLiteral("/Artists/AlbumArtists"));
}

void JellyfinClient::albums(const QString &artistId, const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("MusicAlbum"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("Fields"), itemFields);
    if (artistId.isEmpty()) {
        q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("SortName"));
    } else {
        q.addQueryItem(QStringLiteral("AlbumArtistIds"), artistId);
        q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("ProductionYear,SortName"));
        q.addQueryItem(QStringLiteral("SortOrder"), QStringLiteral("Descending"));
    }
    fetchItems(q, [this, callback](const QJsonArray &items, const QString &error) {
        QVariantList list;
        for (const QJsonValue &v : items) {
            const QJsonObject o = v.toObject();
            const QString id = o.value(QStringLiteral("Id")).toString();
            const bool hasArt = o.value(QStringLiteral("ImageTags")).toObject().contains(QStringLiteral("Primary"));
            list.append(QVariantMap{
                {QStringLiteral("id"), id},
                {QStringLiteral("key"), id},
                {QStringLiteral("title"), o.value(QStringLiteral("Name")).toString()},
                {QStringLiteral("artist"), o.value(QStringLiteral("AlbumArtist")).toString()},
                {QStringLiteral("artistId"), firstId(o.value(QStringLiteral("AlbumArtists")).toArray())},
                {QStringLiteral("year"), o.value(QStringLiteral("ProductionYear")).toInt()},
                {QStringLiteral("songs"), o.value(QStringLiteral("ChildCount")).toInt()},
                {QStringLiteral("art"), hasArt ? imageUrl(id, 400).toString() : QString()}});
        }
        call(callback, list, error);
    });
}

void JellyfinClient::songs(const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("Audio"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("SortName"));
    songsTo(callback, q);
}

void JellyfinClient::albumSongs(const QString &albumId, const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("ParentId"), albumId);
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("Audio"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("ParentIndexNumber,IndexNumber,SortName"));
    songsTo(callback, q);
}

void JellyfinClient::artistSongs(const QString &artistId, const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("AlbumArtistIds"), artistId);
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("Audio"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("ProductionYear,Album,ParentIndexNumber,IndexNumber"));
    songsTo(callback, q);
}

void JellyfinClient::playlists(const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("Playlist"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("MediaTypes"), QStringLiteral("Audio"));
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("SortName"));
    q.addQueryItem(QStringLiteral("Fields"), itemFields);
    fetchItems(q, [this, callback](const QJsonArray &items, const QString &error) {
        QVariantList list;
        for (const QJsonValue &v : items) {
            const QJsonObject o = v.toObject();
            const QString id = o.value(QStringLiteral("Id")).toString();
            const bool hasArt = o.value(QStringLiteral("ImageTags")).toObject().contains(QStringLiteral("Primary"));
            list.append(QVariantMap{{QStringLiteral("id"), id},
                                    {QStringLiteral("name"), o.value(QStringLiteral("Name")).toString()},
                                    {QStringLiteral("songs"), o.value(QStringLiteral("ChildCount")).toInt()},
                                    {QStringLiteral("art"), hasArt ? imageUrl(id, 400).toString() : QString()}});
        }
        call(callback, list, error);
    });
}

void JellyfinClient::playlistSongs(const QString &playlistId, const QJSValue &callback)
{
    songsTo(callback, {}, QStringLiteral("/Playlists/") + playlistId + QStringLiteral("/Items"));
}

void JellyfinClient::search(const QString &text, const QJSValue &callback)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("SearchTerm"), text);
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("MusicArtist,MusicAlbum,Audio"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("Limit"), QStringLiteral("100"));
    fetchItems(q, [this, callback](const QJsonArray &items, const QString &error) {
        QVariantList artists, albums, songs;
        for (const QJsonValue &v : items) {
            const QJsonObject o = v.toObject();
            const QString type = o.value(QStringLiteral("Type")).toString();
            const QString id = o.value(QStringLiteral("Id")).toString();
            const bool hasArt = o.value(QStringLiteral("ImageTags")).toObject().contains(QStringLiteral("Primary"));
            const QString art = hasArt ? imageUrl(id, 300).toString() : QString();
            if (type == QLatin1String("MusicArtist")) {
                artists.append(QVariantMap{{QStringLiteral("id"), id},
                                           {QStringLiteral("name"), o.value(QStringLiteral("Name")).toString()},
                                           {QStringLiteral("art"), art}});
            } else if (type == QLatin1String("MusicAlbum")) {
                albums.append(QVariantMap{
                    {QStringLiteral("id"), id},
                    {QStringLiteral("key"), id},
                    {QStringLiteral("title"), o.value(QStringLiteral("Name")).toString()},
                    {QStringLiteral("artist"), o.value(QStringLiteral("AlbumArtist")).toString()},
                    {QStringLiteral("artistId"), firstId(o.value(QStringLiteral("AlbumArtists")).toArray())},
                    {QStringLiteral("year"), o.value(QStringLiteral("ProductionYear")).toInt()},
                    {QStringLiteral("art"), art}});
            } else if (type == QLatin1String("Audio")) {
                songs.append(songMap(toTrack(o)));
            }
        }
        call(callback,
             QVariantMap{{QStringLiteral("artists"), artists},
                         {QStringLiteral("albums"), albums},
                         {QStringLiteral("songs"), songs}},
             error);
    });
}

// ---- for the downloads ----

void JellyfinClient::fetchAlbumSongs(const QString &albumId, const SongsCallback &done)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("ParentId"), albumId);
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("Audio"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("ParentIndexNumber,IndexNumber,SortName"));
    fetchItems(q, [this, done](const QJsonArray &items, const QString &error) {
        QList<Track> tracks;
        for (const QJsonValue &v : items)
            tracks.append(toTrack(v.toObject()));
        done(tracks, error);
    });
}

void JellyfinClient::fetchArtistSongs(const QString &artistId, const SongsCallback &done)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("AlbumArtistIds"), artistId);
    q.addQueryItem(QStringLiteral("IncludeItemTypes"), QStringLiteral("Audio"));
    q.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
    q.addQueryItem(QStringLiteral("SortBy"), QStringLiteral("ProductionYear,Album,ParentIndexNumber,IndexNumber"));
    fetchItems(q, [this, done](const QJsonArray &items, const QString &error) {
        QList<Track> tracks;
        for (const QJsonValue &v : items)
            tracks.append(toTrack(v.toObject()));
        done(tracks, error);
    });
}

void JellyfinClient::fetchPlaylistSongs(const QString &playlistId, const SongsCallback &done)
{
    fetchItems({}, [this, done](const QJsonArray &items, const QString &error) {
        QList<Track> tracks;
        for (const QJsonValue &v : items)
            tracks.append(toTrack(v.toObject()));
        done(tracks, error);
    }, QStringLiteral("/Playlists/") + playlistId + QStringLiteral("/Items"));
}

// ---- play reports ----

void JellyfinClient::reportPlayback(const QString &what, const QVariantMap &song, qint64 position,
                                    bool paused)
{
    if (!signedIn() || song.value(QStringLiteral("source")).toString() != QLatin1String("jellyfin"))
        return;
    const bool local = !song.value(QStringLiteral("path")).toString().isEmpty();
    const QJsonObject body{
        {QStringLiteral("ItemId"), song.value(QStringLiteral("itemId")).toString()},
        {QStringLiteral("PositionTicks"), double(position) * 10000},
        {QStringLiteral("IsPaused"), paused},
        {QStringLiteral("CanSeek"), true},
        {QStringLiteral("PlayMethod"), local ? QStringLiteral("DirectPlay") : QStringLiteral("DirectStream")},
    };
    post(what, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

} // namespace ginna
