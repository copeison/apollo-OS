// SPDX-License-Identifier: GPL-2.0-only
#include "files/foldermodel.h"

#include "files/fileaccess.h"
#include "system/developeroptions.h"

#include <QCollator>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QPointer>
#include <QThread>

#include <algorithm>

namespace ginna {

namespace {

constexpr int maxSearchResults = 500;

FolderModel::Entry entryFor(const QFileInfo &info)
{
    FolderModel::Entry entry;
    entry.name = info.fileName();
    entry.path = info.absoluteFilePath();
    entry.isDir = info.isDir();
    entry.size = entry.isDir ? 0 : info.size();
    entry.modified = info.lastModified();
    entry.kind = files::kindOf(entry.path, entry.isDir);
    return entry;
}

QDir::Filters listFilters(bool hidden)
{
    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System;
    if (hidden)
        filters |= QDir::Hidden;
    return filters;
}

} // namespace

FolderModel::FolderModel(QObject *parent)
    : QAbstractListModel(parent), m_searchGeneration(std::make_shared<std::atomic<int>>(0))
{
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &FolderModel::reload);
    // leaving developer mode: back home if the folder is outside it now
    connect(DeveloperOptions::instance(), &DeveloperOptions::systemFilesChanged, this, [this] {
        if (!m_path.isEmpty() && !files::isAllowed(m_path))
            setPath(files::homePath());
        else
            emit pathChanged();   // atRoot changes
    });
}

FolderModel::~FolderModel()
{
    ++*m_searchGeneration;
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case NameRole:
        return entry.name;
    case FilePathRole:
        return entry.path;
    case IsDirRole:
        return entry.isDir;
    case SizeRole:
        return entry.size;
    case ModifiedRole:
        return entry.modified;
    case KindRole:
        return entry.kind;
    case LocationRole:
        return entry.location;
    }
    return {};
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {{NameRole, "name"},         {FilePathRole, "filePath"}, {IsDirRole, "isDir"},
            {SizeRole, "size"},         {ModifiedRole, "modified"}, {KindRole, "kind"},
            {LocationRole, "location"}};
}

void FolderModel::setPath(const QString &path)
{
    const QString clean = QDir::cleanPath(path);
    if (clean == m_path)
        return;
    if (!QFileInfo(clean).isDir() || !files::isAllowed(clean)) {
        emit refused(clean);
        return;
    }
    m_path = clean;
    m_searchText.clear();
    emit searchTextChanged();
    watch();
    emit pathChanged();
    reload();
}

QString FolderModel::parentPath() const
{
    if (atRoot())
        return {};
    return QFileInfo(m_path).absolutePath();
}

bool FolderModel::atRoot() const
{
    if (m_path.isEmpty())
        return true;
    const QString parent = QFileInfo(m_path).absolutePath();
    return m_path == QLatin1String("/") || m_path == files::rootPath()
        || !files::isAllowed(parent);
}

void FolderModel::setShowHidden(bool show)
{
    if (show == m_showHidden)
        return;
    m_showHidden = show;
    emit showHiddenChanged();
    reload();
}

void FolderModel::setSortField(const QString &field)
{
    if (field == m_sortField)
        return;
    m_sortField = field;
    emit sortChanged();
    QList<Entry> entries = m_entries;
    sortEntries(entries);
    setEntries(entries);
}

void FolderModel::setSortDescending(bool descending)
{
    if (descending == m_sortDescending)
        return;
    m_sortDescending = descending;
    emit sortChanged();
    QList<Entry> entries = m_entries;
    sortEntries(entries);
    setEntries(entries);
}

void FolderModel::setSearchText(const QString &text)
{
    if (text == m_searchText)
        return;
    m_searchText = text;
    emit searchTextChanged();
    reload();
}

QString FolderModel::pathAt(int row) const
{
    return row >= 0 && row < m_entries.size() ? m_entries.at(row).path : QString();
}

void FolderModel::watch()
{
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    if (!m_path.isEmpty())
        m_watcher.addPath(m_path);
}

void FolderModel::reload()
{
    if (m_path.isEmpty())
        return;
    if (!m_searchText.isEmpty()) {
        startSearch();
        return;
    }
    if (!QFileInfo(m_path).isDir()) {
        // deleted while shown: go up to what is left
        QString up = m_path;
        while (!QFileInfo(up).isDir() && up != QLatin1String("/"))
            up = QFileInfo(up).absolutePath();
        setPath(files::isAllowed(up) ? up : files::homePath());
        return;
    }
    QList<Entry> entries;
    const QFileInfoList infos = QDir(m_path).entryInfoList(listFilters(m_showHidden));
    entries.reserve(infos.size());
    for (const QFileInfo &info : infos)
        entries.append(entryFor(info));
    sortEntries(entries);
    setEntries(entries);
}

void FolderModel::startSearch()
{
    const int generation = ++*m_searchGeneration;
    if (!m_searching) {
        m_searching = true;
        emit searchingChanged();
    }
    setEntries({});

    const QString root = m_path;
    const QString text = m_searchText;
    const bool hidden = m_showHidden;
    const bool systemFiles = DeveloperOptions::instance()->systemFiles();
    const std::shared_ptr<std::atomic<int>> current = m_searchGeneration;
    QPointer<FolderModel> self(this);

    QThread *thread = QThread::create([=] {
        QList<Entry> found;
        QDirIterator it(root, listFilters(hidden), QDirIterator::Subdirectories);
        while (it.hasNext() && found.size() < maxSearchResults) {
            if (*current != generation)
                return;
            const QFileInfo info = it.nextFileInfo();
            // no wandering out of the home folder through links
            if (info.isSymLink() && !systemFiles && !files::isAllowed(info.absoluteFilePath()))
                continue;
            if (!info.fileName().contains(text, Qt::CaseInsensitive))
                continue;
            Entry entry = entryFor(info);
            entry.location = QDir(root).relativeFilePath(info.absolutePath());
            if (entry.location == QLatin1String("."))
                entry.location.clear();
            found.append(entry);
        }
        QMetaObject::invokeMethod(qApp, [self, generation, current, found]() mutable {
            if (!self || *current != generation)
                return;
            self->sortEntries(found);
            self->setEntries(found);
            self->m_searching = false;
            emit self->searchingChanged();
        });
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void FolderModel::sortEntries(QList<Entry> &entries) const
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    const QString field = m_sortField;
    const bool descending = m_sortDescending;
    std::stable_sort(entries.begin(), entries.end(), [&](const Entry &a, const Entry &b) {
        // folders first, whatever the order
        if (a.isDir != b.isDir)
            return a.isDir;
        int order = 0;
        if (field == QLatin1String("date"))
            order = a.modified < b.modified ? -1 : (b.modified < a.modified ? 1 : 0);
        else if (field == QLatin1String("size"))
            order = a.size < b.size ? -1 : (b.size < a.size ? 1 : 0);
        else if (field == QLatin1String("type"))
            order = collator.compare(QFileInfo(a.name).suffix(), QFileInfo(b.name).suffix());
        if (order == 0)
            order = collator.compare(a.name, b.name);
        return descending ? order > 0 : order < 0;
    });
}

void FolderModel::setEntries(QList<Entry> entries)
{
    const bool countChanges = entries.size() != m_entries.size();
    beginResetModel();
    m_entries = std::move(entries);
    endResetModel();
    if (countChanges)
        emit countChanged();
}

} // namespace ginna
