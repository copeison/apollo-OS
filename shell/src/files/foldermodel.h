// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <memory>

namespace ginna {

// The Files app's list: one folder's entries (folders first), or with searchText the matches
// under it. Only folders Files may show (files::isAllowed) can be set as the path.
class FolderModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(QString parentPath READ parentPath NOTIFY pathChanged)
    // the path is the top Files may go to (the home folder, or / for developers)
    Q_PROPERTY(bool atRoot READ atRoot NOTIFY pathChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    // name, date, size or type
    Q_PROPERTY(QString sortField READ sortField WRITE setSortField NOTIFY sortChanged)
    Q_PROPERTY(bool sortDescending READ sortDescending WRITE setSortDescending NOTIFY sortChanged)
    // non-empty: the files under path whose names contain it
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool searching READ isSearching NOTIFY searchingChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        FilePathRole,
        IsDirRole,
        SizeRole,
        ModifiedRole,
        KindRole,
        // search results: the folder it is in, relative to the searched one
        LocationRole,
    };

    explicit FolderModel(QObject *parent = nullptr);
    ~FolderModel() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    void setPath(const QString &path);
    QString parentPath() const;
    bool atRoot() const;
    bool showHidden() const { return m_showHidden; }
    void setShowHidden(bool show);
    QString sortField() const { return m_sortField; }
    void setSortField(const QString &field);
    bool sortDescending() const { return m_sortDescending; }
    void setSortDescending(bool descending);
    QString searchText() const { return m_searchText; }
    void setSearchText(const QString &text);
    bool isSearching() const { return m_searching; }

    // the path of row i ("" when out of range)
    Q_INVOKABLE QString pathAt(int row) const;
    Q_INVOKABLE void reload();

signals:
    void pathChanged();
    void showHiddenChanged();
    void sortChanged();
    void searchTextChanged();
    void searchingChanged();
    void countChanged();
    // the path asked for cannot be shown (outside what Files may show, or gone)
    void refused(const QString &path);

public:
    struct Entry
    {
        QString name;
        QString path;
        bool isDir = false;
        qint64 size = 0;
        QDateTime modified;
        QString kind;
        QString location;
    };

private:
    void setEntries(QList<Entry> entries);
    void sortEntries(QList<Entry> &entries) const;
    void startSearch();
    void watch();

    QList<Entry> m_entries;
    QString m_path;
    bool m_showHidden = false;
    QString m_sortField = QStringLiteral("name");
    bool m_sortDescending = false;
    QString m_searchText;
    bool m_searching = false;
    QFileSystemWatcher m_watcher;
    // the search running now; a newer one makes older ones stop
    std::shared_ptr<std::atomic<int>> m_searchGeneration;
};

} // namespace ginna
