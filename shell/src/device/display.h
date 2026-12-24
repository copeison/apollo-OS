// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The panel: on/off (DPMS through the KMS platform plugin; off also stops touch, a follower of the
// panel) and the idle timer that turns it off. Any touch or key press restarts the timer.
// QML: the Display singleton (import Ginna.Shell).
class Display : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool on READ isOn WRITE setOn NOTIFY onChanged)
    // seconds without input before idle(); 0: never
    Q_PROPERTY(int idleTimeout READ idleTimeout WRITE setIdleTimeout NOTIFY idleTimeoutChanged)

public:
    explicit Display(QObject *parent = nullptr);

    bool isOn() const { return m_on; }
    void setOn(bool on);

    int idleTimeout() const { return m_idleTimeout; }
    void setIdleTimeout(int seconds);

    // activity the shell sees outside Qt's input (keys it reads itself): restart the idle timer
    Q_INVOKABLE void poke() { restartIdleTimer(); }

signals:
    void onChanged();
    void idleTimeoutChanged();
    // no input for idleTimeout seconds while on (the shell locks and turns the panel off)
    void idle();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void restartIdleTimer();
    static void redrawWindows();

    bool m_on = true;
    int m_idleTimeout = 0;
    QTimer m_idleTimer;
};

} // namespace ginna
