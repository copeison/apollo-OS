// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// How the shell was started, for the QML. QML: the Session singleton (import Ginna.Shell).
class Session : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool previewMode READ previewMode CONSTANT)
    Q_PROPERTY(QString snapshotPath READ snapshotPath CONSTANT)

public:
    explicit Session(QObject *parent = nullptr);

    // --preview: the UI in a desktop window, without the compositor
    static bool previewRequested();

    bool previewMode() const { return m_previewMode; }
    // APOLLO_SHELL_SNAPSHOT: preview saves a PNG here after start-up and quits
    QString snapshotPath() const { return m_snapshotPath; }

private:
    bool m_previewMode;
    QString m_snapshotPath;
};

} // namespace ginna
