// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVector>

namespace ginna {

// Contrast autofocus for a camera with a focus motor (a V4L2 lens sub-device such as the
// ginna's DW9763): libcamera's simple pipeline has no autofocus, so this moves the lens itself
// and judges each preview frame's sharpness in the focus area. A coarse sweep across the lens's
// range finds the sharpest place roughly, a fine one around it the best; then it watches the
// scene and focuses again when it changes. focusAt() focuses on one place (a tap).
//
// The lens is kept open while the camera runs: the motor lets go of the lens when it is closed.
class FocusController : public QObject
{
    Q_OBJECT

public:
    enum State { Idle, Scanning, Focused, Failed };
    Q_ENUM(State)

    explicit FocusController(QObject *parent = nullptr);
    ~FocusController() override;

    // finds and opens the lens of the camera libcamera calls cameraId (its sensor's device-tree
    // path, "/base/soc@0/cci@1b0c000/i2c-bus@0/camera@2d"); false when it has none
    bool open(const QString &cameraId);
    void close();
    bool isOpen() const { return m_fd >= 0; }

    State state() const { return m_state; }
    // the focus area's centre, 0..1 across the frame (before rotation)
    QPointF point() const { return m_area.center(); }
    // focused on a place someone chose (not the middle)
    bool isSpot() const { return m_spot; }

    // a preview frame (Qt thread)
    void frame(const QImage &image);
    // focus on the middle, then follow the scene
    void focusCenter();
    // focus on the place at x, y (0..1 across the frame, before rotation)
    void focusAt(qreal x, qreal y);

signals:
    void stateChanged();
    void pointChanged();

private:
    enum class Phase { Coarse, Fine };

    void startScan();
    void moveTo(int position);
    void measured(qreal sharpness);
    void finishScan();
    void setState(State state);
    qreal sharpness(const QImage &image, qreal *brightness) const;

    int m_fd = -1;
    int m_min = 0;
    int m_max = 1023;
    int m_position = -1;
    State m_state = Idle;
    QRectF m_area;
    bool m_spot = false;

    // the sweep
    Phase m_phase = Phase::Coarse;
    QVector<int> m_positions;
    int m_index = 0;
    int m_best = -1;
    qreal m_bestSharpness = 0;
    int m_fallingSince = 0;
    QElapsedTimer m_moved;

    // watching the scene once focused
    qreal m_focusedSharpness = 0;
    qreal m_focusedBrightness = 0;
    int m_changedFrames = 0;
    int m_steadyFrames = 0;
    qreal m_lastSharpness = 0;
};

} // namespace ginna
