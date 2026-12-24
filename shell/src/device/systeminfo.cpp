// SPDX-License-Identifier: GPL-2.0-only
#include "device/systeminfo.h"

#include <QFile>
#include <QHash>
#include <QStorageInfo>
#include <QVariantMap>

namespace ginna {

namespace {

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// the device tree model is the codename (the stock DT says "ginna")
QString marketingName(const QString &codename)
{
    static const QHash<QString, QString> names = {
        {QStringLiteral("ginna"), QStringLiteral("Motorola moto e (2020)")},
    };
    return names.value(codename, codename);
}

QString osReleaseValue(const QByteArray &osRelease, const QByteArray &key)
{
    for (const QByteArray &line : osRelease.split('\n')) {
        if (line.startsWith(key + '='))
            return QString::fromUtf8(line.mid(key.size() + 1)).remove(QLatin1Char('"'));
    }
    return {};
}

} // namespace

SystemInfo::SystemInfo(QObject *parent) : QObject(parent)
{
    // the DT string ends in a NUL
    m_codename = QString::fromUtf8(readFile(QStringLiteral("/sys/firmware/devicetree/base/model")))
                     .remove(QChar(0))
                     .trimmed();
    m_deviceName = marketingName(m_codename);
    m_osName = osReleaseValue(readFile(QStringLiteral("/etc/os-release")), "PRETTY_NAME");
    m_kernel = QString::fromUtf8(readFile(QStringLiteral("/proc/sys/kernel/osrelease"))).trimmed();

    const QByteArray cpus = readFile(QStringLiteral("/sys/devices/system/cpu/present")).trimmed();
    const int last = cpus.mid(cpus.indexOf('-') + 1).toInt();
    m_processor = QStringLiteral("Snapdragon 632, %1 cores").arg(last + 1);

    for (const QByteArray &line : readFile(QStringLiteral("/proc/meminfo")).split('\n')) {
        if (line.startsWith("MemTotal:")) {
            m_memoryBytes = line.simplified().split(' ').value(1).toLongLong() * 1024;
            break;
        }
    }
}

QVariantMap SystemInfo::storage() const
{
    const QStorageInfo root = QStorageInfo::root();
    return {{QStringLiteral("total"), root.bytesTotal()},
            {QStringLiteral("free"), root.bytesAvailable()}};
}

} // namespace ginna
