// SPDX-License-Identifier: GPL-2.0-only
#include "device/backlight.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <cmath>

namespace ginna {

namespace {

int readInt(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().trimmed().toInt() : 0;
}

// the lowest level that is still readable: 0 would switch the backlight off
constexpr qreal minimum = 0.02;

} // namespace

Backlight::Backlight(QObject *parent) : QObject(parent)
{
    const QDir sys(QStringLiteral("/sys/class/backlight"));
    const QStringList devices = sys.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (devices.isEmpty())
        return;
    m_dir = sys.filePath(devices.first());
    m_max = readInt(m_dir + QStringLiteral("/max_brightness"));
    if (m_max > 0)
        m_brightness = qreal(readInt(m_dir + QStringLiteral("/brightness"))) / m_max;
    m_writable = QFileInfo(m_dir + QStringLiteral("/brightness")).isWritable();
}

void Backlight::setBrightness(qreal brightness)
{
    brightness = qBound(minimum, brightness, qreal(1));
    if (qFuzzyCompare(brightness, m_brightness))
        return;
    m_brightness = brightness;
    if (m_writable) {
        QFile file(m_dir + QStringLiteral("/brightness"));
        if (file.open(QIODevice::WriteOnly))
            file.write(QByteArray::number(qRound(brightness * m_max)));
    }
    emit brightnessChanged();
}

} // namespace ginna
