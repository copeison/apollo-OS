// SPDX-License-Identifier: GPL-2.0-only
#include "camera/focuscontroller.h"

#include <QDebug>
#include <QDir>
#include <QFile>

#include <algorithm>
#include <cmath>

#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace ginna {

namespace {

// the ginna's rear module (from its EEPROM's calibration): infinity near 450 (lower on some units), the closest
// focus (7 cm) near 825 of the motor's 0..1023. Sweeps go a little past both.
constexpr int lensFar = 280;
constexpr int lensNear = 880;
constexpr int coarseStep = 40;
constexpr int fineStep = 10;
// how long the lens takes to move and the frame after it to be exposed and delivered
constexpr int settleMs = 110;
// the focus area: a fifth of the frame's width, as tall as it is wide on the upright picture
constexpr qreal areaSize = 0.2;
// the sweep stops once the sharpness has fallen this far from the best for this many places
constexpr qreal fallOff = 0.75;
constexpr int fallingPlaces = 3;
// the scene changed: sharpness or brightness this far from when focused, for this many frames,
// and then steady for this many before focusing again
constexpr qreal changedBy = 0.35;
constexpr int changedFramesNeeded = 12;
constexpr int steadyFramesNeeded = 8;

// a device-tree property holding one phandle, as a number (0: none)
quint32 phandleAt(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray bytes = file.read(4);
    if (bytes.size() != 4)
        return 0;
    return quint32(uchar(bytes[0])) << 24 | quint32(uchar(bytes[1])) << 16
        | quint32(uchar(bytes[2])) << 8 | quint32(uchar(bytes[3]));
}

// the lens sub-device of the camera libcamera calls id (its sensor's device-tree path): the one
// the sensor's lens-focus property points at, under /dev
QString lensOf(const QString &cameraId)
{
    const quint32 lens = phandleAt(QStringLiteral("/sys/firmware/devicetree") + cameraId
                                   + QStringLiteral("/lens-focus"));
    if (!lens)
        return {};
    const QDir dir(QStringLiteral("/sys/class/video4linux"));
    for (const QString &entry : dir.entryList({QStringLiteral("v4l-subdev*")}, QDir::Dirs | QDir::System)) {
        if (phandleAt(dir.filePath(entry + QStringLiteral("/device/of_node/phandle"))) == lens)
            return QStringLiteral("/dev/") + entry;
    }
    return {};
}

} // namespace

FocusController::FocusController(QObject *parent) : QObject(parent)
{
    m_area = QRectF(0.5 - areaSize / 2, 0.5 - areaSize / 2, areaSize, areaSize);
}

FocusController::~FocusController()
{
    close();
}

bool FocusController::open(const QString &cameraId)
{
    if (m_fd >= 0)
        return true;
    const QString path = lensOf(cameraId);
    if (path.isEmpty())
        return false;
    m_fd = ::open(path.toLocal8Bit().constData(), O_RDWR | O_CLOEXEC);
    if (m_fd < 0) {
        qWarning() << "camera: can't open the lens" << path;
        return false;
    }
    v4l2_queryctrl query = {};
    query.id = V4L2_CID_FOCUS_ABSOLUTE;
    if (ioctl(m_fd, VIDIOC_QUERYCTRL, &query) < 0) {
        qWarning() << "camera:" << path << "has no focus control";
        close();
        return false;
    }
    m_min = std::max(int(query.minimum), lensFar);
    m_max = std::min(int(query.maximum), lensNear);
    m_position = -1;
    focusCenter();
    return true;
}

void FocusController::close()
{
    if (m_fd >= 0)
        ::close(m_fd);
    m_fd = -1;
    setState(Idle);
}

void FocusController::focusCenter()
{
    m_spot = false;
    m_area = QRectF(0.5 - areaSize / 2, 0.5 - areaSize / 2, areaSize, areaSize);
    emit pointChanged();
    startScan();
}

void FocusController::focusAt(qreal x, qreal y)
{
    if (m_fd < 0)
        return;
    m_spot = true;
    const qreal w = areaSize, h = areaSize;
    m_area = QRectF(std::clamp(x - w / 2, 0.0, 1 - w), std::clamp(y - h / 2, 0.0, 1 - h), w, h);
    emit pointChanged();
    startScan();
}

void FocusController::startScan()
{
    if (m_fd < 0)
        return;
    m_phase = Phase::Coarse;
    m_positions.clear();
    for (int p = m_min; p <= m_max; p += coarseStep)
        m_positions.append(p);
    if (m_positions.last() != m_max)
        m_positions.append(m_max);
    m_index = 0;
    m_best = -1;
    m_bestSharpness = 0;
    m_fallingSince = 0;
    setState(Scanning);
    moveTo(m_positions.first());
}

void FocusController::moveTo(int position)
{
    v4l2_control control = {};
    control.id = V4L2_CID_FOCUS_ABSOLUTE;
    control.value = position;
    if (ioctl(m_fd, VIDIOC_S_CTRL, &control) < 0)
        qWarning() << "camera: can't move the lens to" << position;
    m_position = position;
    m_moved.start();
}

