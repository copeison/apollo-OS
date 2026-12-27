// SPDX-License-Identifier: GPL-2.0-only
#include "music/jellyfindownloads.h"

#include "music/jellyfinclient.h"
#include "music/musiclibrary.h"
#include "music/musicplayer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace ginna {

namespace {

QString indexPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/music/jellyfin-saved.json");
}

QString saveRoot()
{
    return MusicLibrary::musicFolder() + QStringLiteral("/Jellyfin");
}

// a name that is safe as one path component
QString safeName(QString name, const QString &fallback)
{
    static const QRegularExpression bad(QStringLiteral("[/\\\\:*?\"<>|\\x00-\\x1f]"));
    name.replace(bad, QStringLiteral("_"));
    name = name.trimmed();
    while (name.startsWith(QLatin1Char('.')))
        name.remove(0, 1);
    while (name.endsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char(' ')))
        name.chop(1);
    if (name.size() > 120)
        name.truncate(120);
    return name.isEmpty() ? fallback : name;
}

// the file's type, from the server's answer: its file name, else its MIME type
QString suffixFor(QNetworkReply *reply)
{
    const QString disposition = QString::fromUtf8(reply->rawHeader("Content-Disposition"));
    static const QRegularExpression fileName(QStringLiteral("filename\\*?=(?:UTF-8'')?\"?([^\";]+)"),
                                             QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = fileName.match(disposition);
    if (m.hasMatch()) {
        const QString suffix = QFileInfo(QUrl::fromPercentEncoding(m.captured(1).toUtf8())).suffix().toLower();
        if (!suffix.isEmpty() && suffix.size() <= 5)
            return suffix;
    }
    const QString type = reply->header(QNetworkRequest::ContentTypeHeader).toString().toLower();
    static const QList<QPair<QString, QString>> types = {
        {QStringLiteral("flac"), QStringLiteral("flac")},
        {QStringLiteral("mpeg"), QStringLiteral("mp3")},
        {QStringLiteral("mp3"), QStringLiteral("mp3")},
        {QStringLiteral("mp4"), QStringLiteral("m4a")},
        {QStringLiteral("m4a"), QStringLiteral("m4a")},
        {QStringLiteral("aac"), QStringLiteral("aac")},
        {QStringLiteral("opus"), QStringLiteral("opus")},
        {QStringLiteral("ogg"), QStringLiteral("ogg")},
        {QStringLiteral("wav"), QStringLiteral("wav")},
        {QStringLiteral("webm"), QStringLiteral("webm")},
    };
    for (const auto &[needle, suffix] : types) {
        if (type.contains(needle))
            return suffix;
    }
    return QStringLiteral("mp3");
}

// remove a folder if nothing but its cover is left in it, then its parent the same way
void pruneFolder(const QString &folder)
{
    QDir dir(folder);
    if (!folder.startsWith(saveRoot() + QLatin1Char('/')))
        return;
    const QStringList left = dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QString &name : left) {
        if (!name.startsWith(QLatin1String("cover."), Qt::CaseInsensitive))
            return;
    }
    for (const QString &name : left)
        dir.remove(name);
    const QString parent = QFileInfo(folder).absolutePath();
    QDir().rmdir(folder);
    pruneFolder(parent);
}

} // namespace

JellyfinDownloads::JellyfinDownloads(QObject *parent) : QObject(parent)
{
    loadIndex();
}

JellyfinDownloads *JellyfinDownloads::instance()
{
    static JellyfinDownloads *downloads = new JellyfinDownloads;
    return downloads;
}

JellyfinDownloads *JellyfinDownloads::create(QQmlEngine *, QJSEngine *)
{
    JellyfinDownloads *downloads = instance();
    QJSEngine::setObjectOwnership(downloads, QJSEngine::CppOwnership);
    return downloads;
}

QString JellyfinDownloads::currentTitle() const
{
    return m_queue.isEmpty() ? QString() : m_queue.first().title;
}

QString JellyfinDownloads::localPath(const QString &itemId) const
{
    const QString path = m_index.value(itemId);
    return !path.isEmpty() && QFileInfo::exists(path) ? path : QString();
}

void JellyfinDownloads::setError(const QString &error)
{
    m_lastError = error;
    emit errorChanged();
}

// ---- the index ----

void JellyfinDownloads::loadIndex()
{
    QFile file(indexPath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = o.begin(); it != o.end(); ++it)
        m_index.insert(it.key(), it.value().toString());
}

