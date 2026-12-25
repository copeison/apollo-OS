// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace ginna {

// Settings > For developers. One instance, shared by the QML (the DeveloperOptions singleton)
// and the C++ that obeys it (Files, the app list).
class DeveloperOptions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Files may go outside the home folder (the whole file system)
    Q_PROPERTY(bool systemFiles READ systemFiles WRITE setSystemFiles NOTIFY systemFilesChanged)
    // the Terminal app (and apps that run in a terminal) are in the app list
    Q_PROPERTY(bool terminal READ terminal WRITE setTerminal NOTIFY terminalChanged)

public:
    static DeveloperOptions *instance();
    static DeveloperOptions *create(QQmlEngine *, QJSEngine *);

    bool systemFiles() const { return m_systemFiles; }
    void setSystemFiles(bool on);
    bool terminal() const { return m_terminal; }
    void setTerminal(bool on);

signals:
    void systemFilesChanged();
    void terminalChanged();

private:
    explicit DeveloperOptions(QObject *parent = nullptr);

    bool m_systemFiles = false;
    bool m_terminal = false;
};

} // namespace ginna
