// SPDX-License-Identifier: GPL-2.0-only
#include "launcher/launcher.h"

#include <QDir>
#include <QProcess>

namespace ginna {

namespace {

// the shell's own platform settings must not leak into its clients (apps get the keyboard through
// the text-input protocol, so not QT_IM_MODULE either)
constexpr const char *shellOnlyVariables[] = {
    "QT_QPA_PLATFORM",         "QT_QPA_EGLFS_INTEGRATION",
    "QT_QPA_EGLFS_HIDECURSOR", "QT_QPA_EGLFS_ALWAYS_SET_MODE",
    "QT_SCALE_FACTOR",         "QT_WAYLAND_CLIENT_BUFFER_INTEGRATION",
    "QML_XHR_ALLOW_FILE_READ", "APOLLO_SHELL_QML",
    "APOLLO_SHELL_SNAPSHOT",    "QT_IM_MODULE",
};

// the compositor's socket, for clients started by something other than the Launcher singleton
QString currentWaylandDisplay;

} // namespace

QProcessEnvironment Launcher::clientEnvironment()
{
    const QString &waylandDisplay = currentWaylandDisplay;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char *name : shellOnlyVariables)
        env.remove(QLatin1String(name));
    if (!waylandDisplay.isEmpty())
        env.insert(QStringLiteral("WAYLAND_DISPLAY"), waylandDisplay);
    env.insert(QStringLiteral("XDG_SESSION_TYPE"), QStringLiteral("wayland"));
    env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland"));
    env.insert(QStringLiteral("GDK_BACKEND"), QStringLiteral("wayland"));
    return env;
}

Launcher::Launcher(QObject *parent) : QObject(parent) {}

void Launcher::setWaylandDisplay(const QString &display)
{
    if (display == m_waylandDisplay)
        return;
    m_waylandDisplay = display;
    currentWaylandDisplay = display;
    emit waylandDisplayChanged();
}

bool Launcher::launch(const QString &exec)
{
    const QString command = QStringLiteral("exec ") + exec;

    QProcess process;
    process.setProcessEnvironment(clientEnvironment());
    process.setProgram(QStringLiteral("/bin/sh"));
    process.setArguments({QStringLiteral("-c"), command});
    process.setWorkingDirectory(QDir::homePath());

    qint64 pid = 0;
    const bool ok = process.startDetached(&pid);
    if (ok)
        qInfo("launched %s (pid %lld)", qPrintable(exec), pid);
    else
        qWarning("failed to launch %s", qPrintable(exec));
    return ok;
}

} // namespace ginna