void JellyfinDownloads::saveIndex() const
{
    QJsonObject o;
    for (auto it = m_index.begin(); it != m_index.end(); ++it)
        o.insert(it.key(), it.value());
    QDir().mkpath(QFileInfo(indexPath()).absolutePath());
    QSaveFile file(indexPath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
    file.commit();
}

// ---- asking ----

void JellyfinDownloads::enqueue(const QList<Track> &tracks)
{
    const bool idle = m_queue.isEmpty();
    for (const Track &t : tracks) {
        if (t.itemId.isEmpty() || isSaved(t.itemId))
            continue;
        const bool queued = std::any_of(m_queue.cbegin(), m_queue.cend(),
                                        [&](const Track &q) { return q.itemId == t.itemId; });
        if (!queued)
            m_queue.append(t);
    }
    emit progressChanged();
    if (idle)
        startNext();
}

void JellyfinDownloads::saveSongs(const QVariantList &songs)
{
    QList<Track> tracks;
    for (const QVariant &s : songs) {
        Track t = Track::fromMap(s.toMap());
        if (t.source == QLatin1String("jellyfin"))
            tracks.append(t);
    }
    enqueue(tracks);
}

void JellyfinDownloads::saveAlbum(const QString &albumId)
{
    JellyfinClient::instance()->fetchAlbumSongs(albumId, [this](const QList<Track> &tracks, const QString &error) {
        if (!error.isEmpty())
            setError(error);
        enqueue(tracks);
    });
}

void JellyfinDownloads::saveArtist(const QString &artistId)
{
    JellyfinClient::instance()->fetchArtistSongs(artistId, [this](const QList<Track> &tracks, const QString &error) {
        if (!error.isEmpty())
            setError(error);
        enqueue(tracks);
    });
}

void JellyfinDownloads::savePlaylist(const QString &playlistId, const QString &name)
{
    JellyfinClient::instance()->fetchPlaylistSongs(
        playlistId, [this, playlistId, name](const QList<Track> &tracks, const QString &error) {
        if (!error.isEmpty()) {
            setError(error);
            return;
        }
        PlaylistJob job{playlistId, name, {}};
        for (const Track &t : tracks)
            job.itemIds.append(t.itemId);
        m_playlists.append(job);
        if (m_queue.isEmpty() && std::all_of(tracks.cbegin(), tracks.cend(),
                                             [this](const Track &t) { return isSaved(t.itemId); })) {
            finishPlaylists();
            return;
        }
        enqueue(tracks);
    });
}

void JellyfinDownloads::cancelAll()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }
    if (m_file) {
        m_file->remove();
        delete m_file;
        m_file = nullptr;
    }
    m_queue.clear();
    m_playlists.clear();
    m_progress = 0;
    emit progressChanged();
}

void JellyfinDownloads::removeSongs(const QVariantList &songs)
{
    bool changed = false;
    for (const QVariant &s : songs) {
        const QVariantMap map = s.toMap();
        QString itemId = map.value(QStringLiteral("itemId")).toString();
        if (itemId.isEmpty()) {
            // a song from the phone's list: find it by its file
            const QString path = map.value(QStringLiteral("path")).toString();
            for (auto it = m_index.cbegin(); it != m_index.cend(); ++it) {
                if (it.value() == path)
                    itemId = it.key();
            }
        }
        const QString path = m_index.value(itemId);
        if (itemId.isEmpty() || path.isEmpty())
            continue;
        QFile::remove(path);
        m_index.remove(itemId);
        MusicLibrary::instance()->forgetFile(path);
        pruneFolder(QFileInfo(path).absolutePath());
        changed = true;
    }
    if (changed) {
        saveIndex();
        ++m_revision;
        emit savedChanged();
    }
}

// ---- downloading, one song at a time ----

QString JellyfinDownloads::targetPath(const Track &t, const QString &suffix) const
{
    const QString artist = safeName(t.listedArtist(), QStringLiteral("Unknown artist"));
    const QString album = safeName(t.album, QStringLiteral("Unknown album"));
    QString number;
    if (t.disc > 1)
        number = QString::number(t.disc) + QLatin1Char('-');
    if (t.track > 0)
        number += QStringLiteral("%1 ").arg(t.track, 2, 10, QLatin1Char('0'));
    const QString name = number + safeName(t.title, t.itemId);
    return saveRoot() + QLatin1Char('/') + artist + QLatin1Char('/') + album + QLatin1Char('/')
           + name + QLatin1Char('.') + suffix;
}

