// SPDX-License-Identifier: GPL-2.0-only
#include "music/musicplayer.h"

#include "music/jellyfinclient.h"

#include <QAudioOutput>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMediaPlayer>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <algorithm>

namespace ginna {

namespace {

QString statePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/music/queue.json");
}

// previous() in a song's first seconds goes to the one before; later, back to its start
constexpr qint64 restartThreshold = 3000;

} // namespace

MusicPlayer::MusicPlayer(QObject *parent) : QObject(parent)
{
    m_player = new QMediaPlayer(this);
    m_output = new QAudioOutput(this);
    m_output->setVolume(1.0);   // the system volume (the volume keys) sets the level
    m_player->setAudioOutput(m_output);

    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this] {
        emit playingChanged();
        if (hasSong())
            emit songProgress(current(), position(), !playing());
    });
    connect(m_player, &QMediaPlayer::positionChanged, this, &MusicPlayer::positionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &MusicPlayer::durationChanged);
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus s) {
        setBuffering(s == QMediaPlayer::LoadingMedia || s == QMediaPlayer::StalledMedia
                     || (s == QMediaPlayer::BufferingMedia && m_player->bufferProgress() < 0.05f));
        if (s == QMediaPlayer::LoadedMedia || s == QMediaPlayer::BufferedMedia) {
            if (m_restorePosition >= 0) {
                m_player->setPosition(m_restorePosition);
                m_restorePosition = -1;
            }
        }
        if (s == QMediaPlayer::EndOfMedia)
            finished();
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &text) {
        qWarning("music: %s", qPrintable(text));
        setError(text);
    });

    // where it was, now and then while playing and when the shell quits
    auto *saver = new QTimer(this);
    saver->setInterval(10000);
    connect(saver, &QTimer::timeout, this, [this] {
        if (playing())
            saveState();
    });
    saver->start();
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this,
            &MusicPlayer::saveState);

    restoreState();
}

MusicPlayer *MusicPlayer::instance()
{
    static MusicPlayer *player = new MusicPlayer;
    // the Jellyfin client resolves server songs (setUrlResolver) and gets play reports; each
    // instance() makes the other, so plain flags, not static initializers (no recursion)
    static bool wired = false;
    if (!wired) {
        wired = true;
        JellyfinClient::instance()->attach(player);
    }
    return player;
}

void MusicPlayer::setUrlResolver(const UrlResolver &resolver)
{
    m_resolver = resolver;
    // the queue restored at start was loaded before there was a resolver
    if (hasSong() && !playing()) {
        const qint64 at = m_restorePosition >= 0 ? m_restorePosition : position();
        m_restorePosition = -1;
        load(m_index, false, at);
    }
}

QUrl MusicPlayer::resolve(const QVariantMap &song, qint64 startMs, bool *seekable) const
{
    *seekable = true;
    if (m_resolver)
        return m_resolver(song, startMs, seekable);
    return QUrl(song.value(QStringLiteral("url")).toString());
}

MusicPlayer *MusicPlayer::create(QQmlEngine *, QJSEngine *)
{
    MusicPlayer *player = instance();
    QJSEngine::setObjectOwnership(player, QJSEngine::CppOwnership);
    return player;
}

QVariantMap MusicPlayer::current() const
{
    return hasSong() ? m_queue.at(m_index).toMap() : QVariantMap();
}

bool MusicPlayer::playing() const
{
    return m_player->playbackState() == QMediaPlayer::PlayingState;
}

qint64 MusicPlayer::position() const
{
    return m_player->position() + m_offset;
}

qint64 MusicPlayer::duration() const
{
    // a stream started part way in only knows its own length
    const qint64 d = m_seekable ? m_player->duration() : 0;
    return d > 0 ? d : current().value(QStringLiteral("duration")).toLongLong();
}

void MusicPlayer::setBuffering(bool on)
{
    if (on == m_buffering)
        return;
    m_buffering = on;
    emit bufferingChanged();
}

void MusicPlayer::setError(const QString &error)
{
    if (error == m_error)
        return;
    m_error = error;
    emit errorChanged();
}

// ---- order ----

