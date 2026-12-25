// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <memory>

namespace ginna {

// What the Files app does to files: copy, move, delete (in the background, one job at a time,
// with progress), rename, new folders, properties, the free space and how a file opens. Every
// path must be one Files may show (files::isAllowed); others are refused. QML: the Files
// singleton (import Ginna.Shell).
class FileOperations : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Files)
    QML_SINGLETON
    Q_PROPERTY(QString homePath READ homePath CONSTANT)
    // the top Files may go to: the home folder, or / with the developer option
    Q_PROPERTY(QString rootPath READ rootPath NOTIFY rootPathChanged)
    // a copy, move or delete is running
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    // 0..1
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged)
    // "Copying 3 items", ...
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)

public:
    explicit FileOperations(QObject *parent = nullptr);
    ~FileOperations() override;

    static QString homePath();
    static QString rootPath();
    bool isBusy() const { return m_busy; }
    qreal progress() const { return m_progress; }
    QString busyText() const { return m_busyText; }

    Q_INVOKABLE void copy(const QStringList &paths, const QString &folder);
    Q_INVOKABLE void move(const QStringList &paths, const QString &folder);
    Q_INVOKABLE void remove(const QStringList &paths);
    Q_INVOKABLE void cancel();
    // "" when done, else what went wrong
    Q_INVOKABLE QString rename(const QString &path, const QString &name);
    // the new folder's path, "" when it could not be made
    Q_INVOKABLE QString makeFolder(const QString &parent, const QString &name);

    Q_INVOKABLE bool isAllowed(const QString &path) const;
    Q_INVOKABLE QString kindOf(const QString &path) const;
    // for the properties page: type, location, size, contents (folders), modified, created,
    // permissions, owner
    Q_INVOKABLE QVariantMap properties(const QString &path) const;
    // the free and total bytes where the home folder is: {free, total}
    Q_INVOKABLE QVariantMap storage() const;
    // a text file's first megabyte, for the text viewer
    Q_INVOKABLE QString readText(const QString &path) const;
    // the app that opens it by default (a desktop file id), "" when none
    Q_INVOKABLE QString defaultApp(const QString &path) const;
    // the path quoted for /bin/sh (Launcher.launch("xdg-open " + ...))
    Q_INVOKABLE static QString shellQuote(const QString &path);
    // a name not taken in folder: "name", else "name (2)", ...
    Q_INVOKABLE static QString freeName(const QString &folder, const QString &name);

signals:
    void rootPathChanged();
    void busyChanged();
    void progressChanged();
    // a job ended; message is "" or what went wrong
    void finished(const QString &message);

private:
    enum class Job { Copy, Move, Remove };

    void run(Job job, const QStringList &paths, const QString &folder);
    void setProgress(qreal progress);

    bool m_busy = false;
    qreal m_progress = 0;
    QString m_busyText;
    std::shared_ptr<std::atomic<bool>> m_cancel;
};

} // namespace ginna
