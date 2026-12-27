// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QSize>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// The Start and lock screen backgrounds, as Windows 10 Mobile has them (Settings >
// Personalization). A chosen picture is copied, cropped to the screen and scaled down, into the
// shell's data folder (~/.local/share/apollo/apollo-shell/backgrounds), so it stays when the
// original goes. Start shows it as a full-screen image behind see-through tiles or as a tile
// picture (seen only through the tiles); either way it moves a little as Start scrolls, so its
// copy is a little taller than the screen.
class Backgrounds : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // "none", "fullscreen" or "tile"
    Q_PROPERTY(QString startStyle READ startStyle WRITE setStartStyle NOTIFY startChanged)
    // the picture, or empty
    Q_PROPERTY(QUrl startImage READ startImage NOTIFY startChanged)
    // full-screen image: how much of the picture the tiles let through, 0..1
    Q_PROPERTY(qreal tileTransparency READ tileTransparency WRITE setTileTransparency
               NOTIFY startChanged)
    Q_PROPERTY(QUrl lockImage READ lockImage NOTIFY lockChanged)
    // a picture is being prepared
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    // how much taller than the screen the Start picture is (the parallax room)
    Q_PROPERTY(qreal startOverscan READ startOverscan CONSTANT)

public:
    explicit Backgrounds(QObject *parent = nullptr);

    QString startStyle() const { return m_startStyle; }
    void setStartStyle(const QString &style);
    QUrl startImage() const { return urlFor(m_startFile); }
    qreal tileTransparency() const { return m_tileTransparency; }
    void setTileTransparency(qreal transparency);
    QUrl lockImage() const { return urlFor(m_lockFile); }
    bool isBusy() const { return m_busy; }
    static qreal startOverscan();

    // use a picture (a path) for Start or the lock screen; done in the background
    Q_INVOKABLE void setStartPicture(const QString &path);
    Q_INVOKABLE void setLockPicture(const QString &path);
    Q_INVOKABLE void clearLockPicture();

signals:
    void startChanged();
    void lockChanged();
    void busyChanged();
    void failed(const QString &message);

private:
    enum class Target { Start, Lock };

    void setPicture(Target target, const QString &path);
    void pictureReady(Target target, const QString &file);   // file empty: it failed
    static QString directory();
    static QUrl urlFor(const QString &file);
    void save();

    QString m_startStyle;
    QString m_startFile;
    qreal m_tileTransparency = 0.3;
    QString m_lockFile;
    bool m_busy = false;
};

} // namespace ginna
