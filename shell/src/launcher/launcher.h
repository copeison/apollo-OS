// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// Starts applications as Wayland clients of the shell's compositor.
// QML: the Launcher singleton (import Ginna.Shell); Main.qml sets waylandDisplay.
class Launcher : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString waylandDisplay READ waylandDisplay WRITE setWaylandDisplay NOTIFY
                   waylandDisplayChanged)

public:
    explicit Launcher(QObject *parent = nullptr);

    QString waylandDisplay() const { return m_waylandDisplay; }
    void setWaylandDisplay(const QString &display);

    // run `exec` (a desktop entry Exec= line) detached; terminal apps run inside foot
    Q_INVOKABLE bool launch(const QString &exec, bool terminal = false);

signals:
    void waylandDisplayChanged();

private:
    QString m_waylandDisplay;
};

} // namespace ginna
