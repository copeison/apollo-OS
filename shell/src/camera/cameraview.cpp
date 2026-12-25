// SPDX-License-Identifier: GPL-2.0-only
#include "camera/cameraview.h"

#include "camera/cameracontroller.h"

#include <QQuickWindow>
#include <QSGSimpleTextureNode>

namespace ginna {

CameraView::CameraView(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
}

void CameraView::setCamera(CameraController *camera)
{
    if (m_camera == camera)
        return;
    if (m_camera)
        disconnect(m_camera, nullptr, this, nullptr);
    m_camera = camera;
    if (m_camera)
        connect(m_camera, &CameraController::frameReady, this, &QQuickItem::update);
    emit cameraChanged();
    update();
}

QSGNode *CameraView::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    const QImage frame = m_camera ? m_camera->frame() : QImage();
    if (frame.isNull() || width() <= 0 || height() <= 0) {
        delete old;
        return nullptr;
    }
    auto *node = static_cast<QSGSimpleTextureNode *>(old);
    if (!node) {
        node = new QSGSimpleTextureNode;
        node->setOwnsTexture(true);
        node->setFiltering(QSGTexture::Linear);
    }
    node->setTexture(window()->createTextureFromImage(frame));
    node->setRect(boundingRect());
    return node;
}

} // namespace ginna
