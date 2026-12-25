// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

namespace ginna {

class CameraController;

// Draws the camera's newest preview frame, stretched over the item (the QML gives it the
// frame's aspect ratio and turns it upright).
class CameraView : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(ginna::CameraController *camera READ camera WRITE setCamera NOTIFY cameraChanged)

public:
    explicit CameraView(QQuickItem *parent = nullptr);

    CameraController *camera() const { return m_camera; }
    void setCamera(CameraController *camera);

signals:
    void cameraChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *data) override;

private:
    QPointer<CameraController> m_camera;
};

} // namespace ginna