void JellyfinDownloads::startNext()
{
    while (!m_queue.isEmpty() && isSaved(m_queue.first().itemId))
        m_queue.removeFirst();
    m_progress = 0;
    emit progressChanged();
    if (m_queue.isEmpty()) {
        finishPlaylists();
        return;
    }

    const Track t = m_queue.first();
    JellyfinClient *client = JellyfinClient::instance();
    QNetworkRequest request(m_triedStream ? client->streamUrl(t.itemId) : client->downloadUrl(t.itemId));
    request.setTransferTimeout(60000);
    m_reply = client->network()->get(request);

    connect(m_reply, &QNetworkReply::readyRead, this, [this] {
        QNetworkReply *reply = m_reply;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status >= 300)
            return;
        if (!m_file) {
            const QString path = targetPath(m_queue.first(), suffixFor(reply));
            QDir().mkpath(QFileInfo(path).absolutePath());
            m_file = new QFile(path + QStringLiteral(".part"));
            if (!m_file->open(QIODevice::WriteOnly)) {
                setError(QStringLiteral("Couldn't write ") + path);
                delete m_file;
                m_file = nullptr;
                reply->abort();
                return;
            }
        }
        m_file->write(reply->readAll());
    });
    connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 got, qint64 total) {
        m_progress = total > 0 ? qreal(got) / qreal(total) : 0;
        emit progressChanged();
    });
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        QNetworkReply *reply = m_reply;
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if ((status == 401 || status == 403) && !m_triedStream) {
            // the server does not let this account download: save the stream of the file
            m_triedStream = true;
            if (m_file) {
                m_file->remove();
                delete m_file;
                m_file = nullptr;
            }
            startNext();
            return;
        }
        if (reply->error() != QNetworkReply::NoError || !m_file) {
            finishCurrent(false, reply->errorString());
            return;
        }
        m_file->write(reply->readAll());
        finishCurrent(true);
    });
}

void JellyfinDownloads::finishCurrent(bool ok, const QString &error)
{
    m_triedStream = false;
    const Track t = m_queue.isEmpty() ? Track() : m_queue.takeFirst();
    QString path;
    if (m_file) {
        const QString part = m_file->fileName();
        m_file->close();
        delete m_file;
        m_file = nullptr;
        if (ok) {
            path = part.chopped(5);   // ".part"
            QFile::remove(path);
            if (!QFile::rename(part, path)) {
                ok = false;
                QFile::remove(part);
            }
        } else {
            QFile::remove(part);
        }
    }
    if (!ok) {
        setError(QStringLiteral("Couldn't save %1: %2").arg(t.title, error));
        startNext();
        return;
    }

    m_index.insert(t.itemId, path);
    saveIndex();
    ++m_revision;
    emit savedChanged();
    // songs queued to play from the server play the file from now on
    MusicPlayer::instance()->updateSong(t.itemId, JellyfinClient::instance()->songMap(t));
    fetchCover(t, QFileInfo(path).absolutePath());
    // the library gets the song once its cover is there (fetchCover), else now
    startNext();
}

void JellyfinDownloads::fetchCover(const Track &t, const QString &folder)
{
    const QString songPath = m_index.value(t.itemId);
    const QStringList covers = QDir(folder).entryList({QStringLiteral("cover.*")}, QDir::Files);
    if (!covers.isEmpty() || t.albumId.isEmpty() || t.art.isEmpty()) {
        MusicLibrary::instance()->addFile(songPath);
        return;
    }
    JellyfinClient *client = JellyfinClient::instance();
    QNetworkReply *reply = client->network()->get(QNetworkRequest(client->imageUrl(t.albumId)));
    connect(reply, &QNetworkReply::finished, this, [reply, folder, songPath] {
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray data = reply->readAll();
            const bool png = data.startsWith("\x89PNG");
            QFile out(folder + (png ? QStringLiteral("/cover.png") : QStringLiteral("/cover.jpg")));
            if (out.open(QIODevice::WriteOnly))
                out.write(data);
        }
        MusicLibrary::instance()->addFile(songPath);
    });
}

void JellyfinDownloads::finishPlaylists()
{
    for (const PlaylistJob &job : std::as_const(m_playlists)) {
        QStringList paths;
        for (const QString &id : job.itemIds) {
            const QString path = localPath(id);
            if (!path.isEmpty())
                paths.append(path);
        }
        MusicLibrary::instance()->saveRemotePlaylist(job.remoteId, job.name, paths);
    }
    m_playlists.clear();
}

} // namespace ginna
