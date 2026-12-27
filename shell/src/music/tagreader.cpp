// SPDX-License-Identifier: GPL-2.0-only
#include "music/tagreader.h"

#include <QFileInfo>

#include <taglib/audioproperties.h>
#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/tpropertymap.h>
#include <taglib/tvariant.h>

namespace ginna::tagreader {

namespace {

QString qstr(const TagLib::String &s)
{
    return QString::fromStdString(s.to8Bit(true)).trimmed();
}

// "3/12" -> 3
int leadingNumber(const QString &s)
{
    return s.section(QLatin1Char('/'), 0, 0).trimmed().toInt();
}

TagLib::FileRef open(const QString &path, bool audioProperties)
{
    const QByteArray name = QFile::encodeName(path);
    return TagLib::FileRef(name.constData(), audioProperties, TagLib::AudioProperties::Fast);
}

} // namespace

const QStringList &musicSuffixes()
{
    static const QStringList suffixes = {
        QStringLiteral("mp3"),  QStringLiteral("flac"), QStringLiteral("ogg"),
        QStringLiteral("oga"),  QStringLiteral("opus"), QStringLiteral("m4a"),
        QStringLiteral("aac"),  QStringLiteral("wav"),  QStringLiteral("wv"),
        QStringLiteral("ape"),  QStringLiteral("mpc"),  QStringLiteral("wma"),
        QStringLiteral("aif"),  QStringLiteral("aiff"), QStringLiteral("alac"),
    };
    return suffixes;
}

std::optional<Track> read(const QString &path)
{
    const TagLib::FileRef file = open(path, true);
    if (file.isNull())
        return std::nullopt;

    Track t;
    t.source = QStringLiteral("local");
    t.path = path;
    if (const TagLib::Tag *tag = file.tag()) {
        t.title = qstr(tag->title());
        t.artist = qstr(tag->artist());
        t.album = qstr(tag->album());
        t.year = int(tag->year());
        t.track = int(tag->track());
    }
    const TagLib::PropertyMap props = file.properties();
    if (props.contains("ALBUMARTIST") && !props["ALBUMARTIST"].isEmpty())
        t.albumArtist = qstr(props["ALBUMARTIST"].front());
    if (props.contains("DISCNUMBER") && !props["DISCNUMBER"].isEmpty())
        t.disc = leadingNumber(qstr(props["DISCNUMBER"].front()));
    if (props.contains("TRACKNUMBER") && !props["TRACKNUMBER"].isEmpty() && t.track == 0)
        t.track = leadingNumber(qstr(props["TRACKNUMBER"].front()));
    if (const TagLib::AudioProperties *audio = file.audioProperties())
        t.duration = audio->lengthInMilliseconds();

    const QFileInfo info(path);
    if (t.title.isEmpty())
        t.title = info.completeBaseName();
    t.modified = info.lastModified().toMSecsSinceEpoch();
    return t;
}

Picture picture(const QString &path)
{
    const TagLib::FileRef file = open(path, false);
    if (file.isNull())
        return {};
    const auto pictures = file.complexProperties("PICTURE");
    for (const auto &p : pictures) {
        const TagLib::ByteVector data = p["data"].toByteVector();
        if (data.isEmpty())
            continue;
        return {QByteArray(data.data(), qsizetype(data.size())), qstr(p["mimeType"].toString())};
    }
    return {};
}

} // namespace ginna::tagreader
