// SPDX-License-Identifier: GPL-2.0-only
#pragma once

namespace ginna::platform {

// Development: SIGUSR1 (pkill -USR1 apollo-shell) saves what the screen shows to
// /tmp/apollo-shell.png, readable by the user only. Call once the QGuiApplication exists.
void installScreenshotSignal();

} // namespace ginna::platform
