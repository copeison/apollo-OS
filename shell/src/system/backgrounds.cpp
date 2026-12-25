// SPDX-License-Identifier: GPL-2.0-only
#include "system/backgrounds.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QImageWriter>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QThread>

#include <algorithm>

namespace ginna {

namespace {

constexpr qreal overscan = 1.2;
constexpr int jpegQuality = 90;

// the screen in pixels, upright
QSize screenPixels()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen)
        return {720, 1520};
    QSize size = (QSizeF(screen->size()) * screen->devicePixelRatio()).toSize();
    if (size.width() > size.height())
        size.transpose();
    return size;
}

// the picture cropped to fill `target` from the middle, at that size
QImage coverImage(const QString &path, QSize target)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (size.isValid()) {
        // decode smaller (JPEG scales while decoding); either side may end up the short one
        const qreal scale = qreal(std::max(target.width(), target.height()))
            / std::min(size.width(), size.height());
        if (scale < 1)
            reader.setScaledSize((QSizeF(size) * scale).toSize());
    }
    const QImage image = reader.read();
    if (image.isNull()) {
        qWarning() << "backgrounds: can't read" << path << reader.errorString();
        return {};
    }
    const QImage scaled = image.scaled(target, Qt::KeepAspectRatioByExpanding,
                                       Qt::SmoothTransformation);
    return scaled.copy((scaled.width() - target.width()) / 2,
                       (scaled.height() - target.height()) / 2,
                       target.width(), target.height());
}

} // namespace

Backgrounds::Backgrounds(QObject *parent) : QObject(parent)
{
    QSettings settings;
    m_startStyle = settings.value(QStringLiteral("backgrounds/startStyle"), QStringLiteral("none"))
                       .toString();
    m_startFile = settings.value(QStringLiteral("backgrounds/startFile")).toString();
    m_tileTransparency = settings.value(QStringLiteral("backgrounds/tileTransparency"), 0.3)
                             .toReal();
    m_lockFile = settings.value(QStringLiteral("backgrounds/lockFile")).toString();
    if (!m_startFile.isEmpty() && !QFileInfo::exists(m_startFile))
        m_startFile.clear();
    if (!m_lockFile.isEmpty() && !QFileInfo::exists(m_lockFile))
        m_lockFile.clear();
    if (m_startFile.isEmpty())
        m_startStyle = QStringLiteral("none");
}

QString Backgrounds::directory()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/backgrounds");
}

QUrl Backgrounds::urlFor(const QString &file)
{
    return file.isEmpty() ? QUrl() : QUrl::fromLocalFile(file);
}

qreal Backgrounds::startOverscan()
{
    return overscan;
}

void Backgrounds::save()
{
    QSettings settings;
    settings.setValue(QStringLiteral("backgrounds/startStyle"), m_startStyle);
    settings.setValue(QStringLiteral("backgrounds/startFile"), m_startFile);
    settings.setValue(QStringLiteral("backgrounds/tileTransparency"), m_tileTransparency);
    settings.setValue(QStringLiteral("backgrounds/lockFile"), m_lockFile);
}

void Backgrounds::setStartStyle(const QString &style)
{
    if (style != QLatin1String("none") && style != QLatin1String("fullscreen")
        && style != QLatin1String("tile"))
        return;
    if (m_startStyle == style)
        return;
    m_startStyle = style;
    save();
    emit startChanged();
}

void Backgrounds::setTileTransparency(qreal transparency)
{
    transparency = std::clamp(transparency, qreal(0), qreal(1));
    if (qFuzzyCompare(m_tileTransparency, transparency))
        return;
    m_tileTransparency = transparency;
    save();
    emit startChanged();
}

void Backgrounds::setStartPicture(const QString &path)
{
    setPicture(Target::Start, path);
}

void Backgrounds::setLockPicture(const QString &path)
{
    setPicture(Target::Lock, path);
}

void Backgrounds::clearLockPicture()
{
    if (m_lockFile.isEmpty())
        return;
    QFile::remove(m_lockFile);
    m_lockFile.clear();
    save();
    emit lockChanged();
}

void Backgrounds::setPicture(Target target, const QString &path)
{
    if (m_busy)
        return;
    m_busy = true;
    emit busyChanged();

    QSize size = screenPixels();
    if (target == Target::Start)
        size.setHeight(qRound(size.height() * overscan));
    // a new name each time: the old picture may still be on screen (and in Qt's image cache)
    const QString file = directory()
        + (target == Target::Start ? QStringLiteral("/start-") : QStringLiteral("/lock-"))
        + QString::number(QDateTime::currentMSecsSinceEpoch()) + QStringLiteral(".jpg");

    QThread *thread = QThread::create([path, size, file] {
        const QImage image = coverImage(path, size);
        if (image.isNull())
            return;
        QDir().mkpath(QFileInfo(file).absolutePath());
        QImageWriter writer(file, "jpg");
        writer.setQuality(jpegQuality);
        if (!writer.write(image.convertToFormat(QImage::Format_RGB888))) {
            qWarning() << "backgrounds: can't save" << file << writer.errorString();
            QFile::remove(file);
        }
    });
    connect(thread, &QThread::finished, this, [this, thread, target, file] {
        thread->deleteLater();
        pictureReady(target, QFileInfo::exists(file) ? file : QString());
    });
    thread->start();
}

void Backgrounds::pictureReady(Target target, const QString &file)
{
    m_busy = false;
    emit busyChanged();
    if (file.isEmpty()) {
        emit failed(tr("Couldn't use that picture"));
        return;
    }
    QString &current = target == Target::Start ? m_startFile : m_lockFile;
    if (!current.isEmpty())
        QFile::remove(current);
    current = file;
    if (target == Target::Start && m_startStyle == QLatin1String("none"))
        m_startStyle = QStringLiteral("tile");   // Windows 10 Mobile's usual look
    save();
    if (target == Target::Start)
        emit startChanged();
    else
        emit lockChanged();
}

} // namespace ginna
