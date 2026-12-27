// SPDX-License-Identifier: GPL-2.0-only
// libcamera first: Qt's signals/slots/emit macros break its headers
#include <libcamera/libcamera.h>

#include "camera/cameracontroller.h"
#include "camera/focuscontroller.h"
#include "camera/videorecorder.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QImageWriter>
#include <QMutexLocker>
#include <QStandardPaths>
#include <QThread>
#include <QTransform>

#include <algorithm>

#include <sys/mman.h>

namespace ginna {

namespace {

// the preview: 16:9, from the back camera's binned 1920x1080 mode (its widest fast one: 60 fps,
// and a quarter of the full mode's pixels for the software ISP). The ISP's debayering takes a few
// pixels off each edge, so asking for the whole 1920x1080 would pick the full 4208x3120 mode.
// Photos are cropped to the same aspect ratio.
const libcamera::Size previewSize(1904, 1072);
// video mode: the preview is what is recorded, 720p (portrait 720x1280 once upright); the CPU
// encodes it (x264)
const libcamera::Size videoSize(1280, 720);
constexpr qreal maxZoomFactor = 4;
// frames on their way to the recorder; more and the next is dropped
constexpr int maxVideoFramesQueued = 3;
// still frames dropped after the switch to full resolution, for the exposure and white balance
constexpr int stillSkipFrames = 3;
constexpr int stillTimeoutMs = 6000;
constexpr int jpegQuality = 92;

} // namespace

struct CameraController::Mapping
{
    const libcamera::FrameBuffer *buffer = nullptr;
    void *base = MAP_FAILED;
    size_t size = 0;
    const uchar *data = nullptr;
};

CameraController::CameraController(QObject *parent) : QObject(parent)
{
    m_stillTimeout.setSingleShot(true);
    m_stillTimeout.setInterval(stillTimeoutMs);
    connect(&m_stillTimeout, &QTimer::timeout, this, [this] {
        qWarning() << "camera: no still frame";
        stop();
        setCapturing(false);
        emit failed(tr("Couldn't take the photo"));
        update();
    });

    m_focus = new FocusController(this);
    connect(m_focus, &FocusController::pointChanged, this, &CameraController::focusChanged);
    connect(m_focus, &FocusController::stateChanged, this, [this] {
        emit focusChanged();
        if (m_captureWhenFocused && m_focus->state() != FocusController::Scanning) {
            m_captureWhenFocused = false;
            capture();
        }
    });
    // every preview frame is judged for sharpness while it focuses or watches the scene
    connect(this, &CameraController::frameReady, this, [this] {
        if (m_focus->isOpen())
            m_focus->frame(frame());
    });

    m_recorder = new VideoRecorder(this);
    connect(m_recorder, &VideoRecorder::durationChanged, this, &CameraController::recordingTimeChanged);
    connect(m_recorder, &VideoRecorder::failed, this, &CameraController::failed);
    connect(m_recorder, &VideoRecorder::finished, this, [this](const QString &, bool ok) {
        {
            QMutexLocker locker(&m_lock);
            m_recordFrames = false;
        }
        emit recordingChanged();
        emit recordingTimeChanged();
        if (!ok)
            emit failed(tr("Couldn't record the video"));
        findLastPhoto();
        update();
    });

    // the newest photo or video, for the thumbnail; the Photos app can delete them
    QDir().mkpath(photoDirectory());
    m_rollWatcher.addPath(photoDirectory());
    connect(&m_rollWatcher, &QFileSystemWatcher::directoryChanged, this,
            &CameraController::findLastPhoto);
    findLastPhoto();
}

void CameraController::findLastPhoto()
{
    const QDir dir(photoDirectory());
    const QStringList files = dir.entryList({QStringLiteral("*.jpg"), QStringLiteral("*.mp4")},
                                            QDir::Files, QDir::Time);
    const QString last = files.isEmpty() ? QString() : dir.filePath(files.first());
    if (last == m_lastPhoto)
        return;
    m_lastPhoto = last;
    emit lastPhotoChanged();
}

CameraController::~CameraController()
{
    release();
    if (m_manager)
        m_manager->stop();
}

QString CameraController::photoDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
        + QStringLiteral("/Camera Roll");
}

