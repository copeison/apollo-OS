// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "music/track.h"

#include <QHash>
#include <QList>
#include <QString>

namespace ginna::musicscanner {

// Every music file under `root`, with tags: from `cached` (by path) when the file has not changed
// since, else read now. Each album gets cover art (a cover/folder picture beside the files, or
// the first picture in an album's tags, copied to `artFolder`). Runs in a worker thread.
QList<Track> scan(const QString &root, const QHash<QString, Track> &cached,
                  const QString &artFolder);

// one file, for a download that just finished (art as above)
Track scanFile(const QString &path, const QString &artFolder);

} // namespace ginna::musicscanner
