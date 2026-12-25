// SPDX-License-Identifier: GPL-2.0-only
#include "camera/videorecorder.h"

#include <QAudioDevice>
#include <QAudioInput>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageWriter>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QMediaFormat>
#include <QMediaRecorder>
#include <QTransform>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoFrameFormat>
#include <QVideoFrameInput>

namespace ginna {

namespace {

constexpr qreal frameRate = 30;
constexpr int thumbnailWidth = 320;

} // namespace

VideoRecorder::VideoRecorder(QObject *parent) : QObject(parent) {}

VideoRecorder::~VideoRecorder()
{
    release();
}

QString VideoRecorder::thumbnailPath(const QString &video)
{
    const QFileInfo info(video);
    return info.absolutePath() + QStringLiteral("/.thumbnails/") + info.fileName()
        + QStringLiteral(".jpg");
}

bool VideoRecorder::start(const QString &path, QSize frameSize, int rotation, qreal zoom)
{
    if (m_session)
        return false;
    m_path = path;
    m_frameSize = frameSize;
    m_rotation = rotation;
    m_zoom = zoom;
    m_firstTimestamp = -1;
    m_lastTimestamp = -1;
    m_failed = false;
    m_stopping = false;
    m_dropped = 0;

    const QSize upright = rotation % 180 ? frameSize.transposed() : frameSize;
    QVideoFrameFormat format(upright, QVideoFrameFormat::Format_RGBX8888);
    format.setStreamFrameRate(frameRate);

    m_session = new QMediaCaptureSession(this);
    m_input = new QVideoFrameInput(format, this);
    m_session->setVideoFrameInput(m_input);
    if (!QMediaDevices::defaultAudioInput().isNull()) {
        m_audio = new QAudioInput(this);
        m_session->setAudioInput(m_audio);
    }
    m_recorder = new QMediaRecorder(this);
    m_session->setRecorder(m_recorder);

    QMediaFormat mediaFormat(QMediaFormat::MPEG4);
    mediaFormat.setVideoCodec(QMediaFormat::VideoCodec::H264);
    mediaFormat.setAudioCodec(QMediaFormat::AudioCodec::AAC);
    m_recorder->setMediaFormat(mediaFormat);
    m_recorder->setVideoResolution(upright);
    m_recorder->setVideoFrameRate(frameRate);
    m_recorder->setQuality(QMediaRecorder::NormalQuality);
    m_recorder->setEncodingMode(QMediaRecorder::ConstantQualityEncoding);
    m_recorder->setOutputLocation(QUrl::fromLocalFile(path));

    connect(m_recorder, &QMediaRecorder::durationChanged, this, &VideoRecorder::durationChanged);
    connect(m_recorder, &QMediaRecorder::errorOccurred, this,
            [this](QMediaRecorder::Error, const QString &message) {
        qWarning() << "camera: recording failed:" << message;
        m_failed = true;
        emit failed(tr("Couldn't record the video"));
        stop();
    });
    connect(m_recorder, &QMediaRecorder::recorderStateChanged, this,
            [this](QMediaRecorder::RecorderState state) {
        if (state == QMediaRecorder::StoppedState && m_stopping)
            finish();
    });

    QDir().mkpath(QFileInfo(path).absolutePath());
    m_recorder->record();
    return true;
}

void VideoRecorder::stop()
{
    if (!m_session || m_stopping)
        return;
    m_stopping = true;
    if (m_recorder->recorderState() == QMediaRecorder::StoppedState) {
        // never started (no frame came or it failed at once)
        finish();
        return;
    }
    m_recorder->stop();
}

void VideoRecorder::finish()
{
    const QString path = m_path;
    const bool ok = !m_failed && m_firstTimestamp >= 0 && QFileInfo(path).size() > 0;
    if (!ok) {
        QFile::remove(path);
        QFile::remove(thumbnailPath(path));
    }
    if (m_dropped)
        qInfo() << "camera: video frames dropped:" << m_dropped;
    release();
    emit finished(path, ok);
}

qint64 VideoRecorder::duration() const
{
    return m_recorder ? m_recorder->duration() : 0;
}

void VideoRecorder::release()
{
    // children of this object: deleted later, the recorder may still be inside a signal
    for (QObject *object : std::initializer_list<QObject *>{m_recorder, m_input, m_audio, m_session}) {
        if (object)
            object->deleteLater();
    }
    m_recorder = nullptr;
    m_input = nullptr;
    m_audio = nullptr;
    m_session = nullptr;
}

// the zoomed middle of the frame, upright
QImage VideoRecorder::prepare(const QImage &frame) const
{
    QImage image = frame;
    if (m_zoom > 1.01) {
        const QSize size = (QSizeF(frame.size()) / m_zoom).toSize();
        const QRect crop(QPoint((frame.width() - size.width()) / 2,
                                (frame.height() - size.height()) / 2), size);
        image = frame.copy(crop).scaled(frame.size(), Qt::IgnoreAspectRatio,
                                        Qt::FastTransformation);
    }
    if (m_rotation)
        image = image.transformed(QTransform().rotate(m_rotation));
    return image;
}

void VideoRecorder::addFrame(const QImage &frame, qint64 timestamp)
{
    if (!m_session || m_stopping || frame.size() != m_frameSize)
        return;
    if (m_firstTimestamp < 0) {
        m_firstTimestamp = timestamp;
    } else if (timestamp <= m_lastTimestamp) {
        return;
    }

    const QImage image = prepare(frame);
    if (timestamp == m_firstTimestamp) {
        const QString thumbnail = thumbnailPath(m_path);
        QDir().mkpath(QFileInfo(thumbnail).absolutePath());
        QImageWriter writer(thumbnail, "jpg");
        writer.setQuality(85);
        writer.write(image.scaledToWidth(thumbnailWidth, Qt::SmoothTransformation)
                         .convertToFormat(QImage::Format_RGB888));
    }

    QVideoFrame videoFrame(image);
    const qint64 start = (timestamp - m_firstTimestamp) / 1000;
    videoFrame.setStartTime(start);
    videoFrame.setEndTime(start + qint64(1000000 / frameRate));
    if (m_input->sendVideoFrame(videoFrame))
        m_lastTimestamp = timestamp;
    else
        m_dropped++;   // the encoder is behind
}

} // namespace ginna
