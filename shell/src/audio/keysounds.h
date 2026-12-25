// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QSoundEffect;

namespace ginna {

// Click sounds for key presses (qml/sounds/key.wav, nav.wav from tools/gen-sounds.py), loaded
// once so they play without delay; each kind switchable in Settings > Sound and remembered.
// They play at the media volume. QML: the KeySounds singleton (import Ginna.Shell).
class KeySounds : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // on-screen keyboard and PIN pad presses
    Q_PROPERTY(bool keyboard READ keyboard WRITE setKeyboard NOTIFY keyboardChanged)
    // the back, Start and search keys
    Q_PROPERTY(bool navKeys READ navKeys WRITE setNavKeys NOTIFY navKeysChanged)

public:
    explicit KeySounds(QObject *parent = nullptr);

    bool keyboard() const { return m_keyboard; }
    void setKeyboard(bool on);
    bool navKeys() const { return m_navKeys; }
    void setNavKeys(bool on);

    // nothing when switched off
    Q_INVOKABLE void keyPress();
    Q_INVOKABLE void navPress();

signals:
    void keyboardChanged();
    void navKeysChanged();

private:
    QSoundEffect *load(const QString &name);
    static void play(QSoundEffect *effect);

    QSoundEffect *m_key = nullptr;
    QSoundEffect *m_nav = nullptr;
    bool m_keyboard = true;
    bool m_navKeys = false;
};

} // namespace ginna
