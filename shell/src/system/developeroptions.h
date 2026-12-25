// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace ginna {

// Settings > For developers. One instance, shared by the QML (the DeveloperOptions singleton)
// and the C++ that obeys it (Files).
class DeveloperOptions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Files may go outside the home folder (the whole file system)
    Q_PROPERTY(bool systemFiles READ systemFiles WRITE setSystemFiles NOTIFY systemFilesChanged)

public:
    static DeveloperOptions *instance();
    static DeveloperOptions *create(QQmlEngine *, QJSEngine *);

    bool systemFiles() const { return m_systemFiles; }
    void setSystemFiles(bool on);

signals:
    void systemFilesChanged();

private:
    explicit DeveloperOptions(QObject *parent = nullptr);

    bool m_systemFiles = false;
};

} // namespace ginna
