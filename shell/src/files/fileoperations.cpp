// SPDX-License-Identifier: GPL-2.0-only
#include "files/fileoperations.h"

#include "files/fileaccess.h"
#include "system/developeroptions.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>
#include <QPointer>
#include <QProcess>
#include <QStorageInfo>
#include <QThread>

#include <functional>

namespace ginna {

namespace {

constexpr qint64 chunkSize = 1 << 20;
constexpr qint64 maxTextBytes = 1 << 20;
constexpr int maxCountedEntries = 50000;

// what a job reports back to the Qt thread
struct Report
{
    std::function<void(qreal)> progress;
    std::shared_ptr<std::atomic<bool>> cancel;
    qint64 total = 1;
    qint64 done = 0;
    QElapsedTimer sinceReport;

    bool cancelled() const { return *cancel; }
    void add(qint64 bytes)
    {
        done += bytes;
        if (!sinceReport.isValid() || sinceReport.elapsed() > 50) {
            sinceReport.restart();
            progress(total > 0 ? qreal(done) / total : 0);
        }
    }
};

qint64 bytesUnder(const QString &path)
{
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isDir())
        return info.isSymLink() ? 1 : std::max<qint64>(1, info.size());
    qint64 total = 1;
    QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo entry = it.nextFileInfo();
        total += entry.isDir() || entry.isSymLink() ? 1 : std::max<qint64>(1, entry.size());
    }
    return total;
}

QString copyFile(const QString &from, const QString &to, Report &report)
{
    QFile in(from);
    QFile out(to);
    if (!in.open(QIODevice::ReadOnly))
        return QCoreApplication::translate("Files", "Couldn't read %1").arg(QFileInfo(from).fileName());
    if (!out.open(QIODevice::WriteOnly))
        return QCoreApplication::translate("Files", "Couldn't write %1").arg(QFileInfo(to).fileName());
    QByteArray buffer;
    while (!in.atEnd()) {
        if (report.cancelled()) {
            out.close();
            QFile::remove(to);
            return QStringLiteral("cancelled");
        }
        buffer = in.read(chunkSize);
        if (buffer.isEmpty() && in.error() != QFile::NoError)
            return QCoreApplication::translate("Files", "Couldn't read %1").arg(QFileInfo(from).fileName());
        if (out.write(buffer) != buffer.size()) {
            out.close();
            QFile::remove(to);
            return QCoreApplication::translate("Files", "Not enough space");
        }
        report.add(buffer.size());
    }
    out.close();
    out.setPermissions(in.permissions());
    report.add(1);
    return {};
}

// copy a file, link or folder (links are copied as links: never followed)
QString copyAny(const QString &from, const QString &to, Report &report)
{
    const QFileInfo info(from);
    if (info.isSymLink()) {
        report.add(1);
        return QFile::link(info.symLinkTarget(), to)
            ? QString()
            : QCoreApplication::translate("Files", "Couldn't copy %1").arg(info.fileName());
    }
    if (!info.isDir())
        return copyFile(from, to, report);
    if (!QDir().mkpath(to))
        return QCoreApplication::translate("Files", "Couldn't make %1").arg(QFileInfo(to).fileName());
    report.add(1);
    const QFileInfoList entries = QDir(from).entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    for (const QFileInfo &entry : entries) {
        const QString error = copyAny(entry.absoluteFilePath(), to + QLatin1Char('/') + entry.fileName(),
                                      report);
        if (!error.isEmpty())
            return error;
    }
    return {};
}

QString removeAny(const QString &path, Report &report)
{
    const QFileInfo info(path);
    bool ok;
    if (info.isDir() && !info.isSymLink())
        ok = QDir(path).removeRecursively();
    else
        ok = QFile::remove(path);
    report.add(1);
    return ok ? QString() : QCoreApplication::translate("Files", "Couldn't delete %1").arg(info.fileName());
}

bool inside(const QString &path, const QString &folder)
{
    const QString a = QFileInfo(path).canonicalFilePath();
    const QString b = QFileInfo(folder).canonicalFilePath();
    return !a.isEmpty() && (b == a || b.startsWith(a + QLatin1Char('/')));
}

} // namespace

FileOperations::FileOperations(QObject *parent)
    : QObject(parent), m_cancel(std::make_shared<std::atomic<bool>>(false))
{
    connect(DeveloperOptions::instance(), &DeveloperOptions::systemFilesChanged, this,
            &FileOperations::rootPathChanged);
}

FileOperations::~FileOperations()
{
    *m_cancel = true;
}

QString FileOperations::homePath()
{
    return files::homePath();
}

QString FileOperations::rootPath()
{
    return files::rootPath();
}

