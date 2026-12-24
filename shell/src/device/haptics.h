// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The vibration motor (the PMIC vibrator, an evdev force-feedback device; needs the input
// group). Short pulses for key presses, each kind switchable in Settings and remembered.
// QML: the Haptics singleton (import Ginna.Shell).
class Haptics : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable CONSTANT)
    // vibrate on on-screen keyboard presses
    Q_PROPERTY(bool keyboard READ keyboard WRITE setKeyboard NOTIFY keyboardChanged)
    // vibrate on the back, Start and search keys
    Q_PROPERTY(bool navKeys READ navKeys WRITE setNavKeys NOTIFY navKeysChanged)

public:
    explicit Haptics(QObject *parent = nullptr);
    ~Haptics() override;

    bool isAvailable() const { return m_fd >= 0; }
    bool keyboard() const { return m_keyboard; }
    void setKeyboard(bool on);
    bool navKeys() const { return m_navKeys; }
    void setNavKeys(bool on);

    // one pulse of `ms` milliseconds (strength 0..1)
    Q_INVOKABLE void vibrate(int ms, qreal strength = 1);
    // the pulses for the switchable kinds: nothing when switched off
    Q_INVOKABLE void keyPress();
    Q_INVOKABLE void navPress();

signals:
    void keyboardChanged();
    void navKeysChanged();

private:
    int m_fd = -1;
    int m_effect = -1;
    bool m_keyboard = true;
    bool m_navKeys = true;
};

} // namespace ginna
