// SPDX-License-Identifier: GPL-2.0-only
#include "platform/networkfactory.h"

#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QStandardPaths>

namespace ginna::platform {

namespace {

constexpr qint64 cacheSize = 200 * 1024 * 1024;

} // namespace

QNetworkAccessManager *NetworkFactory::create(QObject *parent)
{
    auto *manager = new QNetworkAccessManager(parent);
    auto *cache = new QNetworkDiskCache(manager);
    cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                             + QStringLiteral("/network"));
    cache->setMaximumCacheSize(cacheSize);
    manager->setCache(cache);
    return manager;
}

} // namespace ginna::platform
