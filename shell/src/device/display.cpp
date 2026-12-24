// SPDX-License-Identifier: GPL-2.0-only
#include "device/display.h"

#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <qpa/qplatformscreen.h>

namespace ginna {

Display::Display(QObject *parent) : QObject(parent)
{
    m_idleTimer.setSingleShot(true);
    connect(&m_idleTimer, &QTimer::timeout, this, &Display::idle);
    qApp->installEventFilter(this);
}

void Display::setOn(bool on)
{
    if (on == m_on)
        return;
    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen && screen->handle()) {
        screen->handle()->setPowerState(on ? QPlatformScreen::PowerStateOn
                                           : QPlatformScreen::PowerStateOff);
    }
    m_on = on;
    restartIdleTimer();
    emit onChanged();
}

void Display::setIdleTimeout(int seconds)
{
    seconds = qMax(0, seconds);
    if (seconds == m_idleTimeout)
        return;
    m_idleTimeout = seconds;
    restartIdleTimer();
    emit idleTimeoutChanged();
}

bool Display::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::MouseButtonPress:
    case QEvent::KeyPress:
    case QEvent::Wheel:
        restartIdleTimer();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

void Display::restartIdleTimer()
{
    if (m_on && m_idleTimeout > 0)
        m_idleTimer.start(m_idleTimeout * 1000);
    else
        m_idleTimer.stop();
}

} // namespace ginna