// the camera manager is started on first use: it opens every media device
bool CameraController::ensureManager()
{
    if (m_manager)
        return true;
    m_manager = std::make_unique<libcamera::CameraManager>();
    if (m_manager->start() < 0) {
        qWarning() << "camera: libcamera does not start";
        m_manager.reset();
        return false;
    }
    for (const std::shared_ptr<libcamera::Camera> &camera : m_manager->cameras()) {
        const auto location = camera->properties().get(libcamera::properties::Location);
        if (location == libcamera::properties::CameraLocationFront && m_frontId.empty())
            m_frontId = camera->id();
        else if (location == libcamera::properties::CameraLocationBack && m_backId.empty())
            m_backId = camera->id();
    }
    if (m_backId.empty() && !m_frontId.empty())
        m_front = true;
    m_available = !m_backId.empty() || !m_frontId.empty();
    m_hasFront = !m_frontId.empty() && !m_backId.empty();
    emit availableChanged();
    return m_available;
}

void CameraController::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    emit activeChanged();
    update();
}

void CameraController::setFront(bool front)
{
    if (m_front == front || m_capturing || isRecording())
        return;
    m_front = front;
    emit frontChanged();
    release();
    update();
}

void CameraController::setVideo(bool video)
{
    if (m_video == video || m_capturing || isRecording())
        return;
    m_video = video;
    emit videoChanged();
    // the stream changes size
    stop();
    update();
}

void CameraController::setZoom(qreal zoom)
{
    zoom = std::clamp(zoom, qreal(1), maxZoomFactor);
    if (qFuzzyCompare(m_zoom, zoom))
        return;
    m_zoom = zoom;
    m_recorder->setZoom(zoom);
    emit zoomChanged();
}

qreal CameraController::maxZoom()
{
    return maxZoomFactor;
}

bool CameraController::isRecording() const
{
    return m_recorder && m_recorder->isRecording();
}

qint64 CameraController::recordingTime() const
{
    return m_recorder->duration();
}

void CameraController::update()
{
    if (m_capturing)
        return;
    if (!m_active) {
        stopRecording();
        release();
        return;
    }
    if (!ensureManager() || m_running)
        return;
    if (!start(Mode::Preview))
        emit failed(tr("The camera didn't start"));
}

bool CameraController::start(Mode mode)
{
    using namespace libcamera;

    if (!m_camera) {
        const std::string &id = m_front ? m_frontId : m_backId;
        m_camera = m_manager->get(id);
        if (!m_camera || m_camera->acquire() < 0) {
            qWarning() << "camera: can't acquire" << QString::fromStdString(id);
            m_camera.reset();
            return false;
        }
        m_camera->requestCompleted.connect(this, &CameraController::requestCompleted);
        const int rotation = m_camera->properties().get(properties::Rotation).value_or(0);
        if (rotation != m_rotation) {
            // the front and back cameras turn differently, their frames may be the same size
            m_rotation = rotation;
            emit frameSizeChanged();
        }
        // its focus motor, held for as long as the camera is
        if (m_focus->open(QString::fromStdString(m_camera->id())))
            emit focusChanged();
    }

    const StreamRole role = mode == Mode::Preview ? StreamRole::Viewfinder : StreamRole::StillCapture;
    m_config = m_camera->generateConfiguration({role});
    if (!m_config || m_config->empty()) {
        qWarning() << "camera: no configuration";
        return false;
    }
    StreamConfiguration &cfg = m_config->at(0);
    cfg.pixelFormat = formats::ABGR8888;
    if (mode == Mode::Preview)
        cfg.size = m_video ? videoSize : previewSize;
    else
        cfg.size = cfg.formats().range(cfg.pixelFormat).max;
    if (m_config->validate() == CameraConfiguration::Invalid
        || cfg.pixelFormat != formats::ABGR8888 || m_camera->configure(m_config.get()) < 0) {
        qWarning() << "camera: can't configure" << QString::fromStdString(cfg.toString());
        m_config.reset();
        return false;
    }
    m_stream = cfg.stream();

    m_allocator = std::make_unique<FrameBufferAllocator>(m_camera);
    if (m_allocator->allocate(m_stream) < 0) {
        qWarning() << "camera: no buffers";
        stop();
        return false;
    }
    for (const std::unique_ptr<FrameBuffer> &buffer : m_allocator->buffers(m_stream)) {
        const FrameBuffer::Plane &plane = buffer->planes().front();
        Mapping mapping;
        mapping.buffer = buffer.get();
        mapping.size = plane.offset + plane.length;
        mapping.base = mmap(nullptr, mapping.size, PROT_READ, MAP_SHARED, plane.fd.get(), 0);
        if (mapping.base == MAP_FAILED) {
            qWarning() << "camera: can't map a buffer";
            stop();
            return false;
        }
        mapping.data = static_cast<const uchar *>(mapping.base) + plane.offset;
        m_mappings.push_back(mapping);

        std::unique_ptr<Request> request = m_camera->createRequest();
        if (!request || request->addBuffer(m_stream, buffer.get()) < 0) {
            stop();
            return false;
        }
        m_requests.push_back(std::move(request));
    }

    {
        QMutexLocker locker(&m_lock);
        m_mode = mode;
        m_skip = stillSkipFrames;
        m_streamSize = QSize(int(cfg.size.width), int(cfg.size.height));
        m_stride = int(cfg.stride);
        m_streaming = true;
    }
    if (m_camera->start() < 0) {
        qWarning() << "camera: can't start";
        stop();
        return false;
    }
    for (const std::unique_ptr<Request> &request : m_requests)
        m_camera->queueRequest(request.get());

    if (mode == Mode::Preview) {
        if (m_frameSize != m_streamSize) {
            m_frameSize = m_streamSize;
            emit frameSizeChanged();
        }
        setRunning(true);
    }
    return true;
}

