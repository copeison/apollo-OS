// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QString>

namespace ginna::files {

// Where Files may go: the home folder, or with Settings > For developers > "Show system files"
// the whole file system. Paths are judged after resolving symlinks and "..", so a link in the
// home folder to somewhere else does not lead out of it.
QString homePath();
QString rootPath();
bool isAllowed(const QString &path);
// what a file is, for its icon and how it opens: folder, image, video, audio, text, archive, file
QString kindOf(const QString &path, bool isDir);

} // namespace ginna::files
