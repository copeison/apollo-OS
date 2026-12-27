// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QFileSystemWatcher>
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace libcamera {
class Camera;
class CameraConfiguration;
class CameraManager;
class FrameBufferAllocator;
class Request;
class Stream;
} // namespace libcamera

namespace ginna {

class FocusController;
class VideoRecorder;

// The phone's cameras through libcamera (the simple pipeline with its software ISP). The camera
// app sets active while it is in the foreground; the controller then runs a preview of the front
// or back camera, whose latest frame a CameraView draws. capture() takes a photo at the full
// resolution and saves it as a JPEG under ~/Pictures/Camera Roll; in video mode
// startRecording() records the preview (720p) with sound to an MP4 there. The zoom is digital:
// photos and videos are cropped to it.
class CameraController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Camera)
    QML_SINGLETON
    // a camera to use exists
    Q_PROPERTY(bool available READ isAvailable NOTIFY availableChanged)
    Q_PROPERTY(bool hasFront READ hasFront NOTIFY availableChanged)
    // the app wants the preview (it is in the foreground)
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    // the front camera instead of the back one
    Q_PROPERTY(bool front READ isFront WRITE setFront NOTIFY frontChanged)
    // frames are coming
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)
    // the preview frame's size, before rotation
    Q_PROPERTY(QSize frameSize READ frameSize NOTIFY frameSizeChanged)
    // clockwise degrees that turn a frame upright on the portrait screen
    Q_PROPERTY(int rotation READ rotation NOTIFY frameSizeChanged)
    // a photo is being taken or saved
    Q_PROPERTY(bool capturing READ isCapturing NOTIFY capturingChanged)
    // the newest photo or video in the camera roll, a path
    Q_PROPERTY(QString lastPhoto READ lastPhoto NOTIFY lastPhotoChanged)
    // video mode: the shutter records
    Q_PROPERTY(bool video READ isVideo WRITE setVideo NOTIFY videoChanged)
    Q_PROPERTY(bool recording READ isRecording NOTIFY recordingChanged)
    // ms recorded so far
    Q_PROPERTY(qint64 recordingTime READ recordingTime NOTIFY recordingTimeChanged)
    // digital zoom, 1 to maxZoom
    Q_PROPERTY(qreal zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    Q_PROPERTY(qreal maxZoom READ maxZoom CONSTANT)
    // autofocus (FocusController): the camera has a focus motor
    Q_PROPERTY(bool canFocus READ canFocus NOTIFY focusChanged)
    // 0 idle, 1 focusing, 2 focused, 3 found nothing sharp
    Q_PROPERTY(int focusState READ focusState NOTIFY focusChanged)
    // where it focuses, 0..1 across the frame (before rotation)
    Q_PROPERTY(QPointF focusPoint READ focusPoint NOTIFY focusChanged)
    // on a place someone tapped (not the middle)
    Q_PROPERTY(bool focusSpot READ focusSpot NOTIFY focusChanged)

public:
    explicit CameraController(QObject *parent = nullptr);
    ~CameraController() override;

    bool isAvailable() const { return m_available; }
    bool hasFront() const { return m_hasFront; }
    bool isActive() const { return m_active; }
    void setActive(bool active);
    bool isFront() const { return m_front; }
    void setFront(bool front);
    bool isRunning() const { return m_running; }
    QSize frameSize() const { return m_frameSize; }
    int rotation() const { return m_rotation; }
    bool isCapturing() const { return m_capturing; }
    QString lastPhoto() const { return m_lastPhoto; }
    bool isVideo() const { return m_video; }
    void setVideo(bool video);
    bool isRecording() const;
    qint64 recordingTime() const;
    qreal zoom() const { return m_zoom; }
    void setZoom(qreal zoom);
    static qreal maxZoom();

    // the newest preview frame (any thread)
    QImage frame() const;

    bool canFocus() const;
    int focusState() const;
    QPointF focusPoint() const;
    bool focusSpot() const;
    // focus on the place at x, y (0..1 across the frame, before rotation)
    Q_INVOKABLE void focusAt(qreal x, qreal y);

    Q_INVOKABLE void capture();
    Q_INVOKABLE void startRecording();
    Q_INVOKABLE void stopRecording();

    // where photos go
    static QString photoDirectory();

signals:
    void availableChanged();
    void activeChanged();
    void frontChanged();
    void runningChanged();
    void frameSizeChanged();
    void capturingChanged();
    void lastPhotoChanged();
    void videoChanged();
    void recordingChanged();
    void recordingTimeChanged();
    void zoomChanged();
    void focusChanged();
    // a new preview frame (emitted on the Qt thread)
    void frameReady();
    // the shutter fired: the still frame is in
    void shutter();
    void failed(const QString &message);

private:
    enum class Mode { Preview, Still };
    struct Mapping;

    bool ensureManager();
    void update();               // start or stop to match active/front
    bool start(Mode mode);
    void stop();
    void release();              // stop and give the camera back
    void requestCompleted(libcamera::Request *request);   // libcamera's thread
    void stillTaken(const QImage &image);                 // Qt thread
    void savePhoto(const QImage &image);
    void setRunning(bool running);
    void setCapturing(bool capturing);
    void findLastPhoto();
    void addVideoFrame(const QImage &frame, qint64 timestamp);   // Qt thread

    std::unique_ptr<libcamera::CameraManager> m_manager;
    std::shared_ptr<libcamera::Camera> m_camera;
    std::unique_ptr<libcamera::CameraConfiguration> m_config;
    std::unique_ptr<libcamera::FrameBufferAllocator> m_allocator;
    std::vector<std::unique_ptr<libcamera::Request>> m_requests;
    std::vector<Mapping> m_mappings;
    libcamera::Stream *m_stream = nullptr;

    // shared with libcamera's thread
    mutable QMutex m_lock;
    bool m_streaming = false;     // requests are requeued
    Mode m_mode = Mode::Preview;
    int m_skip = 0;               // still frames to drop while the exposure settles
    QImage m_frame;
    QSize m_streamSize;
    int m_stride = 0;
    bool m_recordFrames = false;  // frames go to the recorder too
    std::atomic<int> m_videoFramesQueued{0};

    bool m_available = false;
    bool m_hasFront = false;
    bool m_active = false;
    bool m_front = false;
    bool m_running = false;
    bool m_capturing = false;
    bool m_framePending = false;
    QSize m_frameSize;
    int m_rotation = 0;
    std::string m_backId;
    std::string m_frontId;
    QString m_lastPhoto;
    QTimer m_stillTimeout;
    bool m_video = false;
    qreal m_zoom = 1;
    VideoRecorder *m_recorder = nullptr;
    FocusController *m_focus = nullptr;
    // the shutter was pressed while it was focusing: the photo is taken once it is done
    bool m_captureWhenFocused = false;
    QFileSystemWatcher m_rollWatcher;
};

} // namespace ginna