void FocusController::frame(const QImage &image)
{
    if (m_fd < 0 || image.isNull())
        return;
    if (m_state == Scanning) {
        if (m_moved.elapsed() < settleMs)
            return;
        qreal brightness = 0;
        measured(sharpness(image, &brightness));
        return;
    }
    if (m_state != Focused && m_state != Failed)
        return;

    // watching: a different scene, then steady again, is focused again
    qreal brightness = 0;
    const qreal s = sharpness(image, &brightness);
    if (m_focusedSharpness <= 0) {
        // what to watch the scene against: the first frame with the lens settled at the best
        if (m_moved.elapsed() >= settleMs) {
            m_focusedSharpness = std::max(s, 1e-6);
            m_focusedBrightness = brightness;
        }
        return;
    }
    const bool changed = (std::abs(s - m_focusedSharpness) > changedBy * m_focusedSharpness
            || std::abs(brightness - m_focusedBrightness) > changedBy * std::max(m_focusedBrightness, 16.0));
    if (m_changedFrames < changedFramesNeeded) {
        m_changedFrames = changed ? m_changedFrames + 1 : 0;
        return;
    }
    // changed: wait until it holds still
    const bool steady = m_lastSharpness > 0 && std::abs(s - m_lastSharpness) < 0.08 * m_lastSharpness;
    m_lastSharpness = s;
    m_steadyFrames = steady ? m_steadyFrames + 1 : 0;
    if (m_steadyFrames >= steadyFramesNeeded) {
        // a chosen place is let go once the scene moves on
        if (m_spot)
            focusCenter();
        else
            startScan();
    }
}

void FocusController::measured(qreal sharpness)
{
    if (sharpness > m_bestSharpness) {
        m_bestSharpness = sharpness;
        m_best = m_position;
        m_fallingSince = 0;
    } else if (m_phase == Phase::Coarse && m_best >= 0 && sharpness < fallOff * m_bestSharpness) {
        // well past the peak: the rest of the sweep is only further from it
        if (++m_fallingSince >= fallingPlaces) {
            m_index = m_positions.size();
        }
    }
    if (++m_index < m_positions.size()) {
        moveTo(m_positions.at(m_index));
        return;
    }
    if (m_phase == Phase::Coarse && m_best >= 0) {
        // the fine sweep, around the best of the coarse one
        m_phase = Phase::Fine;
        const int centre = m_best;
        m_positions.clear();
        for (int p = std::max(m_min, centre - coarseStep + fineStep);
             p <= std::min(m_max, centre + coarseStep - fineStep); p += fineStep)
            m_positions.append(p);
        m_index = 0;
        moveTo(m_positions.first());
        return;
    }
    finishScan();
}

void FocusController::finishScan()
{
    if (m_best < 0) {
        setState(Failed);
        return;
    }
    qDebug() << "camera: focused at" << m_best << "sharpness" << m_bestSharpness;
    moveTo(m_best);
    m_focusedSharpness = 0;
    m_changedFrames = 0;
    m_steadyFrames = 0;
    m_lastSharpness = 0;
    setState(Focused);
}

void FocusController::setState(State state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}

// gradient energy of the green channel in the focus area, over its brightness (so a change in
// exposure is not taken for a change in focus); every other pixel, in both directions
qreal FocusController::sharpness(const QImage &image, qreal *brightness) const
{
    const int w = image.width(), h = image.height();
    // the area is square on the picture: the frame is wider than tall
    const qreal aspect = qreal(h) / w;
    const QRectF area(m_area.center().x() - m_area.width() * aspect / 2,
                      m_area.center().y() - m_area.height() / 2,
                      m_area.width() * aspect, m_area.height());
    const int x0 = std::clamp(int(area.left() * w), 0, w - 3);
    const int x1 = std::clamp(int(area.right() * w), x0 + 3, w - 2);
    const int y0 = std::clamp(int(area.top() * h), 0, h - 3);
    const int y1 = std::clamp(int(area.bottom() * h), y0 + 3, h - 2);
    const int stride = int(image.bytesPerLine());
    const uchar *bits = image.constBits();
    // RGBX8888: green is the second byte of each pixel
    quint64 energy = 0, sum = 0, count = 0;
    for (int y = y0; y < y1; y += 2) {
        const uchar *row = bits + qsizetype(y) * stride;
        const uchar *below = row + 2 * stride;
        for (int x = x0; x < x1; x += 2) {
            const int g = row[x * 4 + 1];
            const int dx = row[(x + 2) * 4 + 1] - g;
            const int dy = below[x * 4 + 1] - g;
            energy += quint64(dx * dx + dy * dy);
            sum += quint64(g);
            count++;
        }
    }
    if (!count)
        return 0;
    const qreal mean = qreal(sum) / count;
    if (brightness)
        *brightness = mean;
    return qreal(energy) / count / std::max(mean, 8.0);
}

} // namespace ginna
