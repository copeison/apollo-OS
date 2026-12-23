// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QString>

#include <optional>

namespace ginna {

// An application from a freedesktop .desktop file ([Desktop Entry] group, Type=Application).
struct DesktopEntry
{
    QString id;       // desktop file id, e.g. "foot.desktop"
    QString name;     // Name=
    QString exec;     // Exec= without field codes
    QString iconPath; // Icon= resolved to a file, or empty
    bool terminal = false;

    // nullopt if the file can't be read or the entry should not be listed (hidden, not an app)
    static std::optional<DesktopEntry> load(const QString &path, const QString &id);
};

// Resolve an Icon= value: absolute path, hicolor icon theme, /usr/share/pixmaps.
QString resolveIconPath(const QString &icon);

} // namespace ginna