void MusicPlayer::makeOrder(int first)
{
    m_order.clear();
    for (int i = 0; i < m_queue.size(); ++i)
        m_order.append(i);
    if (!m_shuffle)
        return;
    std::shuffle(m_order.begin(), m_order.end(), *QRandomGenerator::global());
    // the song playing comes first, so the rest follows it
    if (first >= 0) {
        m_order.removeOne(first);
        m_order.prepend(first);
    }
}

int MusicPlayer::nextIndex() const
{
    const int pos = int(m_order.indexOf(m_index));
    if (pos < 0)
        return -1;
    if (pos + 1 < m_order.size())
        return m_order.at(pos + 1);
    return m_repeat == 1 && !m_order.isEmpty() ? m_order.first() : -1;
}

void MusicPlayer::setShuffle(bool on)
{
    if (on == m_shuffle)
        return;
    m_shuffle = on;
    makeOrder(m_index);
    emit shuffleChanged();
    saveState();
}

void MusicPlayer::setRepeat(int mode)
{
    mode = qBound(0, mode, 2);
    if (mode == m_repeat)
        return;
    m_repeat = mode;
    emit repeatChanged();
    saveState();
}

// ---- the queue ----

void MusicPlayer::playSongs(const QVariantList &songs, int index)
{
    if (songs.isEmpty())
        return;
    if (hasSong())
        emit songStopped(current(), position());
    m_queue = songs;
    index = qBound(0, index, int(songs.size()) - 1);
    if (m_shuffle && index == 0)
        index = int(QRandomGenerator::global()->bounded(songs.size()));
    makeOrder(index);
    emit queueChanged();
    load(index, true);
}

void MusicPlayer::playNext(const QVariantList &songs)
{
    if (!hasSong()) {
        playSongs(songs);
        return;
    }
    const int at = m_index + 1;
    for (int i = 0; i < songs.size(); ++i)
        m_queue.insert(at + i, songs.at(i));
    // the order shifts with the queue; the new songs come right after the current one
    for (int &o : m_order) {
        if (o >= at)
            o += int(songs.size());
    }
    const int pos = int(m_order.indexOf(m_index));
    for (int i = 0; i < songs.size(); ++i)
        m_order.insert(pos + 1 + i, at + i);
    emit queueChanged();
    saveState();
}

void MusicPlayer::addToQueue(const QVariantList &songs)
{
    if (!hasSong()) {
        playSongs(songs);
        return;
    }
    const int first = int(m_queue.size());
    m_queue.append(songs);
    for (int i = 0; i < songs.size(); ++i)
        m_order.append(first + i);
    emit queueChanged();
    saveState();
}

void MusicPlayer::playAt(int index)
{
    if (index < 0 || index >= m_queue.size())
        return;
    if (hasSong())
        emit songStopped(current(), position());
    load(index, true);
}

void MusicPlayer::removeAt(int index)
{
    if (index < 0 || index >= m_queue.size())
        return;
    if (index == m_index) {
        const int next = nextIndex();
        emit songStopped(current(), position());
        m_queue.removeAt(index);
        m_order.removeOne(index);
        for (int &o : m_order) {
            if (o > index)
                --o;
        }
        emit queueChanged();
        if (m_queue.isEmpty() || next < 0) {
            clear();
            return;
        }
        load(next > index ? next - 1 : next, playing());
        return;
    }
    m_queue.removeAt(index);
    m_order.removeOne(index);
    for (int &o : m_order) {
        if (o > index)
            --o;
    }
    if (index < m_index)
        --m_index;
    emit queueChanged();
    emit currentChanged();
    saveState();
}

void MusicPlayer::clear()
{
    if (hasSong())
        emit songStopped(current(), position());
    m_player->stop();
    m_player->setSource(QUrl());
    m_queue.clear();
    m_order.clear();
    m_index = -1;
    emit queueChanged();
    emit currentChanged();
    saveState();
}

void MusicPlayer::updateSong(const QString &key, const QVariantMap &song)
{
    bool changed = false;
    for (int i = 0; i < m_queue.size(); ++i) {
        if (m_queue.at(i).toMap().value(QStringLiteral("key")).toString() != key)
            continue;
        // the one playing keeps its stream; it plays from the file next time
        if (i == m_index)
            continue;
        m_queue[i] = song;
        changed = true;
    }
    if (changed) {
        emit queueChanged();
        saveState();
    }
}

