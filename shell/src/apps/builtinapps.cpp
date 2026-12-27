// SPDX-License-Identifier: GPL-2.0-only
#include "apps/builtinapps.h"

#include "platform/environment.h"

namespace ginna {

namespace {

DesktopEntry builtin(const QString &name, const QString &title)
{
    DesktopEntry entry;
    entry.id = QStringLiteral("apollo-") + name + QStringLiteral(".desktop");
    entry.name = title;
    entry.exec = QLatin1String(builtinExecScheme) + name;
    entry.iconPath = platform::qmlDirectory() + QStringLiteral("/icons/") + name + QStringLiteral(".svg");
    return entry;
}

} // namespace

QList<DesktopEntry> builtinApps()
{
    return {builtin(QStringLiteral("camera"), QStringLiteral("Camera")),
            builtin(QStringLiteral("files"), QStringLiteral("Files")),
            builtin(QStringLiteral("music"), QStringLiteral("Music")),
            builtin(QStringLiteral("photos"), QStringLiteral("Photos")),
            builtin(QStringLiteral("settings"), QStringLiteral("Settings")),
            builtin(QStringLiteral("terminal"), QStringLiteral("Terminal"))};
}

} // namespace ginna
