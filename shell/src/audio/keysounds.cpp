// SPDX-License-Identifier: GPL-2.0-only
#include "audio/keysounds.h"

#include "platform/environment.h"

#include <QSettings>
#include <QSoundEffect>
#include <QUrl>

namespace ginna {

namespace {

const QString keyboardKey = QStringLiteral("sounds/keyboard");
const QString navKeysKey = QStringLiteral("sounds/navKeys");
// relative to the media volume: clicks should stay in the background
constexpr qreal clickVolume = 0.5;

} // namespace

KeySounds::KeySounds(QObject *parent) : QObject(parent)
{
    QSettings settings;
    // as on Windows 10 Mobile: keyboard clicks on, the navigation keys silent
    m_keyboard = settings.value(keyboardKey, true).toBool();
    m_navKeys = settings.value(navKeysKey, false).toBool();
    m_key = load(QStringLiteral("key.wav"));
    m_nav = load(QStringLiteral("nav.wav"));
}

QSoundEffect *KeySounds::load(const QString &name)
{
    auto *effect = new QSoundEffect(this);
    effect->setSource(QUrl::fromLocalFile(platform::qmlDirectory() + QStringLiteral("/sounds/")
                                          + name));
    effect->setVolume(clickVolume);
    return effect;
}

void KeySounds::play(QSoundEffect *effect)
{
    if (effect->status() != QSoundEffect::Ready)
        return;
    // fast typing: start the click again rather than skip it
    if (effect->isPlaying())
        effect->stop();
    effect->play();
}

void KeySounds::setKeyboard(bool on)
{
    if (on == m_keyboard)
        return;
    m_keyboard = on;
    QSettings().setValue(keyboardKey, on);
    emit keyboardChanged();
}

void KeySounds::setNavKeys(bool on)
{
    if (on == m_navKeys)
        return;
    m_navKeys = on;
    QSettings().setValue(navKeysKey, on);
    emit navKeysChanged();
}

void KeySounds::keyPress()
{
    if (m_keyboard)
        play(m_key);
}

void KeySounds::navPress()
{
    if (m_navKeys)
        play(m_nav);
}

} // namespace ginna
