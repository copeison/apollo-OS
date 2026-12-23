// SPDX-License-Identifier: GPL-2.0-only
#include "apps/desktopentry.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>

namespace ginna {

namespace {

constexpr const char *iconSizes[] = {"scalable", "512x512", "256x256", "128x128",
                                     "96x96",    "64x64",   "48x48",   "32x32"};
constexpr const char *themeExtensions[] = {".svg", ".png"};
constexpr const char *pixmapExtensions[] = {".svg", ".png", ".xpm"};

QString stripFieldCodes(QString exec)
{
    // %f %F %u %U %i %c %k ... are replaced by the launcher; %% is a literal %
    static const QRegularExpression codes(QStringLiteral("%[fFuUdDnNickvm]"));
    exec.replace(codes, QString()).replace(QLatin1String("%%"), QLatin1String("%"));
    return exec.simplified();
}

} // namespace

QString resolveIconPath(const QString &icon)
{
    if (icon.isEmpty())
        return {};
    if (QFileInfo(icon).isAbsolute())
        return QFileInfo::exists(icon) ? icon : QString();

    const QStringList dataDirs =
        QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    for (const QString &dir : dataDirs) {
        for (const char *size : iconSizes) {
            for (const char *ext : themeExtensions) {
                const QString path = QStringLiteral("%1/icons/hicolor/%2/apps/%3%4")
                                         .arg(dir, QLatin1String(size), icon, QLatin1String(ext));
                if (QFileInfo::exists(path))
                    return path;
            }
        }
    }
    for (const char *ext : pixmapExtensions) {
        const QString path =
            QStringLiteral("/usr/share/pixmaps/%1%2").arg(icon, QLatin1String(ext));
        if (QFileInfo::exists(path))
            return path;
    }
    return {};
}

std::optional<DesktopEntry> DesktopEntry::load(const QString &path, const QString &id)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return std::nullopt;

    DesktopEntry entry;
    entry.id = id;
    QString type, icon;
    bool inEntryGroup = false, hidden = false;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inEntryGroup = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inEntryGroup || line.startsWith(QLatin1Char('#')))
            continue;
        const qsizetype eq = line.indexOf(QLatin1Char('='));
        if (eq < 0)
            continue;
        const QString key = line.left(eq).trimmed();
        const QString value = line.mid(eq + 1).trimmed();

        if (key == QLatin1String("Name"))
            entry.name = value;
        else if (key == QLatin1String("Exec"))
            entry.exec = value;
        else if (key == QLatin1String("Icon"))
            icon = value;
        else if (key == QLatin1String("Type"))
            type = value;
        else if (key == QLatin1String("Terminal"))
            entry.terminal = value == QLatin1String("true");
        else if ((key == QLatin1String("NoDisplay") || key == QLatin1String("Hidden")) &&
                 value == QLatin1String("true"))
            hidden = true;
    }

    if (hidden || type != QLatin1String("Application") || entry.name.isEmpty() ||
        entry.exec.isEmpty())
        return std::nullopt;

    entry.exec = stripFieldCodes(entry.exec);
    entry.iconPath = resolveIconPath(icon);
    return entry;
}

} // namespace ginna
