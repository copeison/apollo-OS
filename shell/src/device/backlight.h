// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The panel backlight (/sys/class/backlight, the panel's DCS brightness). Writing needs the
// video group (rootfs/apollo-shell/90-apollo-backlight.rules). QML: the Backlight singleton
// (import Ginna.Shell).
class Backlight : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // 0..1 of the maximum
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness NOTIFY brightnessChanged)
    Q_PROPERTY(bool writable READ isWritable CONSTANT)

public:
    explicit Backlight(QObject *parent = nullptr);

    qreal brightness() const { return m_brightness; }
    void setBrightness(qreal brightness);
    bool isWritable() const { return m_writable; }

signals:
    void brightnessChanged();

private:
    QString m_dir;
    int m_max = 0;
    qreal m_brightness = 1;
    bool m_writable = false;
};

} // namespace ginna
