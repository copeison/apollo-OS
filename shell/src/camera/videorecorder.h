// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QImage>
#include <QObject>
#include <QSize>
#include <QString>

class QAudioInput;
class QMediaCaptureSession;
class QMediaRecorder;
class QVideoFrameInput;

namespace ginna {

// Records the camera's preview frames, with the microphone, to an H.264/AAC MP4 through Qt
// Multimedia (FFmpeg). The frames come in as the sensor gives them; the recorder crops them to
// the zoom, turns them upright and stamps them with the sensor's time. The first frame is also
// saved as the video's thumbnail (thumbnailPath()).
class VideoRecorder : public QObject
{
    Q_OBJECT

public:
    explicit VideoRecorder(QObject *parent = nullptr);
    ~VideoRecorder() override;

    // frameSize: the frames' size before rotation; rotation: clockwise degrees to upright
    bool start(const QString &path, QSize frameSize, int rotation, qreal zoom);
    void stop();
    bool isRecording() const { return m_session != nullptr; }
    void setZoom(qreal zoom) { m_zoom = zoom; }
    qint64 duration() const;   // ms

    // a frame from the camera (Qt thread); timestamp in ns, from the sensor
    void addFrame(const QImage &frame, qint64 timestamp);

    // where the thumbnail of a video is kept: <dir>/.thumbnails/<name>.jpg
    static QString thumbnailPath(const QString &video);

signals:
    void durationChanged();
    // the file is complete (or the recording failed and the file is gone)
    void finished(const QString &path, bool ok);
    void failed(const QString &message);

private:
    QImage prepare(const QImage &frame) const;
    void finish();               // the recording is over: report it, drop the session
    void release();

    QMediaCaptureSession *m_session = nullptr;
    QVideoFrameInput *m_input = nullptr;
    QMediaRecorder *m_recorder = nullptr;
    QAudioInput *m_audio = nullptr;
    QString m_path;
    QSize m_frameSize;
    int m_rotation = 0;
    qreal m_zoom = 1;
    qint64 m_firstTimestamp = -1;
    qint64 m_lastTimestamp = -1;
    bool m_failed = false;
    bool m_stopping = false;
    int m_dropped = 0;
};

} // namespace ginna