void CameraController::stop()
{
    {
        QMutexLocker locker(&m_lock);
        m_streaming = false;
    }
    if (m_camera)
        m_camera->stop();
    m_requests.clear();
    for (const Mapping &mapping : m_mappings)
        munmap(mapping.base, mapping.size);
    m_mappings.clear();
    if (m_allocator && m_stream)
        m_allocator->free(m_stream);
    m_allocator.reset();
    m_config.reset();
    m_stream = nullptr;
    setRunning(false);
}

void CameraController::release()
{
    m_stillTimeout.stop();
    m_captureWhenFocused = false;
    stop();
    if (m_focus->isOpen()) {
        m_focus->close();
        emit focusChanged();
    }
    if (m_camera) {
        m_camera->requestCompleted.disconnect(this);
        m_camera->release();
        m_camera.reset();
    }
    {
        QMutexLocker locker(&m_lock);
        m_frame = QImage();
    }
}

// libcamera's thread
void CameraController::requestCompleted(libcamera::Request *request)
{
    using namespace libcamera;

    if (request->status() == Request::RequestCancelled)
        return;
    const FrameBuffer *buffer = request->buffers().begin()->second;

    QMutexLocker locker(&m_lock);
    if (!m_streaming)
        return;
    const Mapping *mapping = nullptr;
    for (const Mapping &m : m_mappings) {
        if (m.buffer == buffer) {
            mapping = &m;
            break;
        }
    }
    if (mapping && buffer->metadata().status == FrameMetadata::FrameSuccess) {
        // DRM ABGR8888 is R, G, B, A in memory; the alpha is not meaningful
        const QImage view(mapping->data, m_streamSize.width(), m_streamSize.height(), m_stride,
                          QImage::Format_RGBX8888);
        if (m_mode == Mode::Preview) {
            m_frame = view.copy();
            if (m_recordFrames && m_videoFramesQueued < maxVideoFramesQueued) {
                m_videoFramesQueued++;
                const QImage frame = m_frame;
                const qint64 timestamp = qint64(buffer->metadata().timestamp);
                QMetaObject::invokeMethod(this, [this, frame, timestamp] {
                    addVideoFrame(frame, timestamp);
                }, Qt::QueuedConnection);
            }
            if (!m_framePending) {
                m_framePending = true;
                QMetaObject::invokeMethod(this, [this] {
                    {
                        QMutexLocker locker(&m_lock);
                        m_framePending = false;
                    }
                    emit frameReady();
                }, Qt::QueuedConnection);
            }
        } else if (m_skip > 0) {
            m_skip--;
        } else {
            const QImage still = view.copy();
            m_streaming = false;
            QMetaObject::invokeMethod(this, [this, still] { stillTaken(still); },
                                      Qt::QueuedConnection);
            return;
        }
    }
    request->reuse(Request::ReuseBuffers);
    m_camera->queueRequest(request);
}

QImage CameraController::frame() const
{
    QMutexLocker locker(&m_lock);
    return m_frame;
}