bool FileOperations::isAllowed(const QString &path) const
{
    return files::isAllowed(path);
}

QString FileOperations::kindOf(const QString &path) const
{
    return files::kindOf(path, QFileInfo(path).isDir());
}

QString FileOperations::freeName(const QString &folder, const QString &name)
{
    const QDir dir(folder);
    if (!QFileInfo::exists(dir.filePath(name)) && !QFileInfo(dir.filePath(name)).isSymLink())
        return name;
    const QFileInfo info(name);
    // "photo.jpg" -> "photo (2).jpg"; folders and dotfiles keep the whole name as the base
    const bool hasSuffix = !info.suffix().isEmpty() && !info.completeBaseName().isEmpty()
        && !QFileInfo(dir.filePath(name)).isDir();
    const QString base = hasSuffix ? info.completeBaseName() : name;
    const QString suffix = hasSuffix ? QLatin1Char('.') + info.suffix() : QString();
    for (int i = 2;; i++) {
        const QString candidate = base + QStringLiteral(" (%1)").arg(i) + suffix;
        if (!QFileInfo::exists(dir.filePath(candidate)))
            return candidate;
    }
}

void FileOperations::copy(const QStringList &paths, const QString &folder)
{
    run(Job::Copy, paths, folder);
}

void FileOperations::move(const QStringList &paths, const QString &folder)
{
    run(Job::Move, paths, folder);
}

void FileOperations::remove(const QStringList &paths)
{
    run(Job::Remove, paths, {});
}

void FileOperations::cancel()
{
    *m_cancel = true;
}

void FileOperations::setProgress(qreal progress)
{
    if (qFuzzyCompare(progress + 1, m_progress + 1))
        return;
    m_progress = progress;
    emit progressChanged();
}

