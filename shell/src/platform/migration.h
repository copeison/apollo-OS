// SPDX-License-Identifier: GPL-2.0-only
#pragma once

namespace ginna::platform {

// Once, before anything reads a setting: the shell was "ginna-shell" (organization "ginna")
// before the OS became Apollo OS. Moves its settings (~/.config/ginna), data
// (~/.local/share/ginna/ginna-shell) and cache to the new names, and rewrites the paths saved in
// them (backgrounds, the music library's art) to the new data folder.
void migrateFromGinna();

} // namespace ginna::platform