void CameraController::addVideoFrame(const QImage &frame, qint64 timestamp)
{
    m_videoFramesQueued--;
    m_recorder->addFrame(frame, timestamp);
}

void CameraController::startRecording()
{
    if (!m_video || !m_running || isRecording())
        return;
    // Windows Phone's names: WP_20261224_06_10_33_Pro.mp4
    const QString path = photoDirectory() + QStringLiteral("/WP_")
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HH_mm_ss"))
        + QStringLiteral("_Pro.mp4");
    if (!m_recorder->start(path, m_frameSize, m_rotation, m_zoom)) {
        emit failed(tr("Couldn't record the video"));
        return;
    }
    {
        QMutexLocker locker(&m_lock);
        m_recordFrames = true;
    }
    emit recordingChanged();
}

void CameraController::stopRecording()
{
    if (!isRecording())
        return;
    {
        QMutexLocker locker(&m_lock);
        m_recordFrames = false;
    }
    m_recorder->stop();
}

bool CameraController::canFocus() const
{
    return m_focus->isOpen();
}

int CameraController::focusState() const
{
    return m_focus->state();
}

QPointF CameraController::focusPoint() const
{
    return m_focus->point();
}

bool CameraController::focusSpot() const
{
    return m_focus->isSpot();
}

void CameraController::focusAt(qreal x, qreal y)
{
    if (m_running && !m_capturing)
        m_focus->focusAt(x, y);
}

void CameraController::capture()
{
    if (!m_running || m_capturing || m_video)
        return;
    if (m_focus->state() == FocusController::Scanning) {
        m_captureWhenFocused = true;
        return;
    }
    setCapturing(true);
    stop();
    if (!start(Mode::Still)) {
        setCapturing(false);
        emit failed(tr("Couldn't take the photo"));
        update();
        return;
    }
    m_stillTimeout.start();
}

void CameraController::stillTaken(const QImage &image)
{
    m_stillTimeout.stop();
    emit shutter();
    stop();
    // the preview comes back while the photo is written
    m_capturing = false;
    update();
    m_capturing = true;
    savePhoto(image);
}

void CameraController::savePhoto(const QImage &image)
{
    const int rotation = m_rotation;
    const QSize aspect = m_frameSize;
    const qreal zoom = m_zoom;
    const QString dir = photoDirectory();
    // Windows Phone's names: WP_20261224_06_10_33_Pro.jpg
    const QString path = dir + QStringLiteral("/WP_")
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HH_mm_ss"))
        + QStringLiteral("_Pro.jpg");
    QThread *thread = QThread::create([image, rotation, aspect, zoom, dir, path] {
        QDir().mkpath(dir);
        // what the preview showed: the middle of the frame at the preview's aspect ratio
        QRect crop = image.rect();
        if (aspect.isValid()) {
            const QSize size = aspect.scaled(image.size(), Qt::KeepAspectRatio);
            crop = QRect(QPoint((image.width() - size.width()) / 2,
                                (image.height() - size.height()) / 2), size);
        }
        // and the zoom: the middle of that
        if (zoom > 1.01) {
            const QSize size = (QSizeF(crop.size()) / zoom).toSize();
            crop = QRect(crop.center() - QPoint(size.width() / 2, size.height() / 2), size);
        }
        QImage upright = image.copy(crop).convertToFormat(QImage::Format_RGB888);
        if (rotation)
            upright = upright.transformed(QTransform().rotate(rotation));
        // written under another name first: the camera roll shows only whole photos
        const QString part = path + QStringLiteral(".part");
        QImageWriter writer(part, "jpg");
        writer.setQuality(jpegQuality);
        if (!writer.write(upright) || !QFile::rename(part, path)) {
            qWarning() << "camera: can't save" << path << writer.errorString();
            QFile::remove(part);
        }
    });
    connect(thread, &QThread::finished, this, [this, thread] {
        thread->deleteLater();
        findLastPhoto();
        setCapturing(false);
    });
    thread->start();
}

void CameraController::setRunning(bool running)
{
    if (m_running == running)
        return;
    m_running = running;
    emit runningChanged();
}

void CameraController::setCapturing(bool capturing)
{
    if (m_capturing == capturing)
        return;
    m_capturing = capturing;
    emit capturingChanged();
}

} // namespace ginna
