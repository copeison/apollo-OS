// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "music/track.h"

#include <QByteArray>
#include <QString>
#include <optional>

namespace ginna {

// Reads a music file's tags (TagLib). Safe to use from a worker thread.
namespace tagreader {

// the file's tags and length; titles fall back to the file name, "" fields stay empty
std::optional<Track> read(const QString &path);

// the first picture in the file's tags (its bytes and MIME type), empty if none
struct Picture
{
    QByteArray data;
    QString mimeType;
};
Picture picture(const QString &path);

// the file name extensions the library takes as music
const QStringList &musicSuffixes();

} // namespace tagreader

} // namespace ginna
