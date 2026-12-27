// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QQmlNetworkAccessManagerFactory>

namespace ginna::platform {

// The QML's network access (album art from a Jellyfin server): with a disk cache, so pictures
// seen once come from the phone. Called from the image loading threads: makes a new manager
// each time.
class NetworkFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QNetworkAccessManager *create(QObject *parent) override;
};

} // namespace ginna::platform
