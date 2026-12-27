// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QAudioOutput;
class QJSEngine;
class QMediaPlayer;
class QQmlEngine;

namespace ginna {

// What is playing: a queue of songs (Track maps: local files or Jellyfin streams) and one
// QMediaPlayer. Lives as long as the shell, so music goes on with the Music app closed.
// QML: the MusicPlayer singleton. A stream is played as it arrives, never saved.
class MusicPlayer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentChanged)
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
    Q_PROPERTY(bool hasSong READ hasSong NOTIFY currentChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(bool buffering READ buffering NOTIFY bufferingChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY shuffleChanged)
    // 0 off, 1 the whole queue, 2 the one song
    Q_PROPERTY(int repeat READ repeat WRITE setRepeat NOTIFY repeatChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    static MusicPlayer *instance();
    static MusicPlayer *create(QQmlEngine *, QJSEngine *);

    QVariantList queue() const { return m_queue; }
    int currentIndex() const { return m_index; }
    QVariantMap current() const;
    bool hasSong() const { return m_index >= 0 && m_index < m_queue.size(); }
    bool playing() const;
    bool buffering() const { return m_buffering; }
    qint64 position() const;
    qint64 duration() const;
    bool shuffle() const { return m_shuffle; }
    void setShuffle(bool on);
    int repeat() const { return m_repeat; }
    void setRepeat(int mode);
    QString error() const { return m_error; }

    // replace the queue with `songs` and play the one at `index` (shuffled: a random one)
    Q_INVOKABLE void playSongs(const QVariantList &songs, int index = 0);
    // after the current song
    Q_INVOKABLE void playNext(const QVariantList &songs);
    // at the end of the queue
    Q_INVOKABLE void addToQueue(const QVariantList &songs);
    Q_INVOKABLE void playAt(int index);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clear();

    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void next();
    // back to the start of the song, or (in its first seconds) the one before
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 ms);

    // a song's entry changed (it was downloaded: play the file from now on)
    void updateSong(const QString &key, const QVariantMap &song);

    // where a song plays from, starting `startMs` in; *seekable false: a stream that cannot seek
    // (a server transcoding it), so seeking asks for it again from the new place
    using UrlResolver = std::function<QUrl(const QVariantMap &song, qint64 startMs, bool *seekable)>;
    void setUrlResolver(const UrlResolver &resolver);

signals:
    void queueChanged();
    void currentChanged();
    void playingChanged();
    void bufferingChanged();
    void positionChanged();
    void durationChanged();
    void shuffleChanged();
    void repeatChanged();
    void errorChanged();
    // for play reports to the song's server: started, at `position` paused or resumed, stopped
    void songStarted(const QVariantMap &song);
    void songProgress(const QVariantMap &song, qint64 position, bool paused);
    void songStopped(const QVariantMap &song, qint64 position);

private:
    explicit MusicPlayer(QObject *parent = nullptr);

    void load(int index, bool start, qint64 startMs = 0);
    QUrl resolve(const QVariantMap &song, qint64 startMs, bool *seekable) const;
    void finished();
    int nextIndex() const;
    void makeOrder(int first);
    void setBuffering(bool on);
    void setError(const QString &error);
    void saveState() const;
    void restoreState();

    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_output = nullptr;
    QVariantList m_queue;
    int m_index = -1;
    QList<int> m_order;          // the play order (shuffle); positions into m_queue
    bool m_shuffle = false;
    int m_repeat = 0;
    bool m_buffering = false;
    QString m_error;
    qint64 m_restorePosition = -1;
    UrlResolver m_resolver;
    qint64 m_offset = 0;      // a stream that cannot seek starts here: position() adds it
    bool m_seekable = true;
};

} // namespace ginna