void MusicPlayer::load(int index, bool start, qint64 startMs)
{
    m_index = index;
    setError(QString());
    const QVariantMap song = current();
    bool seekable = true;
    const QUrl url = resolve(song, startMs, &seekable);
    m_seekable = seekable;
    m_offset = seekable ? 0 : startMs;
    if (seekable && startMs > 0)
        m_restorePosition = startMs;
    m_player->setSource(url);
    emit currentChanged();
    emit durationChanged();
    if (start) {
        m_player->play();
        emit songStarted(song);
    }
    saveState();
}

void MusicPlayer::finished()
{
    if (!hasSong())
        return;
    emit songStopped(current(), duration());
    if (m_repeat == 2) {
        seek(0);
        m_player->play();
        emit songStarted(current());
        return;
    }
    const int next = nextIndex();
    if (next < 0) {
        // the end of the queue: back to its start, stopped
        m_player->stop();
        if (!m_order.isEmpty())
            load(m_order.first(), false);
        return;
    }
    load(next, true);
}

// ---- transport ----

void MusicPlayer::play()
{
    if (!hasSong())
        return;
    m_player->play();
}

void MusicPlayer::pause()
{
    m_player->pause();
    saveState();
}

void MusicPlayer::toggle()
{
    if (playing())
        pause();
    else
        play();
}

void MusicPlayer::next()
{
    if (!hasSong())
        return;
    emit songStopped(current(), position());
    int next = nextIndex();
    if (next < 0 && !m_order.isEmpty())
        next = m_order.first();   // past the end: the first, as on a disc player
    if (next >= 0)
        load(next, playing() || m_player->playbackState() == QMediaPlayer::StoppedState);
}

void MusicPlayer::previous()
{
    if (!hasSong())
        return;
    if (position() > restartThreshold) {
        seek(0);
        return;
    }
    const int pos = int(m_order.indexOf(m_index));
    if (pos <= 0) {
        seek(0);
        return;
    }
    emit songStopped(current(), position());
    load(m_order.at(pos - 1), true);
}

void MusicPlayer::seek(qint64 ms)
{
    ms = qMax<qint64>(0, ms);
    if (m_seekable || !hasSong()) {
        m_player->setPosition(ms);
        return;
    }
    // a transcoded stream: ask for it again from there
    const bool wasPlaying = playing();
    load(m_index, false, ms);
    if (wasPlaying)
        m_player->play();
    emit positionChanged();
}

// ---- kept across restarts: the queue, where it was, shuffle and repeat ----

void MusicPlayer::saveState() const
{
    QJsonArray order;
    for (int o : m_order)
        order.append(o);
    const QJsonObject state{
        {QStringLiteral("queue"), QJsonArray::fromVariantList(m_queue)},
        {QStringLiteral("order"), order},
        {QStringLiteral("index"), m_index},
        {QStringLiteral("position"), position()},
        {QStringLiteral("shuffle"), m_shuffle},
        {QStringLiteral("repeat"), m_repeat},
    };
    QDir().mkpath(QFileInfo(statePath()).absolutePath());
    QSaveFile file(statePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(state).toJson(QJsonDocument::Compact));
    file.commit();
    // stream addresses carry the server's access token
    QFile::setPermissions(statePath(), QFile::ReadOwner | QFile::WriteOwner);
}

void MusicPlayer::restoreState()
{
    QFile file(statePath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject state = QJsonDocument::fromJson(file.readAll()).object();
    m_shuffle = state.value(QStringLiteral("shuffle")).toBool();
    m_repeat = state.value(QStringLiteral("repeat")).toInt();
    m_queue = state.value(QStringLiteral("queue")).toArray().toVariantList();
    for (const QJsonValue &o : state.value(QStringLiteral("order")).toArray()) {
        const int i = o.toInt(-1);
        if (i >= 0 && i < m_queue.size())
            m_order.append(i);
    }
    if (m_order.size() != m_queue.size())
        makeOrder(-1);
    const int index = state.value(QStringLiteral("index")).toInt(-1);
    if (index >= 0 && index < m_queue.size()) {
        m_restorePosition = qint64(state.value(QStringLiteral("position")).toDouble());
        load(index, false);
    }
}

} // namespace ginna