void FileOperations::run(Job job, const QStringList &paths, const QString &folder)
{
    if (m_busy || paths.isEmpty())
        return;
    for (const QString &path : paths) {
        if (!files::isAllowed(path)) {
            emit finished(tr("Files can't change %1").arg(QFileInfo(path).fileName()));
            return;
        }
    }
    if (job != Job::Remove && (!files::isAllowed(folder) || !QFileInfo(folder).isDir())) {
        emit finished(tr("Files can't put things there"));
        return;
    }

    const int n = int(paths.size());
    m_busyText = job == Job::Copy ? tr("Copying %n item(s)", nullptr, n)
               : job == Job::Move ? tr("Moving %n item(s)", nullptr, n)
                                  : tr("Deleting %n item(s)", nullptr, n);
    m_busy = true;
    m_cancel = std::make_shared<std::atomic<bool>>(false);
    setProgress(0);
    emit busyChanged();

    QPointer<FileOperations> self(this);
    const std::shared_ptr<std::atomic<bool>> cancel = m_cancel;
    QThread *thread = QThread::create([self, cancel, job, paths, folder] {
        Report report;
        report.cancel = cancel;
        report.progress = [self](qreal p) {
            QMetaObject::invokeMethod(qApp, [self, p] {
                if (self)
                    self->setProgress(p);
            });
        };
        QString error;
        if (job == Job::Remove) {
            report.total = paths.size();
            for (const QString &path : paths) {
                if (report.cancelled() || !(error = removeAny(path, report)).isEmpty())
                    break;
            }
        } else {
            QStringList toCopy;
            for (const QString &path : paths) {
                if (QFileInfo(path).isDir() && inside(path, folder)) {
                    error = QCoreApplication::translate("Files", "A folder can't go inside itself");
                    break;
                }
                // moving within one file system: a rename, no copying
                if (job == Job::Move) {
                    if (QFileInfo(path).absolutePath() == QFileInfo(folder).absoluteFilePath())
                        continue;   // already there
                    const QString target = folder + QLatin1Char('/')
                        + FileOperations::freeName(folder, QFileInfo(path).fileName());
                    if (QFile::rename(path, target))
                        continue;
                }
                toCopy.append(path);
            }
            if (error.isEmpty()) {
                report.total = 0;
                for (const QString &path : toCopy)
                    report.total += bytesUnder(path);
                for (const QString &path : toCopy) {
                    if (report.cancelled())
                        break;
                    const QString target = folder + QLatin1Char('/')
                        + FileOperations::freeName(folder, QFileInfo(path).fileName());
                    error = copyAny(path, target, report);
                    if (!error.isEmpty())
                        break;
                    // moving to another file system: copied, now the original goes
                    if (job == Job::Move) {
                        Report quiet = report;
                        quiet.progress = [](qreal) {};
                        error = removeAny(path, quiet);
                        if (!error.isEmpty())
                            break;
                    }
                }
            }
        }
        if (error == QLatin1String("cancelled") || (error.isEmpty() && report.cancelled()))
            error.clear();
        QMetaObject::invokeMethod(qApp, [self, error] {
            if (!self)
                return;
            self->m_busy = false;
            self->setProgress(1);
            emit self->busyChanged();
            emit self->finished(error);
        });
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

QString FileOperations::rename(const QString &path, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.contains(QLatin1Char('/')) || trimmed == QLatin1String(".")
        || trimmed == QLatin1String(".."))
        return tr("That name can't be used");
    if (!files::isAllowed(path))
        return tr("Files can't change that");
    const QFileInfo info(path);
    if (trimmed == info.fileName())
        return {};
    const QString target = info.absolutePath() + QLatin1Char('/') + trimmed;
    if (QFileInfo::exists(target))
        return tr("There's already something called %1").arg(trimmed);
    return QFile::rename(path, target) ? QString() : tr("Couldn't rename it");
}

QString FileOperations::makeFolder(const QString &parent, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.contains(QLatin1Char('/')) || !files::isAllowed(parent))
        return {};
    const QString path = parent + QLatin1Char('/') + freeName(parent, trimmed);
    return QDir().mkdir(path) ? path : QString();
}

QVariantMap FileOperations::properties(const QString &path) const
{
    QVariantMap map;
    if (!files::isAllowed(path))
        return map;
    const QFileInfo info(path);
    static const QMimeDatabase mimes;
    map[QStringLiteral("name")] = info.fileName().isEmpty() ? path : info.fileName();
    map[QStringLiteral("location")] = info.absolutePath();
    map[QStringLiteral("type")] = info.isSymLink()
        ? tr("Link to %1").arg(info.symLinkTarget())
        : info.isDir() ? tr("Folder") : mimes.mimeTypeForFile(info).comment();
    if (info.isDir() && !info.isSymLink()) {
        qint64 size = 0;
        int files = 0, folders = 0;
        QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                        QDirIterator::Subdirectories);
        while (it.hasNext() && files + folders < maxCountedEntries) {
            const QFileInfo entry = it.nextFileInfo();
            if (entry.isDir() && !entry.isSymLink())
                folders++;
            else
                files++, size += entry.isSymLink() ? 0 : entry.size();
        }
        map[QStringLiteral("size")] = size;
        map[QStringLiteral("contents")] = tr("%n file(s)", nullptr, files) + QStringLiteral(", ")
            + tr("%n folder(s)", nullptr, folders)
            + (files + folders >= maxCountedEntries ? QStringLiteral("+") : QString());
    } else {
        map[QStringLiteral("size")] = info.size();
    }
    const QLocale locale;
    map[QStringLiteral("modified")] = locale.toString(info.lastModified(), QLocale::ShortFormat);
    if (info.birthTime().isValid())
        map[QStringLiteral("created")] = locale.toString(info.birthTime(), QLocale::ShortFormat);
    const QFileDevice::Permissions p = info.permissions();
    auto bits = [&](QFileDevice::Permission r, QFileDevice::Permission w, QFileDevice::Permission x) {
        return QString(p & r ? QLatin1Char('r') : QLatin1Char('-'))
            + (p & w ? QLatin1Char('w') : QLatin1Char('-')) + (p & x ? QLatin1Char('x') : QLatin1Char('-'));
    };
    map[QStringLiteral("permissions")] = bits(QFile::ReadOwner, QFile::WriteOwner, QFile::ExeOwner)
        + bits(QFile::ReadGroup, QFile::WriteGroup, QFile::ExeGroup)
        + bits(QFile::ReadOther, QFile::WriteOther, QFile::ExeOther);
    map[QStringLiteral("owner")] = info.owner() + QLatin1Char(':') + info.group();
    return map;
}

QVariantMap FileOperations::storage() const
{
    const QStorageInfo info(files::homePath());
    return {{QStringLiteral("free"), info.bytesAvailable()},
            {QStringLiteral("total"), info.bytesTotal()}};
}

QString FileOperations::readText(const QString &path) const
{
    if (!files::isAllowed(path))
        return {};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.read(maxTextBytes));
}

QString FileOperations::defaultApp(const QString &path) const
{
    if (!files::isAllowed(path))
        return {};
    static const QMimeDatabase mimes;
    const QString mime = mimes.mimeTypeForFile(path).name();
    QProcess process;
    process.start(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), mime});
    if (!process.waitForFinished(3000))
        return {};
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

QString FileOperations::shellQuote(const QString &path)
{
    QString quoted = path;
    quoted.replace(QLatin1Char('\''), QLatin1String("'\\''"));
    return QLatin1Char('\'') + quoted + QLatin1Char('\'');
}

} // namespace ginna
