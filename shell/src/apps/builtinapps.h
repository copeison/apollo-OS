// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "apps/desktopentry.h"

#include <QList>

namespace ginna {

// Apps that are part of the shell (Settings, ...). They are listed like installed apps; their
// exec is "apollo:<name>", which the shell opens itself (qml/apps/<name>) instead of launching.
QList<DesktopEntry> builtinApps();

// "apollo:<name>" for built-in apps
inline constexpr char builtinExecScheme[] = "apollo:";

// the Terminal, listed only with Settings > For developers > Terminal
inline constexpr char terminalAppId[] = "apollo-terminal.desktop";

} // namespace ginna
